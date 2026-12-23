// Defines the functions listed in <export>/missed.tsv (gaps.py): code nothing refers to, which the analysis skips.
import java.nio.file.*;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;

public class CreateMissed extends GhidraScript {
    @Override
    public void run() throws Exception {
        long base = currentProgram.getImageBase().getOffset();
        int made = 0, refused = 0;
        for (String line : Files.readAllLines(Paths.get(getScriptArgs()[0]).resolve("missed.tsv"))) {
            monitor.checkCancelled();
            Address a = toAddr(base + Long.parseLong(line.trim(), 16));
            if (getFunctionContaining(a) != null) continue;
            if (getInstructionAt(a) == null) disassemble(a);
            if (getInstructionAt(a) != null && createFunction(a, null) != null) made++;
            else refused++;
        }
        println("created=" + made + " refused=" + refused);
    }
}
