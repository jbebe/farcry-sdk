// Dumps every Lua binding Dunia.dll registers through RegisterLuaBinding(namespace, name, handler) as a
// TSV: namespace, name, handler address, handler function, the registrar, and the named functions the
// handler calls. A name built at run time is a manager's global <Class>_GetInstance accessor. With
// "--write" it also makes each handler a function named Lua_[<Class>_]<Name>, so a caller walk up
// from engine code ends at the binding.
// Run with Dunia.dll (Steam) open; arguments: output path, then optionally "--write".
// @category FC2RE

import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.lang.Register;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.Instruction;
import ghidra.program.model.scalar.Scalar;
import ghidra.program.model.symbol.Reference;
import ghidra.program.model.symbol.SourceType;
import java.io.PrintWriter;
import java.util.*;

public class DumpLuaBindings extends GhidraScript {
    private static final long REGISTER_LUA_BINDING_STEAM = 0x102aa850L;
    private static final int LOOKBACK = 16;

    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        boolean write = Arrays.asList(args).contains("--write");
        Address registrar = toAddr(REGISTER_LUA_BINDING_STEAM);
        Map<Reference, Long[]> calls = new LinkedHashMap<>();
        Map<Function, String> classOf = new HashMap<>();
        for (Reference ref : getReferencesTo(registrar)) {
            if (!ref.getReferenceType().isCall()) continue;
            Long[] pushed = pushedArgs(getInstructionAt(ref.getFromAddress()), 3);
            calls.put(ref, pushed);
            if (pushed != null && pushed[0] != null && pushed[0] != 0)
                classOf.put(getFunctionContaining(ref.getFromAddress()), cstr(pushed[0]));
        }
        List<String> rows = new ArrayList<>();
        int unresolved = 0, created = 0, renamed = 0;
        for (Map.Entry<Reference, Long[]> call : calls.entrySet()) {
            Reference ref = call.getKey();
            Long[] pushed = call.getValue();
            Function from = getFunctionContaining(ref.getFromAddress());
            String site = ref.getFromAddress().toString();
            String cls = from == null ? null : classOf.getOrDefault(from,
                from.getName().equals("RegisterProperties") ? from.getParentNamespace().getName() : null);
            boolean accessor = pushed != null && pushed[1] == null && cls != null;
            if (pushed == null || pushed[2] == null || (!accessor && (pushed[0] == null || pushed[1] == null))) {
                unresolved++;
                rows.add(String.join("\t", "?", "?", "?", "", name(from), site, ""));
                continue;
            }
            String ns = accessor || pushed[0] == 0 ? "" : cstr(pushed[0]);
            String binding = accessor ? cls + "_GetInstance" : cstr(pushed[1]);
            Address handler = toAddr(pushed[2]);
            Function fn = getFunctionAt(handler);
            String wanted = "Lua_" + (ns.isEmpty() ? "" : ns + "_") + binding;
            if (write && binding.matches("\\w+")) {
                if (fn == null) {
                    fn = createFunction(handler, wanted);
                    if (fn != null) created++;
                } else if (fn.getName().startsWith("FUN_")) {
                    fn.setName(wanted, SourceType.ANALYSIS);
                    renamed++;
                }
            }
            rows.add(String.join("\t", ns, binding, handler.toString(), name(fn),
                name(from), site, fn == null ? "" : namedCallees(fn)));
        }
        try (PrintWriter out = new PrintWriter(args[0], "UTF-8")) {
            out.println("namespace\tname\thandler\thandler_function\tregistrar\tcallsite\tcalls");
            for (String r : rows) out.println(r);
        }
        println(String.format("%d bindings, %d unresolved, %d functions created, %d renamed -> %s",
            rows.size(), unresolved, created, renamed, args[0]));
    }

    // The last `count` PUSHes before a call, first argument first, each null when not a constant; null
    // when fewer were pushed.
    private Long[] pushedArgs(Instruction call, int count) {
        Long[] values = new Long[count];
        int found = 0;
        Instruction ins = call.getPrevious();
        for (int back = 0; ins != null && back < LOOKBACK && found < count; back++, ins = ins.getPrevious()) {
            if (ins.getFlowType().isCall()) return null;
            if (ins.getMnemonicString().equals("PUSH")) values[found++] = constant(ins);
        }
        return found == count ? values : null;
    }

    // A PUSH's operand as a constant: an immediate, or a register loaded from one shortly before.
    private Long constant(Instruction push) {
        Scalar s = push.getScalar(0);
        if (s != null) return s.getUnsignedValue() & 0xffffffffL;
        Register reg = push.getRegister(0);
        Instruction p = push.getPrevious();
        for (int back = 0; reg != null && p != null && back < LOOKBACK; back++, p = p.getPrevious()) {
            if (!reg.equals(p.getRegister(0))) continue;
            if (p.getMnemonicString().equals("XOR") && reg.equals(p.getRegister(1))) return 0L;
            if (p.getMnemonicString().equals("MOV") && p.getScalar(1) != null)
                return p.getScalar(1).getUnsignedValue() & 0xffffffffL;
            return null;
        }
        return null;
    }

    private String namedCallees(Function fn) {
        TreeSet<String> names = new TreeSet<>();
        for (Function callee : fn.getCalledFunctions(monitor))
            if (!callee.getName().startsWith("FUN_")) names.add(callee.getName(true));
        return String.join(", ", names);
    }

    private static String name(Function f) {
        return f == null ? "" : f.getName(true);
    }

    private String cstr(long a) throws Exception {
        StringBuilder sb = new StringBuilder();
        for (int c; (c = getByte(toAddr(a + sb.length())) & 0xff) != 0 && sb.length() < 256; ) sb.append((char) c);
        return sb.toString();
    }
}
