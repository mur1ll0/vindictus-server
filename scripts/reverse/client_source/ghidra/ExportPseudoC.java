// Decompiles every function in parallel to <out>/pseudo-<n>.jsonl: {"rva","c"} or {"rva","error"}.
// Resumable: functions already present in the output are skipped. Input of split_c.py.
import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.util.*;
import java.util.concurrent.atomic.AtomicInteger;
import com.google.gson.*;
import ghidra.app.decompiler.*;
import ghidra.app.decompiler.parallel.*;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.listing.*;
import ghidra.util.task.TaskMonitor;

public class ExportPseudoC extends GhidraScript {
    @Override
    public void run() throws Exception {
        Path out = Paths.get(getScriptArgs()[0]);
        Files.createDirectories(out);
        long base = currentProgram.getImageBase().getOffset();
        Set<String> done = new HashSet<>();
        int part = 0;
        for (; Files.exists(out.resolve("pseudo-" + part + ".jsonl")); part++) {
            try (BufferedReader r = Files.newBufferedReader(out.resolve("pseudo-" + part + ".jsonl"), StandardCharsets.UTF_8)) {
                for (String line; (line = r.readLine()) != null;) {
                    try {
                        done.add(JsonParser.parseString(line).getAsJsonObject().get("rva").getAsString());
                    } catch (RuntimeException e) {
                        // A line cut by an interrupted run: that function is decompiled again.
                    }
                }
            }
        }
        List<Function> todo = new ArrayList<>();
        for (Function f : currentProgram.getFunctionManager().getFunctionsNoStubs(true)) {
            if (!f.isThunk() && !done.contains(Long.toHexString(f.getEntryPoint().getOffset() - base))) todo.add(f);
        }
        println("pending=" + todo.size() + " done=" + done.size());
        Gson gson = new GsonBuilder().disableHtmlEscaping().create();
        AtomicInteger count = new AtomicInteger(), failed = new AtomicInteger();
        try (PrintWriter w = new PrintWriter(Files.newBufferedWriter(out.resolve("pseudo-" + part + ".jsonl"), StandardCharsets.UTF_8))) {
            DecompilerCallback<Void> callback = new DecompilerCallback<>(currentProgram, d -> {
                d.toggleCCode(true);
                d.toggleSyntaxTree(false);
                d.setSimplificationStyle("decompile");
                DecompileOptions o = new DecompileOptions();
                o.grabFromProgram(currentProgram);
                o.setMaxPayloadMBytes(64);
                d.setOptions(o);
            }) {
                @Override
                public Void process(DecompileResults r, TaskMonitor m) {
                    JsonObject j = new JsonObject();
                    j.addProperty("rva", Long.toHexString(r.getFunction().getEntryPoint().getOffset() - base));
                    if (r.decompileCompleted() && r.getDecompiledFunction() != null) {
                        j.addProperty("c", r.getDecompiledFunction().getC());
                    } else {
                        j.addProperty("error", String.valueOf(r.getErrorMessage()).trim());
                        failed.incrementAndGet();
                    }
                    String line = gson.toJson(j);
                    synchronized (w) {
                        w.println(line);
                    }
                    int n = count.incrementAndGet();
                    if (n % 5000 == 0) println("decompiled " + n + "/" + todo.size());
                    return null;
                }
            };
            callback.setTimeout(60);
            try {
                ParallelDecompiler.decompileFunctions(callback, todo, monitor);
            } finally {
                callback.dispose();
            }
        }
        println("decompiled=" + count + " failed=" + failed);
    }
}
