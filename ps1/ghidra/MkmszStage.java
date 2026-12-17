// @category PSX.Analysis
// Headless pre-script: independent stage snapshot, not a merged overlay program.
import java.nio.file.Files;
import java.nio.file.Path;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.mem.Memory;
import ghidra.program.model.mem.MemoryBlock;
import ghidra.program.model.data.DWordDataType;

public class MkmszStage extends GhidraScript {
    @Override public void run() throws Exception {
        String[] a = getScriptArgs();
        if (a.length < 5) throw new IllegalArgumentException(
            "scope file base tableBytes runtimeGP [entry ...]");
        // The CLI authenticates the original EXE and overlay before invocation.
        Memory mem = currentProgram.getMemory();
        Address base = toAddr(Long.decode(a[2]));
        // Do NOT globally assert GP across startup: crt0 initializes it later.
        // GP is recorded as an observation in the manifest, not a register override.
        if (a[0].equals("resident")) return;
        // Resident has its own full PsyQ-signature pass; skip repeating it in stage snapshots.
        setAnalysisOption(currentProgram, "PsyQ Signatures", "false");
        byte[] image = Files.readAllBytes(Path.of(a[1]));
        int prefix = Integer.parseInt(a[3]);
        if (prefix < 0 || prefix >= image.length || prefix % 4 != 0)
            throw new IllegalArgumentException("invalid leading table");
        Address end = base.add(image.length - 1);
        MemoryBlock block = mem.getBlock(base);
        if (block == null || block.isInitialized() || !block.contains(end))
            throw new IllegalStateException("overlay is not in uninitialized contiguous RAM");
        if (!block.getStart().equals(base)) mem.split(block, base);
        block = mem.getBlock(base);
        if (!block.getEnd().equals(end)) mem.split(block, end.next());
        block = mem.convertToInitialized(mem.getBlock(base), (byte)0);
        mem.setBytes(base, image);
        block.setName("stage_" + a[0]);
        block.setRead(true);
        block.setWrite(true);
        block.setExecute(true);
        if (prefix != 0) {
            mem.split(block, base.add(prefix));
            mem.getBlock(base).setName("stage_" + a[0] + "_table");
            mem.getBlock(base).setExecute(false);
            mem.getBlock(base.add(prefix)).setName("stage_" + a[0] + "_code_candidate");
            for (int i = 0; i < prefix; i += 4)
                createData(base.add(i), DWordDataType.dataType);
        }
        // Published entries only, never force speculative boundaries or names.
        for (int i = 5; i < a.length; i++) {
            Address entry = toAddr(Long.decode(a[i]));
            if (entry.compareTo(base.add(prefix)) < 0 ||
                entry.compareTo(end) > 0 || entry.getOffset() % 4 != 0)
                throw new IllegalArgumentException("entry outside code candidate: " + entry);
            disassemble(entry);
            if (getFunctionAt(entry) == null && getFunctionContaining(entry) == null)
                createFunction(entry, null);
            if (getFunctionAt(entry) == null)
                println("ENTRY_UNRESOLVED " + entry);
        }
        println("STAGE_MAPPED " + a[0] + " " + base + " " + end);
    }
}
