"""A pack exported back from the built watch with the strap material's textures added from another pack
that carries them, so a render shows the strap as the game draws it.

    python roundtrip.py <built.fc2model> <pack holding the textures> <out.fc2model>
"""
import json
import sys
import zipfile

BUILT, DONOR, TARGET = sys.argv[1:4]


def key(path):
    return path.replace("/", "\\").lower()


with zipfile.ZipFile(BUILT) as pack:
    files = {name: pack.read(name) for name in pack.namelist()}
with zipfile.ZipFile(DONOR) as pack:
    donor_files = {name: pack.read(name) for name in pack.namelist()}
manifest = json.loads(files["manifest.json"])
donor = json.loads(donor_files["manifest.json"])
have = {key(e["path"]) for e in manifest["entries"]}
wanted = set()
for entry in manifest["entries"]:
    if entry["kind"] == "material" and entry["role"] == "owned":
        for slot in json.loads(files[entry["file"]])["textures"]:
            wanted.add(key(slot["path"]))
for entry in donor["entries"]:
    if entry["kind"] == "texture" and key(entry["path"]) in wanted - have:
        manifest["entries"].append(entry)
        for field in ("file", "header", "companion_header"):
            if entry.get(field):
                files[entry[field]] = donor_files[entry[field]]
files["manifest.json"] = json.dumps(manifest, indent=2).encode()
with zipfile.ZipFile(TARGET, "w", zipfile.ZIP_DEFLATED) as pack:
    for name, data in files.items():
        pack.writestr(name, data)
