"""Dumps the Havok class registry compiled into a 32-bit game DLL as JackAll's class JSON, without Ghidra.

    python dump_havok_classes.py <dll> <out.json> <version>

DumpHavokClasses.java's method on the raw image: each hkClass is one constructor call whose arguments are
all constant pushes, the constructor being the call target most often reached that way. Member enum
pointers the static tables leave null are read from the startup code that stores them. Of same-named
classes the lowest-addressed is kept. Run on Far Cry 3's FC3.dll for JackAll's HavokClasses.fc3.json.
"""
import collections
import json
import re
import struct
import sys

import pefile

MEMBER_SIZE, ENUM_SIZE = 0x18, 0x14
ENUM, FLAGS = 24, 31

dll, out, version = sys.argv[1:4]
pe = pefile.PE(dll, fast_load=True)
base = pe.OPTIONAL_HEADER.ImageBase
image = pe.get_memory_mapped_image()
text = next(s for s in pe.sections if s.Name.rstrip(b"\0") == b".text")
code = text.get_data()
text_va = base + text.VirtualAddress


def u32(va):
    return struct.unpack_from("<I", image, va - base)[0]


def cstr(va):
    if not va:
        return None
    return image[va - base:image.index(b"\0", va - base)].decode("latin-1")


def pushes(start, end):
    """The constants pushed from start to end, or None if anything else runs there."""
    values, i = [], start
    while i < end:
        if code[i] == 0x6A:
            values.append(struct.unpack_from("<b", code, i + 1)[0] & 0xFFFFFFFF)
            i += 2
        elif code[i] == 0x68:
            values.append(struct.unpack_from("<I", code, i + 1)[0])
            i += 5
        else:
            return None
    return values if i == end else None


def constructor_calls():
    """{call target: [(self, args)]} for every MOV ECX, self; CALL preceded by 12 or 13 constant pushes."""
    calls = collections.defaultdict(list)
    for match in re.finditer(rb"(?=\xB9.{4}\xE8)", code, re.S):
        i = match.start() + 5
        target = text_va + i + 5 + struct.unpack_from("<i", code, i + 1)[0]
        for start in range(i - 75, i - 28):
            args = pushes(start, i - 5)
            if args and len(args) in (12, 13) and code[start - 1] in (0xCC, 0xC3, 0x90):
                calls[target].append((struct.unpack_from("<I", code, i - 4)[0], args[::-1]))
                break
    return calls


def constant_stores():
    """{address: (from a global, value)} for each constant the startup code stores: MOV [address], imm32,
    or MOV EAX, imm32 or [global], then MOV [address], EAX. The first store to an address wins."""
    stores = {}
    for match in re.finditer(rb"\xC7\x05(.{4})(.{4})", code, re.S):
        stores.setdefault(struct.unpack("<I", match[1])[0], (False, struct.unpack("<I", match[2])[0]))
    for match in re.finditer(rb"([\xA1\xB8])(.{4})\xA3(.{4})", code, re.S):
        stores.setdefault(struct.unpack("<I", match[3])[0], (match[1] == b"\xA1", struct.unpack("<I", match[2])[0]))
    return stores


def stored_enum(stores, slot):
    """The enum startup code stores into a member's null enum slot, or 0."""
    from_global, value = stores.get(slot, (False, 0))
    return u32(value) if from_global else value


calls = constructor_calls()
found = sorted(calls[max(calls, key=lambda t: len(calls[t]))])
stores = constant_stores()
class_names, live = {}, {}
for self_va, args in found:
    name = cstr(args[0])
    class_names[self_va] = name
    live.setdefault(name, args)

enum_ids = {}
for name, a in live.items():
    for e in range(a[6]):
        at = a[5] + e * ENUM_SIZE
        enum_ids[at] = f"{name}.{cstr(u32(at))}"

classes = []
for name, a in live.items():
    members = []
    for m in range(a[8]):
        at = a[7] + m * MEMBER_SIZE
        kind, cls, enum = image[at + 12 - base], u32(at + 4), u32(at + 8)
        if not enum and kind in (ENUM, FLAGS):
            enum = stored_enum(stores, at + 8)
        if enum and enum not in enum_ids:
            enum_ids[enum] = cstr(u32(enum))
        count, flags, offset = struct.unpack_from("<hHH", image, at + 14 - base)
        members.append({"name": cstr(u32(at)), "type": kind, "subtype": image[at + 13 - base],
                        "class": class_names.get(cls), "enum": enum_ids.get(enum), "count": count,
                        "flags": flags, "offset": offset})
    classes.append({"name": name, "parent": class_names.get(a[1]), "size": a[2], "interfaces": a[4],
                    "enums": [enum_ids[a[5] + e * ENUM_SIZE] for e in range(a[6])], "members": members})

enums = {}
for at, enum_id in enum_ids.items():
    items = u32(at + 4)
    enums[enum_id] = {"name": cstr(u32(at)), "items": [
        [struct.unpack_from("<i", image, items + k * 8 - base)[0], cstr(u32(items + k * 8 + 4))] for k in range(u32(at + 8))]}

with open(out, "w", encoding="utf-8", newline="\n") as f:
    f.write('{\n  "version": %s,\n  "enums": {\n' % json.dumps(version))
    f.write(",\n".join(f"    {json.dumps(k)}: {json.dumps(v)}" for k, v in enums.items()))
    f.write('\n  },\n  "classes": [\n')
    rows = []
    for c in classes:
        head = json.dumps({k: c[k] for k in ("name", "parent", "size", "interfaces", "enums")})[:-1]
        body = ",\n      ".join(json.dumps(m) for m in c["members"])
        rows.append(f'    {head}, "members": [' + (f"\n      {body}" if body else "") + "]}")
    f.write(",\n".join(rows))
    f.write("\n  ]\n}\n")
print(f"classes {len(classes)}, enums {len(enums)}")
