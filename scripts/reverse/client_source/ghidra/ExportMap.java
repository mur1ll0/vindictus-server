// Writes <out>/functions.tsv (entry, name, namespace, thunk target, calling convention, prototype, body ranges)
// and <out>/code.tsv (contiguous instruction runs). RVAs in hex. Input of gen_asm.py and names.py.
import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.listing.*;

public class ExportMap extends GhidraScript {
    private long base;

    private String rva(Address a) {
        return Long.toHexString(a.getOffset() - base);
    }

    private static String clean(String s) {
        return s.replace('\t', ' ').replace('\n', ' ').replace('\r', ' ');
    }

    @Override
    public void run() throws Exception {
        Path out = Paths.get(getScriptArgs()[0]);
        Files.createDirectories(out);
        base = currentProgram.getImageBase().getOffset();
        try (PrintWriter w = new PrintWriter(Files.newBufferedWriter(out.resolve("functions.tsv"), StandardCharsets.UTF_8))) {
            for (Function f : currentProgram.getFunctionManager().getFunctionsNoStubs(true)) {
                monitor.checkCancelled();
                Function t = f.isThunk() ? f.getThunkedFunction(true) : null;
                String thunk = t == null ? "" : t.isExternal() ? "ext:" + t.getName(true) : rva(t.getEntryPoint());
                StringBuilder body = new StringBuilder();
                for (AddressRange r : f.getBody()) {
                    if (body.length() > 0) body.append(',');
                    body.append(rva(r.getMinAddress())).append('-').append(Long.toHexString(r.getMaxAddress().getOffset() - base + 1));
                }
                w.println(String.join("\t", rva(f.getEntryPoint()), clean(f.getName()), clean(f.getParentNamespace().getName(true)),
                    clean(thunk), clean(f.getCallingConventionName()), clean(f.getPrototypeString(false, false)), body));
            }
        }
        try (PrintWriter w = new PrintWriter(Files.newBufferedWriter(out.resolve("code.tsv"), StandardCharsets.UTF_8))) {
            Address start = null, next = null;
            for (Instruction i : currentProgram.getListing().getInstructions(true)) {
                Address a = i.getMinAddress();
                if (next == null || !a.equals(next)) {
                    if (start != null) w.println(rva(start) + "\t" + rva(next));
                    start = a;
                }
                next = i.getMaxAddress().next();
            }
            if (start != null) w.println(rva(start) + "\t" + rva(next));
        }
        println("functions=" + currentProgram.getFunctionManager().getFunctionCount());
    }
}
