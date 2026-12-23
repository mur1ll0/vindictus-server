// Analysis profile for the big client DLLs: everything the decompiled source needs, minus the
// analyzers that only fill the listing (Stack) or guess (Parameter ID).
import ghidra.app.script.GhidraScript;

public class AnalysisOptions extends GhidraScript {
    @Override
    public void run() throws Exception {
        String[] off = { "Stack", "Decompiler Parameter ID", "Aggressive Instruction Finder",
            "Embedded Media", "PDB Universal", "PDB MSDIA", "Variadic Function Signature Override",
            "Condense Filler Bytes" };
        var known = getCurrentAnalysisOptionsAndValues(currentProgram);
        for (String name : off) {
            if (known.containsKey(name)) {
                setAnalysisOption(currentProgram, name, "false");
                println("off: " + name);
            }
        }
    }
}
