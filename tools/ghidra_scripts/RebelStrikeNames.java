// Adds the game's bss, function starts, names and the small-data register before analysis.
// @category RebelStrike
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.lang.Register;
import ghidra.program.model.symbol.SourceType;
import java.math.BigInteger;
import java.nio.file.*;

public class RebelStrikeNames extends GhidraScript {
    @Override
    public void run() throws Exception {
        Register r13 = currentProgram.getRegister("r13");
        int made = 0, failed = 0;
        for (String line : Files.readAllLines(Path.of(getScriptArgs()[0]))) {
            String[] p = line.split(" ");
            Address a = toAddr(Long.parseLong(p[1], 16));
            if (p[0].equals("bss")) {
                if (currentProgram.getMemory().getBlock(a) == null)
                    currentProgram.getMemory().createUninitializedBlock(p[3], a, Long.parseLong(p[2], 16), false).setWrite(true);
            } else if (p[0].equals("text")) {
                currentProgram.getProgramContext().setValue(r13, a, a.add(Long.parseLong(p[2], 16) - 1),
                    BigInteger.valueOf(Long.parseLong(p[3], 16)));
            } else if (p[0].equals("data")) {
                createLabel(a, p[2], true, SourceType.USER_DEFINED);
            } else {
                disassemble(a);
                boolean named = !p[2].startsWith("fn_");
                if (createFunction(a, named ? p[2] : null) != null) made++; else failed++;
            }
        }
        println("functions: " + made + " made, " + failed + " failed");
    }
}
