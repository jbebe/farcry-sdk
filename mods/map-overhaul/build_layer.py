# Builds layer/ from each world's sheet and the game's own files: the sheet in place of the world's map textures,
# its named places drawn again as town plans, the sheet as the model held in the hand, open and folded, with
# the folded hold's own arm set, and the archetype fragments that put that model on the map, take the GPS
# out of the vehicles and the player's arrow off the map, leave the map only the mission targets' icons, and keep
# the road signs plain; and the diamond receiver's beep, with the game's lines on the GPS's diamond light
# telling of it instead.
import argparse
import json
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import zipfile
import zlib
from pathlib import Path

import numpy as np
from PIL import Image

import paper
import render_map

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[1]
sys.path.insert(0, str(REPO / "scripts"))
from entity_fragments import crc, fragment_path, object_lines, prototypes, replace_hashed, write
from modstatus import MAIN_TREE

LAYER = HERE / "layer" / "mods"
# Each library by its path in the game, then in the extracted files.
LIBRARIES = {
    ("worlds", "world1", "generated", "entitylibrary.fcb"): "worlds/worlds/worlds/world1/generated/entitylibrary.fcb",
    ("worlds", "world2", "generated", "entitylibrary.fcb"): "worlds/worlds/worlds/world2/generated/entitylibrary.fcb",
    ("downloadcontent", "dlc1", "generated", "entitylibrary.fcb"):
        "downloadcontent/dlc1/entitylibrary/downloadcontent/dlc1/generated/entitylibrary.fcb",
}
# The field values each change replaces, and what with.
VEHICLE_GPS = ('<value name="archGPSVehicleArchetype" type="String">gadgets.Equipped.Compass_Vehicle</value>',
               '<value name="archGPSVehicleArchetype" type="String"></value>')
PLAYER_ARROW = ('<value name="archPlayerMarker" type="String">gadgets.ObjectiveIcons.PlayerPosition</value>',
                '<value name="archPlayerMarker" type="String"></value>')
# A diamond case's own beep within 5 m, silenced: the receiver beeps for it instead.
CASE_BEEP = ('<value name="fBeepRange" type="Float">5</value>', '<value name="fBeepRange" type="Float">0</value>')
# The GPS in the hand, which a save keeps, given the multiplayer compass from the full library: its descriptor,
# graphic objects and skeleton, its part name kept the GPS's so the map's banks hang it on the right hand, and
# the GPS's objectives silenced, no icons in range and no diamond light. The compass's model, whose materials and
# their textures each world's dependency index gets where it lacks them.
GPS = "gadgets.Equipped.CompassSingle"
MULTI_COMPASS = "gadgets.Equipped.CompassMulti"
FULL_LIBRARY = "worlds/worlds/worlds/world1/generated/entitylibrary_full.fcb"
MULTI_PARTS = ("CFileDescriptorComponent", "CGraphicComponent", "CSimpleAnimationComponent")
PART_NAME = ('<value name="sPartName" type="String">compassmulti</value>',
             '<value name="sPartName" type="String">compass</value>')
SILENCED = (('<value name="fX" type="Float">400</value>', '<value name="fX" type="Float">0</value>'),
            ('<value name="fY" type="Float">400</value>', '<value name="fY" type="Float">0</value>'),
            ('<value name="fDistanceRange" type="Float">50</value>', '<value name="fDistanceRange" type="Float">0</value>'))
# The GPS's screen, the area map drawn on a square above the needle sized between its corner bones, 2 cm on a model
# without them: every corner on the compass's root, so it has no size.
SCREEN_CORNERS = ("UpperLeft", "UpperRight", "LowerLeft", "LowerRight")
SCREEN_ROOT = "CompassMulti"
COMPASS_MODEL = Path("graphics/objects/mapcompass/compassmulti.xbg")
# The compass's lens on a copy of the glass it shares with the watch, GLASS as bright, as glossy and as reflective,
# so the dial reads through it; and the parts of the marks multiplayer fills, which single player never does.
WATCH_GLASS = r"GRAPHICS\_MATERIALS\SDORE2-M-2007121334267153.xbm"
LENS = r"graphics\objects\mapcompass\compasslens.xbm"
GLASS = 0.5
DIMMED = ("DiffuseColor1", "SpecularColor1", "ReflectionPower")
MARKS = "MULTIMARKER"
# The map shows only the mission targets, the markers its visibility tables call Objective: the sheet's
# print and notes show the rest. The town plans' icons of what lies about and the diamonds' go too.
OTHER_MARKERS = ("PGP", "SafeHouse", "CellTower", "WeaponShop", "BusStation", "Underground", "HQ", "MikesPlace",
                 "Other", "City")
OTHER_ICONS = ("archMedicKit", "archAmmoPile", "archExplosivePile", "archFuelPile", "archMountedWeapon",
               "archSniperPoint", "archLandVehicle", "archWaterVehicle", "archAirVehicle", "archDiamondMarker")
# The GPS's icons of the objectives, which it spawns on the compass, and an arrow toward each one out of its screen's
# range: emptied on every objective naming them, so the compass shows none.
COMPASS_ICONS = re.compile(r'(<value name="(?:archCompass|archCompassDir|archCompassVehicle|archCompassDirVehicle|'
                           r'archBlinkCompass|archBlinkCompassVehicle)" type="String">)([^<]*)(</value>)')
# A road sign colours its arm toward the objective by the objective's kind; every kind takes the plain sign's colour.
ROAD_SIGN = '<object type="CRoadSign">'
SIGN_KINDS = re.compile(r'(<value name="(?:Main|Subvert|Underground)" type="Vector4">).*?(</value>)', re.S)
# Lettering and lines on a town plan, against the sheet's; its ground is drawn 1024 px across.
PLAN_SYMBOLS = 3
TILE = 1024
# The sheet in the hand: its model and skeleton, a material and paper named after each world, the size the paper
# is drawn at, and the map's paper material, MAPTOP, they copy. The game's map texture update puts its map on
# the material named MAPTOP; the plugin has it put the loaded world's paper there instead. World 1's material
# keeps that name and draws the sheet; world 2's draws nothing, carried so its paper is loaded too. The copies
# lose MAPTOP's Map flag, which lights a map with half the sky's light whichever way it faces and never lets its
# shade fall below a fifth of the sun, so the sheet takes the world's light as the hands do; PAPER tones the
# paper down instead, which without the flag came out overbright.
SHEET = Path(r"graphics\objects\mapcompass\sheet")
MODEL = SHEET / "sheet.xbg"
SKELETON = SHEET / "sheet_ref.skeleton"
SHEET_TEXTURE = 2048
MAPTOP = r"GRAPHICS\_MATERIALS\JFCARRIER2-M-1708200746783136.xbm"
PAPER = 0.35
# The map's banks on foot, which hold.py remakes for the sheet in both hands, in place.
BANK_FOLDER = Path(r"graphics\characters\_common\animations\equipment\equipped_gadget")
BANKS = ("aimcyclecrh_+000fw_nowep_eqmpcp_i1", "aimoffset_+090rt_nowep_i1_eqmpcp", "aimoffset_-090lt_nowep_i1_eqmpcp",
         "aimoffsetcrh_+090rt_nowep_i1_eqmpcp", "aimoffsetcrh_-090lt_nowep_i1_eqmpcp", "draw_+000fw_nowep_eqmpcp_i1",
         "holster_+000fw_nowep_eqmpcp_i1", "idle_+000fw_nowep_eqmpcp_i1", "jumpend_+000fw_nowep_i1_eqmpcp",
         "jumpidle_+000fw_nowep_i1_eqmpcp", "jumpstart_+000fw_nowep_i1_eqmpcp", "run_+000fw_nowep_eqmpcp_i1",
         "slideend_+000fw_nowep_i1_eqmpcp", "slidepose_+000fw_nowep_i1_eqmpcp", "slidestart_+000fw_nowep_i1_eqmpcp",
         "walk_+000fw_nowep_i1_eqmpcp", "walkcrh_+000fw_nowep_i1_eqmpcp")
# The map's banks in a vehicle, remade by hold.py for the folded sheet on the right thigh; both arm sets play
# them at their own paths.
VEHICLE_BANKS = ("drawvehicule_+000fw_nowep_i1_eqmpcp", "flipmapvehicule_+000fw_nowep_i1_eqmpcp",
                 "holstervehicule_+000fw_nowep_i1_eqmpcp", "idlevehicule_+000fw_nowep_eqmpcp_i1")
# The folded map's animation set: MOVE's EquippedWeapon 9, the map's, cloned to FOLDED_SET and pointed at the
# banks hold.py remakes folded, which take the map's names with eqmpcp spelt FOLDED_TAG.
MAP_SET, FOLDED_SET = 9, 45
FOLDED_TAG = "eqmpfold"
MOVE = Path("common/graphics/move/movemgr.bin")
# Each world's depload, by its path in the game; the extracted worlds archive holds it under worlds/worlds.
DEPLOADS = {world: Path(f"worlds/{world}/generated/{world}_depload.dat") for world in render_map.WORLDS}
# The map's model, its materials, the banks and the body the export carries, by their paths in the worlds archive.
VANILLA_FOLDERS = (Path("graphics/objects/mapcompass"), BANK_FOLDER, Path("graphics/actors/principal_yabeck"))
VANILLA_FILES = (Path("graphics/characters/_common/pelvis_ref.skeleton"),
                 *(Path("graphics/_materials") / f"JFCARRIER2-M-{n}.xbm"
                   for n in ("1708200746783136", "0307200865578952", "0307200863141764")))
# The diamond receiver's beep: the phone's message alert, its records given this mod's own ids, the audio unchanged.
BEEP_BANK = Path("worlds/worlds/soundbinary/00455cff.spk")
BEEP_EVENT = "0x00f80002"
BEEP_IDS = {"0x00455cef": "0x00f80000", "0x00455cf7": "0x00f80001", "0x00455cff": BEEP_EVENT}


def run(*args):
    result = subprocess.run([str(a) for a in args], capture_output=True, text=True)
    if result.returncode != 0:
        sys.exit(f"{Path(args[0]).name} {' '.join(map(str, args[1:3]))} failed:\n{result.stdout}{result.stderr}")


def texture(tools, original, image, work):
    # The game's file keeps its header and its levels: a _mip0 file is the top level alone, the other the
    # rest of the chain from half that size.
    cli, texconv = tools
    stem = "_".join(original.parts[-2:]).removesuffix(".xbt")
    copy = work / f"{stem}.xbt"
    shutil.copy(original, copy)
    run(cli, "xbt", "extract", copy)
    header = copy.with_suffix(".dds").read_bytes()[:128]
    height, width, _, _, levels = struct.unpack_from("<5I", header, 12)
    png = copy.with_suffix(".png")
    image.resize((width, height), Image.LANCZOS).save(png)
    run(texconv, "-nologo", "-f", "BC1_UNORM", "-m", max(levels, 1), "-dx9", "-y", "-o", work, png)
    out = LAYER / original.relative_to(original.parents[2])
    out.parent.mkdir(parents=True, exist_ok=True)
    run(cli, "xbt", "build", copy.with_suffix(".dds"), copy.with_suffix(".xml"), "-o", out)


def textures(source, tools, work, name):
    levels = source / "worlds/worlds/levels"
    drawn = HERE / "work" / f"{name}-sheet.png"
    render_map.draw(name, (0, 0, render_map.WORLD, render_map.WORLD), 1, drawn, False)
    sheet = Image.open(drawn).convert("RGB")

    for r, row in enumerate("abcde"):
        for c in range(5):
            tile = sheet.crop((c * TILE, r * TILE, (c + 1) * TILE, (r + 1) * TILE))
            for original in sorted((levels / f"w{name[-1]}_{row}_{c + 1}").glob("mapcompass*.xbt")):
                texture(tools, original, tile, work)

    world = sheet.crop((1024, 1024, 4096, 4096))
    for original in sorted((source / "worlds/worlds/worlds" / name).glob("mapcompass*.xbt")):
        texture(tools, original, world, work)

    _, features, _ = render_map.world(name)
    planned = set()
    for e in features["entities"]:
        if not e.get("tex") or e["tex"] in planned:
            continue
        planned.add(e["tex"])
        (x, y), half = e["pos"][:2], e["w"] / 2
        png = work / Path(e["tex"]).with_suffix(".png").name
        render_map.draw(name, (x - half, y - half, x + half, y + half), TILE / e["w"], png, False, PLAN_SYMBOLS)
        plan = Image.open(png).convert("RGB")
        for original in sorted(levels.glob(f"{Path(e['tex']).parent.name}/{Path(e['tex']).stem}*.xbt")):
            texture(tools, original, plan, work)


def vanilla_tree(source, work):
    """What the map's export needs from the extracted worlds archive, copied apart: the map, the banks, the
    protagonist's body and the human rig. Not the install, whose patch holds the banks this layer last
    deployed, already remade; and not the whole archive, whose animals' rigs share the human rig's name, which
    a loose export takes in its place."""
    root, tree = source / "worlds/worlds", work / "vanilla"
    for folder in VANILLA_FOLDERS:
        shutil.copytree(root / folder, tree / folder, dirs_exist_ok=True)
    for name in VANILLA_FILES:
        (tree / name).parent.mkdir(parents=True, exist_ok=True)
        shutil.copy(root / name, tree / name)
    return tree


def hold(blender, work, held_as):
    # Blender exits 0 when the script fails, so only the pack it writes tells.
    pack = work / f"{held_as}.fc2model"
    held = subprocess.run([blender, "-b", "--python", HERE / "hold.py", "--", work / "sheet.fc2model", pack, held_as],
                          capture_output=True, text=True)
    print("\n".join(l for l in held.stdout.splitlines()
                    if "frames" in l or "VEHICLE_GRIP" in l or "Error" in l or "Traceback" in l))
    if not pack.exists():
        sys.exit(f"hold.py {held_as} failed:\n{held.stdout[-3000:]}{held.stderr[-3000:]}")
    return pack


def folded_name(name):
    return name.replace("eqmpcp", FOLDED_TAG)


def read_pack(pack):
    with zipfile.ZipFile(pack) as archive:
        return {name: archive.read(name) for name in archive.namelist()}


def write_pack(pack, files):
    with zipfile.ZipFile(pack, "w", zipfile.ZIP_DEFLATED) as archive:
        for name, data in files.items():
            archive.writestr(name, data)


def sheet_model(source, game, tools, blender, work):
    # sheet.py's panels, drawn with world 1's copy of the map's paper material, world 2's carried beside it, and
    # the map's banks remade by hold.py for both hands, open and, under their folded names, folded.
    cli, texconv = tools
    clips = [a for bank in BANKS + VEHICLE_BANKS
             for a in ("--clip", (BANK_FOLDER / f"1stge_uppb_{bank}.mab").as_posix())]
    model = vanilla_tree(source, work) / "graphics/objects/mapcompass/map.xbg"
    run(cli, "fc2model", "export", model, *clips, "-o", work / "map.fc2model")
    run(sys.executable, HERE / "sheet.py", work / "map.fc2model", work / "sheet.fc2model", work / "sheet.json")
    materials = [SHEET / f"{world}.xbm" for world in render_map.WORLDS]
    # World 1's keeps the name MAPTOP and draws the sheet; the others draw nothing.
    run(cli, "fc2model", "add-material", work / "sheet.fc2model", materials[0], "--from", MAPTOP)
    for material in materials[1:]:
        run(cli, "fc2model", "add-material", work / "sheet.fc2model", material, "--from", MAPTOP,
            "--name", material.stem.upper())
    for held_as in ("open", "folded"):
        run(cli, "fc2model", "extract", hold(blender, work, held_as), "-o", work / held_as, "--all")
    # The packs preview_hold.py draws.
    shutil.copy(work / "open.fc2model", HERE / "work" / "held.fc2model")
    shutil.copy(work / "folded.fc2model", HERE / "work" / "folded.fc2model")
    (LAYER / BANK_FOLDER).mkdir(parents=True, exist_ok=True)
    for bank in BANKS:
        name = f"1stge_uppb_{bank}.mab"
        shutil.copy(work / "open" / "mods" / BANK_FOLDER / name, LAYER / BANK_FOLDER / name)
        shutil.copy(work / "folded" / "mods" / BANK_FOLDER / name, LAYER / BANK_FOLDER / folded_name(name))
    for bank in VEHICLE_BANKS:
        name = f"1stge_uppb_{bank}.mab"
        shutil.copy(work / "open" / "mods" / BANK_FOLDER / name, LAYER / BANK_FOLDER / name)

    (LAYER / SHEET).mkdir(parents=True, exist_ok=True)
    for path in (MODEL, SKELETON, *materials):
        shutil.copy(work / "open" / "mods" / path, LAYER / path)
    low, high = render_map.EDGE[0], render_map.WORLD - render_map.EDGE[0]
    for name in render_map.WORLDS:
        run(cli, "xbm", "set", LAYER / SHEET / f"{name}.xbm", f"DiffuseTexture1={SHEET / f'{name}.xbt'}",
            f"DiffuseColor1={PAPER}", "--remove", "Map", "-g", game)

        # The paper to its trimmed edge, which lies symmetric about the world's middle, worn along its folds.
        png = work / f"{name}-paper.png"
        sheet = Image.open(HERE / "work" / f"{name}-sheet.png").convert("RGB").crop((low, low, high, high))
        sheet = np.asarray(sheet.resize((SHEET_TEXTURE,) * 2, Image.LANCZOS))
        Image.fromarray(paper.folds(sheet, SHEET_TEXTURE / ((high - low) / render_map.SCALE * 1000))).save(png)
        shutil.copy(png, HERE / "work" / png.name)
        run(texconv, "-nologo", "-f", "BC1_UNORM", "-m", 0, "-dx9", "-y", "-o", work, png)
        run(cli, "xbt", "build", png.with_suffix(".dds"), "-o", LAYER / SHEET / f"{name}.xbt")
    return json.loads((work / "sheet.json").read_text())


def folded_set(source, cli, work):
    # MOVE's map branches cloned onto FOLDED_SET and pointed at the folded banks, as fragments; and each folded
    # bank loaded in each world wherever its open twin is, as depload fragments.
    pairs = [((BANK_FOLDER / f"1stge_uppb_{bank}.mab").as_posix().replace("/", "\\"),
              (BANK_FOLDER / folded_name(f"1stge_uppb_{bank}.mab")).as_posix().replace("/", "\\")) for bank in BANKS]
    (work / "pairs.tsv").write_text("".join(f"{old}\t{new}\n" for old, new in pairs), encoding="utf-8")
    retail, cloned, repointed = source / MOVE, work / "cloned.bin", work / "repointed.bin"
    run(cli, "move", "clone", retail, cloned, "--from", MAP_SET, "--to", FOLDED_SET)
    run(cli, "move", "repoint", cloned, repointed, "--weapon", FOLDED_SET, "--map", work / "pairs.tsv")
    shutil.rmtree(LAYER / "graphics/move/movemgr.bin", ignore_errors=True)
    run(cli, "move", "fragments", repointed, "--base", retail, "--out", LAYER / "graphics/move/movemgr.bin")

    labels = {}
    for line in (REPO / "tools/JackAll/assets/fc2.movenames.tsv").read_text(encoding="utf-8").splitlines():
        if not line.startswith("#") and "\t" in line:
            hashed, name = line.split("\t")[:2]
            labels[int(hashed, 16)] = name
    for world, depload in DEPLOADS.items():
        scratch = work / depload.name
        shutil.copy(source / "worlds/worlds" / depload, scratch)
        run(cli, "depload", "decode", scratch, "-o", scratch.with_suffix(".xml"))
        owners, owner = {}, None
        for line in scratch.with_suffix(".xml").read_text(encoding="utf-8").splitlines():
            if line.startswith("\t<") and not line.startswith("\t</"):
                owner = int(re.search(r'crc_ID="(\d+)"', line).group(1))
            elif line.startswith("\t\t") and (found := re.search(r'crc_ID="(\d+)"', line)):
                owners.setdefault(int(found.group(1)), []).append(owner)
        touched = {}
        for old, new in pairs:
            for parent in owners.get(zlib.crc32(old.lower().encode()), []):
                run(cli, "depload", "add", scratch, "--parent", f"{parent:08X}", "--child", new,
                    "--type", "CAnimationResource")
                touched[parent] = new
        out = LAYER / depload
        out.mkdir(parents=True, exist_ok=True)
        for parent, child in touched.items():
            label = labels.get(parent, f"{parent:08X}")
            run(cli, "depload", "add", scratch, "--parent", label, "--child", child, "--type", "CAnimationResource",
                "--fragment", "-o", out / f"{label}.{parent}.xml")
        print(f"{world}: {len(touched)} depload parents")


def compass_model(source, cli, work):
    # The compass's model, its lens on a dimmer glass of its own and its marks shrunk to a point; and the model
    # with its materials, and each material with its textures, as fragments of each world's dependency index that
    # lacks them, so the model loads with its materials.
    tree, pack = work / "vanilla", work / "compass.fc2model"
    run(cli, "fc2model", "export", tree / COMPASS_MODEL, "-o", pack)
    for material in json.loads(zipfile.ZipFile(pack).read("model/mesh.json"))["materials"]:
        game = Path(material.lower().replace("\\", "/"))
        (tree / game).parent.mkdir(parents=True, exist_ok=True)
        shutil.copy(source / "worlds/worlds" / game, tree / game)
    run(cli, "fc2model", "export", tree / COMPASS_MODEL, "-o", pack)
    run(cli, "fc2model", "add-material", pack, LENS, "--from", WATCH_GLASS, "--name", "COMPASSLENS")
    run(cli, "fc2model", "assign-material", pack, "--from", WATCH_GLASS, "--to", LENS)

    files = read_pack(pack)

    def file_of(path):
        return next(e["file"] for e in json.loads(files["manifest.json"])["entries"]
                    if e["path"].lower().replace("/", "\\") == path.lower())

    lens = json.loads(files[file_of(LENS)])
    for value in lens["floats"]:
        if value["key"] in DIMMED:
            value["value"] = [v * GLASS for v in value["value"]]
    files[file_of(LENS)] = json.dumps(lens).encode()
    mesh = json.loads(files["model/mesh.json"])
    marks = {i for i, part in enumerate(mesh["parts"]) if part["name"].startswith(MARKS)}
    for lod in mesh["lods"]:
        for piece in lod["geometry"]:
            if piece["part"] in marks:
                piece["positions"] = [0.0] * len(piece["positions"])
    files["model/mesh.json"] = json.dumps(mesh).encode()
    write_pack(pack, files)
    run(cli, "fc2model", "extract", pack, "-o", work / "compass", "--all")
    for game in (COMPASS_MODEL, Path(LENS)):
        out = LAYER / game
        out.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy(work / "compass" / "mods" / game, out)

    materials = mesh["materials"]
    textures = {m: [t["path"] for t in json.loads(files[file_of(m)])["textures"]] for m in materials}
    nodes = {str(COMPASS_MODEL).replace("/", "\\"): [("CMaterialResource", m) for m in materials]}
    nodes.update({m: [("CTextureResource", t) for t in ts] for m, ts in textures.items()})

    def path_crc(path):
        return zlib.crc32(path.lower().encode())

    for world, depload in DEPLOADS.items():
        xml = work / f"{world}_compass.xml"
        run(cli, "depload", "decode", source / "worlds/worlds" / depload, "-o", xml)
        owned = {int(found.group(1)) for line in xml.read_text(encoding="utf-8").splitlines()
                 if line.startswith("\t<") and not line.startswith("\t</")
                 and (found := re.search(r'crc_ID="(\d+)"', line))}
        out = LAYER / depload
        out.mkdir(parents=True, exist_ok=True)
        added = 0
        for parent, children in nodes.items():
            if path_crc(parent) in owned:
                continue
            body = "".join(f'\t<{kind} crc_ID="{path_crc(child)}" />\n' for kind, child in children)
            name = parent.replace("\\", "/").rsplit("/", 1)[-1].lower()
            (out / f"{name}.{path_crc(parent)}.xml").write_text(
                f'<Resource crc_ID="{path_crc(parent)}">\n{body}</Resource>\n', encoding="utf-8")
            added += 1
        print(f"{world}: the compass's model and {added - 1} of its materials added to the dependency index")


def held_sheet(text, sheet):
    # The map's archetype pointed at the sheet: its descriptor, a graphic object for each panel and bend, its
    # skeleton.
    def floats(values):
        return ",".join("%g" % v for v in values)

    model, skeleton = MODEL, SKELETON
    box = 'bboxMin="%s" bboxMax="%s"' % (floats(sheet["box"][:3]), floats(sheet["box"][3:]))
    panels = [name for name in sheet["nodes"] if name.startswith(("Panel", "Bend"))]
    objects = "".join(f'<object index="{i}" meshName="{n}" boneName="{n}" {box} />' for i, n in enumerate(panels))
    bones = "".join(f'<bone name="{n}" pos="{floats(p)}" rot="{floats(r)}" />'
                    for n, (p, r) in sheet["nodes"].items() if n != "Map")
    descriptor = (f'<hidDescriptor><component class="GraphicComponent" version="2" detail="0">{objects}'
                  f'<resource fileName="{model}" {box} /><skeleton name="Map" pos="0,0,0" rot="1,-0,-0,-0">'
                  f'{bones}</skeleton></component></hidDescriptor>')
    text, count = re.subn(r"<hidDescriptor>.*?</hidDescriptor>", lambda m: descriptor, text, count=1, flags=re.S)
    assert count == 1

    graphic = re.search(r'( *)<object type="object">\s*<value name="hidIndex".*?</object>', text, flags=re.S)
    pad = graphic.group(1)
    replacement = "\n".join(
        "\n".join([f'{pad}<object type="object">',
                   f'{pad}  <value name="hidIndex" type="UInt32">{i}</value>',
                   f'{pad}  <value name="text_objModel" type="String">{model}</value>',
                   f'{pad}  <value name="objModel" type="Hash">{crc(str(model))}</value>',
                   f'{pad}  <value name="hidMeshName" type="String">{n}</value>',
                   f'{pad}  <value name="text_hidNodeName" type="String">{n}</value>',
                   f'{pad}  <value name="hidNodeName" type="Hash">{crc(n)}</value>',
                   f'{pad}  <value name="text_hidNodeNameLOD0" type="String">{n}_LOD0</value>',
                   f'{pad}  <value name="hidNodeNameLOD0" type="Hash">{crc(n + "_LOD0")}</value>',
                   f'{pad}  <value name="hidDetailObject" type="Bool">False</value>',
                   f"{pad}</object>"])
        for i, n in enumerate(panels))
    text = text[:graphic.start()] + replacement + text[graphic.end():]
    text = replace_hashed(text, "fileName", r"graphics\objects\mapcompass\map.xml", str(SHEET / "sheet.xml"))
    return replace_hashed(text, "fileSkeleton", r"graphics\objects\mapcompass\map_ref.skeleton", str(skeleton))


def targets_only(text):
    start = text.index('<object type="MarkerVisibility">')
    end = text.index('<object type="MarkerRepository">', start)
    kinds = "|".join(OTHER_MARKERS)
    tables = re.sub(rf'(<value name="(?:{kinds})" type="Bool">)True(</value>)', r"\1False\2", text[start:end])
    icons = "|".join(OTHER_ICONS)
    return re.sub(rf'(<value name="(?:{icons})" type="String">)[^<]*(</value>)', r"\1\2",
                  text[:start] + tables + text[end:])


def plain_sign(text):
    """A road sign's prototype with its arm toward any objective coloured as the plain sign."""
    start = text.index('<object type="Colors">', text.index(ROAD_SIGN))
    end = text.index("</object>", start)
    colors = text[start:end]
    plain = re.search(r'<value name="None" type="Vector4">(.*?)</value>', colors, re.S).group(1)
    return text[:start] + SIGN_KINDS.sub(lambda kind: kind.group(1) + plain + kind.group(2), colors) + text[end:]


def compass(gps, multi):
    """The GPS's prototype lines given the multiplayer compass's parts, its part name kept, its objectives
    silenced and its screen shrunk away."""
    lines = list(gps)
    for kind in MULTI_PARTS:
        first, last, _ = object_lines(lines, kind)
        multi_first, multi_last, _ = object_lines(multi, kind)
        lines[first:last + 1] = multi[multi_first:multi_last + 1]
    text = "\n".join(lines).replace(*PART_NAME)
    for old, new in SILENCED:
        assert text.count(old) == 1, old
        text = text.replace(old, new)
    for corner in SCREEN_CORNERS:
        text = replace_hashed(text, corner + "Bone", corner + "Corner", SCREEN_ROOT)
    return text


def fragments(source, cli, work, sheet):
    full = work / "full.xml"
    run(cli, "fcb", "decode", source / FULL_LIBRARY, "-o", full)
    full_lines = full.read_text(encoding="utf-8").splitlines()
    multi = next(full_lines[start:end] for name, start, end in prototypes(full_lines) if name == MULTI_COMPASS)
    for library, extracted in LIBRARIES.items():
        xml = work / f"{library[1]}.xml"
        run(cli, "fcb", "decode", source / extracted, "-o", xml)
        lines = xml.read_text(encoding="utf-8").splitlines()
        for name, start, end in prototypes(lines):
            text = "\n".join(lines[start:end])
            if name == "gadgets.Equipped.Map":
                text = targets_only(held_sheet(text.replace(*PLAYER_ARROW), sheet))
            elif name == GPS:
                text = compass(lines[start:end], multi)
            elif VEHICLE_GPS[0] in text:
                text = text.replace(*VEHICLE_GPS)
            elif CASE_BEEP[0] in text:
                text = text.replace(*CASE_BEEP)
            elif any(found.group(2) for found in COMPASS_ICONS.finditer(text)):
                text = COMPASS_ICONS.sub(r"\1\3", text)
            elif ROAD_SIGN in text:
                text = plain_sign(text)
            else:
                continue
            write(fragment_path(LAYER, library, name), text.split("\n"))
            print(f"{'/'.join(library[:2])}: {name}")


def receiver_bank(source, cli, work):
    retail = work / "beep"
    run(cli, "spk", "decode", source / BEEP_BANK, "-o", retail)
    text = (retail / BEEP_BANK.with_suffix(".xml").name).read_text(encoding="utf-8")
    text = re.sub(r' key="[0-9A-F]+"', "", text)
    text = re.sub(r'preamble="[^"]*"', f'preamble="{BEEP_EVENT}"', text)
    for old, new in BEEP_IDS.items():
        text = text.replace(old, new).replace(f"{old[2:]}.ima", f"{new[2:]}.ima")
        if (retail / f"{old[2:]}.ima").exists():
            shutil.copy(retail / f"{old[2:]}.ima", retail / f"{new[2:]}.ima")
    bank = retail / f"{BEEP_EVENT[2:]}.xml"
    bank.write_text(text, encoding="utf-8")
    (LAYER / "soundbinary").mkdir(parents=True, exist_ok=True)
    run(cli, "spk", "encode", bank, "-o", LAYER / "soundbinary" / f"{BEEP_EVENT[2:]}.spk")


def strings():
    for language in (HERE / "strings").glob("*.xml"):
        out = LAYER / "languages" / language.stem
        out.mkdir(parents=True, exist_ok=True)
        shutil.copy(language, out / "oasisstrings.fragment.xml")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--source", default=str(MAIN_TREE / "tmp/gamefiles"), help="the game's archives, extracted")
    parser.add_argument("--game", default=r"C:\Games\Far Cry 2", help="the install the map's model is read from")
    parser.add_argument("--cli", default=str(REPO / "tools/JackAll/src/JackAll.Cli/bin/Release/net10.0/jackall-cli.exe"))
    parser.add_argument("--texconv", default=str(MAIN_TREE / "tools/third-party/FCBConverter/texconv.exe"))
    parser.add_argument("--blender", default=r"C:\Programs\Blender 5.2\blender.exe")
    args = parser.parse_args()
    source, tools = Path(args.source), (args.cli, args.texconv)
    if LAYER.exists():
        shutil.rmtree(LAYER)
    with tempfile.TemporaryDirectory() as work:
        for name in render_map.WORLDS:
            textures(source, tools, Path(work), name)
        sheet = sheet_model(source, args.game, tools, args.blender, Path(work))
        folded_set(source, args.cli, Path(work))
        compass_model(source, args.cli, Path(work))
        fragments(source, args.cli, Path(work), sheet)
        receiver_bank(source, args.cli, Path(work))
    strings()
    print(f"Wrote {LAYER}")


if __name__ == "__main__":
    main()
