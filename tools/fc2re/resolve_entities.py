# The placed world objects Domino graphs name by entity id: finds each id of graph_entities.tsv
# (domino_census.py) in the extracted .fcb files, decodes only the files holding one, and reads the
# entity whose disEntityId it is. No Ghidra needed.
#
#   python resolve_entities.py <tmp/gamefiles> <graph_entities.tsv> <jackall-cli.exe> <decode dir> <out dir>
#
# Output: named_entities.tsv, one row per id: where it is placed, its name, class, archetype and
# position, and the graphs, missions and node pins naming it; ids found in no file are kept with an
# empty location (spawned at run time).

import csv
import os
import struct
import subprocess
import sys
import xml.etree.ElementTree as ET
from collections import defaultdict

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from domino_census import write_tsv


def id_bytes(eid):
    return struct.pack("<q", int(eid))


def ids_in(data, wanted, last_bytes):
    """The wanted ids (as 8-byte little-endian keys) present in `data`, found by their last byte."""
    hits = set()
    for last in last_bytes:
        i = data.find(last, 7)
        while i != -1:
            key = data[i - 7:i + 1]
            if key in wanted:
                hits.add(key)
            i = data.find(last, i + 1)
    return hits


def entities(xml_text, ids):
    """id -> {name, class, archetype field and value, position} per decoded object whose disEntityId is in `ids`."""
    found = {}
    for obj in ET.fromstring(xml_text).iter("object"):
        values = {v.get("name"): v for v in obj.findall("value")}
        text = lambda key: values[key].text if key in values else ""
        if text("disEntityId") not in ids:
            continue
        tpl = next(((n, v.text) for n, v in values.items() if n and n.startswith("tpl") and v.text), ("", ""))
        pos = values.get("hidPos")
        found[text("disEntityId")] = {
            "name": text("hidName"), "class": text("text_hidEntityClass"),
            "archetype_field": tpl[0], "archetype": tpl[1],
            "pos": " ".join(pos.findtext(a) for a in "xyz") if pos is not None else "",
        }
    return found


def place(rel):
    """(level, "sector N") for a world sector file, else (world, file name)."""
    parts = rel.split("/")
    name = parts[-1]
    if "levels" in parts and name.startswith("worldsector"):
        return parts[parts.index("levels") + 1], "sector " + name[len("worldsector"):].split(".")[0]
    return (parts[-3] if len(parts) >= 3 else ""), name


def main(gamefiles, graph_entities, jackall, decode_dir, outdir):
    named = defaultdict(lambda: {"graphs": set(), "missions": set(), "uses": set()})
    with open(graph_entities, encoding="utf-8") as fh:
        for row in csv.DictReader(fh, delimiter="\t"):
            n = named[row["id"]]
            n["graphs"].add(row["graph"])
            n["missions"].add(row["mission"])
            n["uses"].update(u for u in row["uses"].split("; ") if u)
    wanted = {id_bytes(eid): eid for eid in named}
    last_bytes = {bytes([k[7]]) for k in wanted}

    holders = defaultdict(set)
    for root, _, files in os.walk(gamefiles):
        for f in files:
            if f.endswith(".fcb") and "entitylibrary" not in f:
                full = os.path.join(root, f)
                with open(full, "rb") as fh:
                    for key in ids_in(fh.read(), wanted, last_bytes):
                        holders[os.path.relpath(full, gamefiles).replace(os.sep, "/")].add(wanted[key])

    resolved = {}
    for rel, eids in sorted(holders.items()):
        out = os.path.join(decode_dir, rel[:-len(".fcb")] + ".xml")
        if not os.path.exists(out):
            os.makedirs(os.path.dirname(out), exist_ok=True)
            subprocess.run([jackall, "fcb", "decode", os.path.join(gamefiles, rel), "-o", out],
                           check=True, capture_output=True)
        with open(out, encoding="utf-8") as fh:
            for eid, ent in entities(fh.read(), eids).items():
                resolved.setdefault(eid, dict(ent, file=rel))

    rows = []
    for eid in sorted(named):
        n, ent = named[eid], resolved.get(eid, {})
        level, where = place(ent["file"]) if ent else ("", "")
        rows.append((eid, level, where, ent.get("name", ""), ent.get("class", ""), ent.get("archetype_field", ""),
                     ent.get("archetype", ""), ent.get("pos", ""), str(len(n["graphs"])),
                     ", ".join(sorted(n["missions"])[:3]), ", ".join(sorted(n["uses"]))))
    os.makedirs(outdir, exist_ok=True)
    write_tsv(os.path.join(outdir, "named_entities.tsv"), ("id", "level", "file", "name", "class", "archetype_field",
              "archetype", "pos", "graphs", "missions", "node_pins"), rows)
    print("%d ids named, %d resolved, %d in no file; %d files hold one" % (
        len(named), len(resolved), len(named) - len(resolved), len(holders)))


if __name__ == "__main__":
    main(*sys.argv[1:6])
