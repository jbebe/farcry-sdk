"""Writes the layer's red map icons for hostile guard posts: one material, five meshes and five archetypes.

The material is the stock icon material with its two diffuse colours set to TINT. Each mesh is a stock
icon mesh whose material path is swapped for the new one, same length so no chunk or alignment moves.
Each archetype is a stock gadgets.ObjectiveIcons.* block, copied whole out of a decoded entity library,
under a new name and id and pointing at the new mesh, in each library given.

    jackall-cli fcb decode <world1 entitylibrary.fcb> -o world1.xml
    jackall-cli fcb decode <world2 entitylibrary.fcb> -o world2.xml
    jackall-cli fcb decode <tmpla entitylibrary.fcb> -o tmpla.xml
    python data\\icons.py <worlds\\graphics folder of the stock files> world1.xml world2.xml tmpla.xml

tmpla's library is the one DevTools' test range copies, so its fragments are written for worlds\\testrange.
"""
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "..", "..", "scripts"))
from entity_fragments import fragment_path, prototypes, replace_hashed, replace_value, write

ROOT = os.path.join(HERE, "..", "..", "..")
JACKALL = os.environ.get("JACKALL_CLI") or os.path.join(ROOT, "tools", "JackAll", "src", "JackAll.Cli", "bin", "Release", "net10.0",
                       "jackall-cli.exe")
GAME = os.environ.get("FC2_GAME", "C:\\Games\\Far Cry 2")
LAYER = os.path.join(HERE, "..", "layer", "mods")
LIBRARIES = (
    ("worlds", "world1", "generated", "entitylibrary.fcb"),
    ("worlds", "world2", "generated", "entitylibrary.fcb"),
    ("worlds", "testrange", "generated", "entitylibrary.fcb"),
)

# What the stock icon is multiplied by, red green blue: the hostile icon's colour.
TINT = (1.00, 0.15, 0.15)

STOCK_MATERIAL = r"graphics\_materials\madeslongchamps-m-1604200830886767.xbm"
# Same length as the stock material's file name, so the mesh's material list keeps its size.
HOSTILE_MATERIAL = r"graphics\_materials\outpostoverhaul-m-hostile-icon-red.xbm"
MESHES = r"graphics\objects\mapcompass"
# The stock icon archetype (under gadgets.ObjectiveIcons.) and mesh of each hostile one, and its new id.
ICONS = {
    "GuardPost_Hostile": ("GuardPost_Locked", "icon_guardpost", 82001),
    "Health_Hostile": ("Health", "icon_health", 82002),
    "AmmoPile_Hostile": ("AmmoPile", "icon_ammopile", 82003),
    "ExplosivePile_Hostile": ("ExplosivePile", "icon_explosivepile", 82004),
    "FuelPile_Hostile": ("FuelPile", "icon_fuelpile", 82005),
}
PREFIX = "gadgets.ObjectiveIcons."


def write_material(stock):
    out = os.path.join(LAYER, HOSTILE_MATERIAL)
    os.makedirs(os.path.dirname(out), exist_ok=True)
    colour = ",".join(repr(c) for c in TINT)
    subprocess.run([JACKALL, "xbm", "new", out, "--from", stock, "--name", "NEWICONS"], check=True)
    subprocess.run([JACKALL, "xbm", "set", out, "DiffuseColor1=" + colour, "DiffuseColorBase=" + colour,
                    "-g", GAME], check=True)


def as_stored(path):
    """A material path as a mesh stores it: upper case but for the extension."""
    return (path[:-3].upper() + path[-3:]).encode()


def write_mesh(stock, out):
    data = open(stock, "rb").read()
    old, new = (as_stored(p) for p in (STOCK_MATERIAL, HOSTILE_MATERIAL))
    assert len(old) == len(new) and data.count(old) == 1, stock
    os.makedirs(os.path.dirname(out), exist_ok=True)
    with open(out, "wb") as handle:
        handle.write(data.replace(old, new))


def hostile_block(block, new_name, entity_id):
    """The stock archetype's lines under its new name and id, pointing at the hostile mesh."""
    text = "\n".join(block)
    old_name = re.search(r'<value name="Name" type="String">ObjectiveIcons\.([^<]*)<', text).group(1)
    for kind, old, new in (("Name", "ObjectiveIcons." + old_name, "ObjectiveIcons." + new_name),
                           ("hidName", PREFIX + old_name, PREFIX + new_name)):
        text = replace_value(text, kind, "String", old, new)
    text = re.sub(r'(name="disEntityId" type="Int64">)\d+<', r"\g<1>%d<" % entity_id, text, count=1)
    old_xbg = re.search(r'text_objModel" type="String">([^<]*)<', text).group(1)
    old_xml = re.search(r'text_fileName" type="String">([^<]*)<', text).group(1)
    text = replace_hashed(text, "objModel", old_xbg, old_xbg[:-4] + "_hostile.xbg")
    text = replace_hashed(text, "fileName", old_xml, old_xml[:-4] + "_hostile.xml")
    text, count = re.subn(r'(<resource fileName="[^"]*?)\.xbg"', r'\1_Hostile.xbg"', text)
    assert count == 1
    return text.split("\n")


def main(graphics, libraries):
    for _, mesh, _ in ICONS.values():
        write_mesh(os.path.join(graphics, "objects", "mapcompass", mesh + ".xbg"),
                   os.path.join(LAYER, MESHES, mesh + "_hostile.xbg"))
    write_material(os.path.join(graphics, "_materials", os.path.basename(STOCK_MATERIAL)))
    for path, library in zip(libraries, LIBRARIES):
        with open(path, encoding="utf-8-sig") as handle:
            lines = handle.read().splitlines()
        stock = {name: lines[start:end] for name, start, end in prototypes(lines)}
        for new_name, (old_name, _, entity_id) in ICONS.items():
            write(fragment_path(LAYER, library, PREFIX + new_name),
                  hostile_block(stock[PREFIX + old_name], new_name, entity_id))
    print("done")


main(sys.argv[1], sys.argv[2:5])
