// For each engine event a Domino node waits on (nodes.tsv's "event:" waits), the Dunia.dll (Steam)
// functions that post it, directly or through the global string an initializer builds from it.
// "--write" makes a function at a poster none covers; "--names", run on FarCry2_server, lists every
// function naming the event instead. Arguments: nodes.tsv, output path, then the flags.
// @category FC2RE

import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.Instruction;
import ghidra.program.model.mem.Memory;
import ghidra.program.model.mem.MemoryBlock;
import ghidra.program.model.scalar.Scalar;
import ghidra.program.model.symbol.Reference;
import java.io.PrintWriter;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Paths;
import java.util.*;

public class DumpScriptEvents extends GhidraScript {
    // A function this small only builds or frees the string, never posts it.
    private static final int TRIVIAL_FUNCTION = 0x40;
    private static final int STUB = 0x80;
    private static final int LOOKAHEAD = 4;

    private boolean write;
    private int created;

    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        write = Arrays.asList(args).contains("--write");
        TreeSet<String> events = new TreeSet<>();
        List<String> lines = Files.readAllLines(Paths.get(args[0]), StandardCharsets.UTF_8);
        int waits = Arrays.asList(lines.get(0).split("\t")).indexOf("waits");
        for (String line : lines.subList(1, lines.size())) {
            String[] cols = line.split("\t", -1);
            for (String w : cols[waits].split(", "))
                if (w.startsWith("event:") && !w.equals("event:?")) events.add(w.substring(6));
        }
        if (Arrays.asList(args).contains("--names")) {
            writeNames(events, args[1]);
            return;
        }
        int none = 0;
        try (PrintWriter out = new PrintWriter(args[1], "UTF-8")) {
            out.println("event\tstrings\tposters\tvia");
            for (String event : events) {
                List<Address> strings = findStrings(event);
                TreeMap<String, String> posters = new TreeMap<>();
                for (Address s : strings)
                    for (Reference ref : getReferencesTo(s)) collectPosters(ref.getFromAddress(), posters);
                if (posters.isEmpty()) none++;
                out.println(event + "\t" + strings.size() + "\t" + String.join("; ", posters.keySet()) + "\t"
                    + String.join("; ", new TreeSet<>(posters.values())));
            }
        }
        println(String.format("%d events, %d with no poster found, %d functions created -> %s",
            events.size(), none, created, args[1]));
    }

    // Every function naming each event, by its symbol; one only a static initializer names is a global.
    private void writeNames(Set<String> events, String path) throws Exception {
        try (PrintWriter out = new PrintWriter(path, "UTF-8")) {
            out.println("event\tserver_functions");
            for (String event : events) {
                TreeSet<String> names = new TreeSet<>();
                for (Address s : findStrings(event))
                    for (Reference ref : getReferencesTo(s)) {
                        Function f = getFunctionContaining(ref.getFromAddress());
                        if (f != null)
                            names.add(f.getName().startsWith("__static_initialization") ? "(static string)" : f.getName(true));
                    }
                out.println(event + "\t" + String.join("; ", names));
            }
        }
        println("written " + path);
    }

    // Every NUL-terminated copy of `text` that starts a string: 4-byte aligned, or after a NUL.
    private List<Address> findStrings(String text) throws Exception {
        Memory mem = currentProgram.getMemory();
        byte[] pattern = (text + "\0").getBytes(StandardCharsets.US_ASCII);
        List<Address> found = new ArrayList<>();
        for (MemoryBlock block : mem.getBlocks()) {
            if (!block.isInitialized() || block.isExecute()) continue;
            Address at = block.getStart();
            while (at != null && at.compareTo(block.getEnd()) <= 0) {
                Address hit = mem.findBytes(at, block.getEnd(), pattern, null, true, monitor);
                if (hit == null) break;
                if (hit.getOffset() % 4 == 0 || mem.getByte(hit.subtract(1)) == 0) found.add(hit);
                at = hit.add(1);
            }
        }
        return found;
    }

    // The function using the string at `site`; when the string only initializes a global, the
    // functions using that global instead.
    private void collectPosters(Address site, Map<String, String> posters) throws Exception {
        Long global = initializedGlobal(site);
        if (global == null) {
            String user = poster(site);
            if (user != null) posters.put(user, "local");
            return;
        }
        for (long g = global; g < global + 8; g += 4)
            for (Reference ref : getReferencesTo(toAddr(g))) {
                String user = poster(ref.getFromAddress());
                if (user != null) posters.put(user, "global " + toAddr(global));
            }
    }

    // The function holding the code at `at`, found or made after its INT3 padding; null for data, and
    // for a static initializer or destructor stub.
    private String poster(Address at) throws Exception {
        if (getInstructionAt(at) == null) return null;
        Function f = getFunctionContaining(at);
        if (f == null) {
            Address start = paddedStart(at);
            if (start == null || stub(start)) return null;
            if (!write) return "code@" + start;
            f = createFunction(start, null);
            if (f == null) return "code@" + start;
            created++;
        }
        return f.getBody().getNumAddresses() > TRIVIAL_FUNCTION && !stub(f.getEntryPoint()) ? label(f) : null;
    }

    // The first instruction after the run of INT3 padding that precedes `at`, 16-byte aligned as MSVC
    // places functions.
    private Address paddedStart(Address at) throws Exception {
        Address a = at;
        for (int back = 0; back < 0x4000; back++, a = a.subtract(1))
            if (a.getOffset() % 16 == 0 && (getByte(a.subtract(1)) & 0xff) == 0xcc
                    && (getByte(a.subtract(2)) & 0xff) == 0xcc && getInstructionAt(a) != null) return a;
        return null;
    }

    // A static initializer or atexit destructor: the inlined std::string destructor (PUSH ECX, then a
    // capacity check against 16), or straight-line code reaching a RET or a tail jump within STUB bytes.
    private boolean stub(Address start) {
        Instruction ins = getInstructionAt(start);
        Instruction next = ins == null ? null : ins.getNext();
        if (next != null && ins.toString().equals("PUSH ECX") && next.toString().startsWith("CMP dword ptr [0x")
                && next.toString().endsWith("],0x10")) return true;
        for (; ins != null && ins.getAddress().subtract(start) < STUB; ins = ins.getNext()) {
            if (ins.getFlowType().isConditional()) return false;
            if (ins.getFlowType().isTerminal() || ins.getFlowType().isJump()) return true;
        }
        return false;
    }

    // The global a string at `site` is assigned to: a MOV ECX,<global> right after the push.
    private Long initializedGlobal(Address site) {
        Instruction ins = getInstructionAt(site);
        for (int i = 0; ins != null && i < LOOKAHEAD; i++, ins = ins.getNext()) {
            if (ins.getFlowType().isCall() && i > 0) break;
            if (ins.getMnemonicString().equals("MOV") && "ECX".equals(String.valueOf(ins.getRegister(0)))) {
                Scalar s = ins.getScalar(1);
                return s == null ? null : s.getUnsignedValue();
            }
        }
        return null;
    }

    private static String label(Function f) {
        return f.getName(true) + "@" + f.getEntryPoint();
    }
}
