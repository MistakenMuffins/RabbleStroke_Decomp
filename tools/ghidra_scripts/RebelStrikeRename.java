// Applies "address oldName newName" lines, leaving functions that were renamed by hand alone.
// @category RebelStrike
import ghidra.app.script.GhidraScript;
import ghidra.program.model.listing.Function;
import ghidra.program.model.symbol.SourceType;
import java.nio.file.*;

public class RebelStrikeRename extends GhidraScript {
    @Override
    public void run() throws Exception {
        int renamed = 0, same = 0, kept = 0;
        for (String line : Files.readAllLines(Path.of(getScriptArgs()[0]))) {
            String[] p = line.split(" ");
            Function f = getFunctionAt(toAddr(Long.parseLong(p[0], 16)));
            String now = f == null ? "(no function)" : f.getName();
            if (now.equals(p[2])) {
                same++;
            } else if (f != null && (now.equals(p[1]) || f.getSymbol().getSource() == SourceType.DEFAULT)) {
                f.setName(p[2], SourceType.USER_DEFINED);
                renamed++;
            } else {
                println("kept " + p[0] + " " + now + ", not " + p[2]);
                kept++;
            }
        }
        println("names: " + renamed + " changed, " + same + " already right, " + kept + " kept");
    }
}
