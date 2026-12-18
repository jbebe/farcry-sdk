r"""Builds Weapon Customization's model parts and their archetype fragments from game data in tmp\.

For the SPAS-12 it lifts the stock's mesh islands out of FRAME's LOD0 into new parts and turns a copy
into the user's unfolded pose. For the seven suppressor guns it fits Far Cry 3's silencer onto the muzzle as a
SUPPRESSOR part riding the bone that carries the barrel, and makes the can's material. The SPAS-12, the AR-16, the
Dragunov and the M1903, whose own FRAME it cuts (the M1903's scope is cut out for the user's own iron sights,
REAR_SIGHT and FRONT_SIGHT), are written as rebuilt models (weaponcustomization\\<gun>.xbg) and every other gun's parts
as a parts file of their own (weaponcustomization\\<gun>_parts.xbg); only the archetypes the player holds draw either,
so pickups, dropped, stored and soldiers' guns draw the stock model at its stock path, which the layer does not
ship. It checks the .xbg it ships against its source and renders check sheets into work\\.

It also makes the weapon HUD's bullet icons, as fragments of every retail hud.mgb (hud_layer.py).

Inputs (made once, see tmp\\derived\\weapon-parts\\SOURCE.txt, tmp\\derived\\fc3-weapons\\SOURCE.txt and
tmp\\derived\\*-entitylibrary\\SOURCE.txt):
    tmp\\derived\\weapon-parts\\fc2model\\<gun>.fc2model and m1903_irons.json (the user's M1903 iron sights)
    tmp\\derived\\fc3-weapons\\fc2model\\_shared__silencer_smg.fc2model and png\\textures\\silencer_{d,m}.png
    tmp\\derived\\{world1,world2,dlc1,tmpla}-entitylibrary\\entitylibrary.xml

    python -I models\\build_layer.py [gun...]
"""
import os
import re
import shutil
import subprocess
import sys

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np
from matplotlib.collections import PolyCollection
from matplotlib.patches import Rectangle

HERE = os.path.dirname(os.path.abspath(__file__))
MOD = os.path.dirname(HERE)
REPO = os.path.abspath(os.path.join(MOD, "..", ".."))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(REPO, "scripts"))
import fc3_material
import hud_layer
import laser as ls
import sights as sg
import stock_model as sm
from entity_fragments import add_entity_data, crc, fragment_path, object_lines, prototypes, write

# The main tree's gitignored tmp\ holds the game files; a worktree has none of its own.
TMP = os.environ.get("FC2_TMP", r"c:\Projects\FarCry2\tmp")
CLI = os.path.join(TMP, "..", "tools", "JackAll", "src", "JackAll.Cli", "bin", "Release", "net10.0",
                   "jackall-cli.exe")
LAYER = os.path.join(MOD, "layer", "mods")
WORK = os.path.join(MOD, "work")
PACKS = os.path.join(TMP, "derived", "weapon-parts", "fc2model")
FC3 = os.path.join(TMP, "derived", "fc3-weapons")
TEXCONV = os.path.join(TMP, "..", "tools", "third-party", "FCBConverter", "texconv.exe")
GAME = r"C:\Games\Far Cry 2"
# A Weapon material of the game's own, which the can's material is a copy of.
MATERIAL_TEMPLATE = os.path.join(TMP, "gamefiles", "worlds", "worlds", "graphics", "_materials",
                                 "sdore2-m-2008050631030648.xbm")
LIBRARIES = (
    ("world1", ("worlds", "world1", "generated", "entitylibrary.fcb")),
    ("world2", ("worlds", "world2", "generated", "entitylibrary.fcb")),
    ("dlc1", ("downloadcontent", "dlc1", "generated", "entitylibrary.fcb")),
    ("tmpla", ("worlds", "testrange", "generated", "entitylibrary.fcb")),
)

# The guns whose own FRAME mesh the build cuts (the SPAS-12's stock, the scope mounts of the AR-16, the Dragunov and the
# M1903), so each is a rebuilt model at a path of its own, which only the held guns' archetypes draw; every other gun's
# parts are a parts file of their own.
REBUILT = ("spas12", "m16", "dragunov", "sniper_m1903")
# The game path of a rebuilt gun's model and of a standalone gun's parts file, formatted with the gun (the gold AK-47's
# parts differ from the AK-47's in their materials and mounts, so each model has its own).
REBUILT_FILE = "graphics\\weapons\\weaponcustomization\\%s.xbg"
PARTS_FILE = "graphics\\weapons\\weaponcustomization\\%s_parts.xbg"

AXIS = (1, 0, 0)
# The SPAS-12's stock as the user's Blender scene (tmp\derived\weapon-parts\spas12_unfold.blend) poses it unfolded:
# three rigid pieces of FRAME_LOD0, each its islands as (triangles, xmin, ymin, zmin) in model space (3 decimals)
# and its turn from the folded rest to the posed place, a (pivot, axis, degrees) in model space. The rest is
# what retail has, the stock folded forward over the receiver.
GUNS = {
    "spas12": {
        "xbg": r"graphics\weapons\primary\spas12\spas12.xbg",
        "pieces": [
            # The stock: frame, both side plates, two pin caps, two rivets, the latch and three pad rivets, turned
            # almost a half turn about the hinge pin.
            {"cut": [(768, -0.037, -0.002, 0.096), (88, 0.002, 0.001, 0.099), (88, -0.038, 0.001, 0.099),
                     (58, -0.041, 0.010, 0.107), (58, 0.001, 0.010, 0.107), (48, -0.039, 0.089, 0.131),
                     (48, -0.039, 0.042, 0.116), (30, -0.023, 0.183, 0.137), (28, -0.038, 0.270, 0.164),
                     (28, 0.001, 0.270, 0.164), (28, -0.035, 0.271, 0.166)],
             "turn": ((0.0, 0.0149937, 0.1119942), AXIS, 179.8984)},
            # The hinge ring, turned the other way by a seventh of a turn.
            {"cut": [(264, -0.040, 0.004, 0.083)], "turn": ((0.0, 0.0130765, 0.1110992), AXIS, -25.02985)},
            # The butt pad, turned a quarter turn about its own pivot.
            {"cut": [(216, -0.039, 0.206, 0.152)], "turn": ((0.0, 0.0562604, -0.1427949), AXIS, 89.8984)},
        ],
        "variants": [("STOCK_FOLDED", False), ("STOCK_OPEN", True)],
        "carrier": "FRAME",
    },
}
# Each suppressor gun's model, the bone that carries its barrel (the break-off ACCESSORY on the three guns whose
# barrel is a part of its own, FRAME, which no clip moves, on the rest), whether it wears the scaled rifle can, and
# the can's length, diameter and overlap, metres. The overlap is how far the can's rear face sits behind the barrel's
# tip: just behind the muzzle device's rear end so the can covers it, or in front of what stands in the way (the AK's
# front sight, the M1903's front sight ring).
# The rifles wear the DLC silenced shotgun's can (RIFLE_CAN, scaled to RIFLE_DIAMETER across and RIFLE_LENGTH along
# its 0.2798 m by 0.0524 m); the Uzi and the MAC-10 keep Far Cry 3's tube.
RIFLE_CAN = ((716, -0.0290, 0.5145, 0.0496), os.path.join("derived", "dlc1-silenced-shotgun",
                                                          "dlc1_silenced_shotgun.fc2model"))
RIFLE_DIAMETER, RIFLE_LENGTH = 0.048, 0.25
for _name, _model, _carrier, _rifle_can, _length, _diameter, _overlap in (
        ("ak47", "primary\\ak47\\ak47", "FRAME", True, RIFLE_LENGTH, RIFLE_DIAMETER, 0.015),
        ("ak47_gold", "primary\\ak47\\ak47_gold", "FRAME", True, RIFLE_LENGTH, RIFLE_DIAMETER, 0.015),
        ("fn_fal", "primary\\fn_fal\\fn_fal", "ACCESSORY", True, RIFLE_LENGTH, RIFLE_DIAMETER, 0.0735),
        ("g3ka4", "primary\\g3ka4\\g3ka4", "ACCESSORY02", True, RIFLE_LENGTH, RIFLE_DIAMETER, 0.060),
        ("m16", "primary\\m16\\m16", "ACCESSORY", True, RIFLE_LENGTH, RIFLE_DIAMETER, 0.049),
        ("uzi", "secondary\\uzi\\uzi", "FRAME", False, 0.20, 0.040, 0.076),
        ("mac10", "secondary\\mac10\\mac10", "FRAME", False, 0.29, 0.050, 0.037),
        # The M1903's can is slim (0.032 across); its rear face is 0.0235 behind the barrel's tip, clear of the
        # front sight ring.
        ("sniper_m1903", "special\\sniper_m1903\\sniper_m1903", "FRAME", True, RIFLE_LENGTH, 0.032, 0.0235)):
    GUNS[_name] = {"xbg": "graphics\\weapons\\%s.xbg" % _model, "carrier": _carrier, "length": _length,
                   "diameter": _diameter, "overlap": _overlap, "rifle_can": _rifle_can}

# The part each gun's own external scope is cut into (riding FRAME's node), shown unless iron sights are chosen.
# "cut" is a list of island signatures, or IslandSet.select's arguments over FRAME_LOD0: the islands inside the
# (ymin, ymax, zmin) box, plus the `extra` islands outside it (mount clamps reaching down to the receiver);
# signatures are (tris, xmin, ymin, zmin). "lens" is the cluster slot of the external lens
# triangles. "irons" are the model-space points of the sight line, metres: the rear sight's aperture or notch
# and the front sight post's top. The AS50 has no iron sights, so its scope stays on.
SCOPE = "SCOPE_BODY"
# The user's M1903 iron sights: a mesh in model space (sights.user_irons) from their Blender scene.
M1903_IRONS = {"file": os.path.join(TMP, "derived", "weapon-parts", "m1903_irons.json")}
# The AR-16's rear sight, REAR_SIGHT, on the handle's flat top behind the rails (metres, model space): the leaf's rear
# face y, the handle's top z, the large aperture's centre z, and the z of the receiver's shoulders the guard ears stand on.
M16_REAR_SIGHT = {"y": 0.0005, "handle_top": 0.1430, "aperture": 0.1490, "foot": 0.1285}
SCOPES = {
    # PSO-1 on the receiver's side bracket. The bracket, its clamp pieces and the lever are the scope's; the rail on
    # the receiver's right side (z 0.046..0.066) stays. Irons, in ACCESSORY02 as the user edited it (user_edit): the
    # top edges of the tangent leaf's notch (the leaf's rear face y 0.2861, floor z 0.1072, top edge 0.1091) and the front
    # post's top; the eye at the scope's eyepiece plane, on the aim axis measured in game.
    "dragunov": {
        "cut": {"box": (-0.1, 0.30, 0.10),
                "extra": [(96, 0.014, 0.109, 0.046), (106, 0.020, 0.105, 0.093), (44, 0.019, 0.175, 0.085),
                          (50, 0.020, 0.165, 0.088), (22, 0.021, 0.178, 0.052), (42, 0.003, 0.161, 0.097)]},
        "lens": 0, "irons": {"rear": (-0.0001, 0.2861, 0.1091), "front": (-0.0001, 0.8658, 0.1090)},
        "eye_y": -0.0466, "irons_axis": {"x": -0.0001, "z": 0.1310, "up": -0.838}},
    # The carry handle's side plates with their bolts and clips, and the saddle plate under the tube, only hold the
    # scope and go with it; on ACCESSORY the front post (top z 0.151) stays. The handle's solid rear-aperture disc (the
    # 68-triangle island, 3 mm across, at y -0.0076) and the 7 mm aperture prism behind the post's line (the 52-triangle
    # island, y -0.0069..0.0037, z 0.1421..0.1495) are solid and have no hole, so they go with the scope too, and the
    # irons' rear is REAR_SIGHT's aperture (M16_REAR_SIGHT, sights.rear_sight).
    "m16": {"cut": {"box": (-0.03, 0.09, 0.15),
                    "extra": [(304, -0.019, 0.011, 0.147), (68, 0.0031, -0.0076, 0.1444),
                              (52, 0.0008, -0.0069, 0.1421),
                              (120, 0.016, -0.0029, 0.1414), (120, -0.0087, -0.0029, 0.1414),
                              (52, -0.0054, -0.0023, 0.1391), (30, -0.0098, -0.0014, 0.1424),
                              (30, -0.0098, 0.0546, 0.1424)]},
            "lens": 0, "irons": {"rear": (0.0045, M16_REAR_SIGHT["y"] + sg.LEAF_THICK / 2, M16_REAR_SIGHT["aperture"]),
                                 "front": (0.0045, 0.5115, 0.151)}},
    # The Weaver scope on its two mounts. The cut is the user's split (their FRAME_LOD0.003.scope: the 29 metal islands
    # of FRAME's main material) and the scope's two lens islands and two turret islands, which their scene left in FRAME.
    # Irons: the centre of the 2 mm aperture in the rear leaf (plate y 0.1074..0.1090) and the front blade's top,
    # seen from the eyepiece's y ("eye_y").
    "sniper_m1903": {"cut": [(336, -0.0247, 0.0354, 0.1150), (24, -0.0222, 0.3114, 0.1170),
                             (48, -0.0191, 0.2437, 0.1292), (48, 0.0015, 0.2437, 0.1292),
                             (48, 0.0015, 0.2298, 0.1292), (48, -0.0191, 0.2298, 0.1292),
                             (190, -0.0182, 0.2269, 0.1204), (160, -0.0228, 0.2756, 0.1162),
                             (40, -0.0179, 0.0791, 0.1212), (16, -0.0231, 0.1628, 0.1309),
                             (48, -0.0260, 0.1197, 0.1043), (13, -0.0008, 0.2098, 0.1386),
                             (13, -0.0152, 0.1221, 0.1400), (66, -0.0188, 0.1113, 0.1004),
                             (28, -0.0221, 0.1247, 0.1352), (13, -0.0152, 0.2097, 0.1401),
                             (28, -0.0225, 0.2058, 0.1352), (13, -0.0008, 0.1223, 0.1385),
                             (28, -0.0221, 0.1180, 0.1352), (28, -0.0225, 0.2125, 0.1352),
                             (10, 0.0141, 0.1658, 0.1267), (52, -0.0228, 0.1175, 0.1009),
                             (156, -0.0225, 0.0611, 0.1158), (250, -0.0238, 0.1173, 0.1167),
                             (180, -0.0182, 0.1584, 0.1204), (52, -0.0228, 0.2051, 0.1007),
                             (48, -0.0260, 0.2073, 0.1043), (64, -0.0188, 0.1989, 0.1004),
                             (250, -0.0238, 0.2049, 0.1167), (30, -0.0226, 0.3169, 0.1171),
                             (30, -0.0234, 0.0566, 0.1164), (312, -0.0231, 0.1614, 0.1248),
                             (34, 0.0017, 0.1617, 0.1249)],
                     "lens": 0, "irons": {"rear": (-0.00727, 0.1082, 0.10925),
                                          "front": (-0.00723, 0.8557, 0.1091)},
                     "eye_y": 0.0, "irons_axis": {"x": -0.00977, "z": 0.1302, "up": 0.06}}
}
# The cut islands that are the handle's iron sight, not part of the scope drawn on another gun.
M16_IRONS = [(68, 0.0031, -0.0076, 0.1444), (52, 0.0008, -0.0069, 0.1421)]
for _name, _cfg in SCOPES.items():
    if _name in GUNS:
        GUNS[_name]["scope"] = _cfg
    else:
        _model = {"dragunov": "special\\sniper_dragunov\\dragunov"}[_name]
        GUNS[_name] = {"xbg": "graphics\\weapons\\%s.xbg" % _model, "carrier": "FRAME", "scope": _cfg}
GUNS["sniper_m1903"]["iron_sights"] = M1903_IRONS
# The user's Dragunov sights: their ACCESSORY02_LOD0.001 (the tangent leaf raised, the front post's top lowered), written
# over the stock vertices in place, so the sight rides ACCESSORY02 and is always drawn.
GUNS["dragunov"]["user_edit"] = os.path.join(TMP, "derived", "weapon-parts", "dragunov_sights.json")

for _name, _model in (("mp5_sd3", "secondary\\mp5_sd3\\mp5_sd3"), ("m249", "special\\m249saw\\m249"),
                      ("usas12", "primary\\usas12\\usas12"),
                      ("deserteagle", "secondary\\deserteagle\\deserteagle"),
                      ("star_model_p", "secondary\\starmodelp\\star_model_p"), ("pkm", "special\\pkm\\pkm"),
                      ("ithaca", "primary\\ithaca37\\ithaca")):
    GUNS[_name] = {"xbg": "graphics\\weapons\\%s.xbg" % _model, "carrier": "FRAME"}
# The M249's and the PKM's one skinned part is drawn by an entry with no name, and a part riding "FRAME" would stay
# unbound. Their parts ride the root bone, which is model space.
for _name, _root in (("m249", "M249"), ("pkm", "PKM")):
    GUNS[_name].update(carrier=_root, root=_root)

# The sights each gun takes: a HOLO (reflex_a on a rail) and, with "scope", the AR-16's scope on the same rail. The
# rail's rear end is at y0, chosen so the holo's window stands at least 0.15 m ahead of the eye (the model's origin,
# where the stock ADS eye sits); its base plate rests on the receiver's top at z (metres, model space). "mount" is the
# base: "bracket" a plate over the dust cover with two plates down the receiver's side face at x "side", "claw" a plate
# with jaws down the receiver's sides, "plate" a plate alone, "own_rail" nothing: z is then the gun's own rail top and
# the holo clamps on it. "bone" names the bone the sight parts ride in place of the gun's root, for a sight that
# moves with a part of the gun. "irons" are the iron line's rear sight (notch or aperture centre) and front post
# top, measured from the gun's geometry; the rail never stands where they are.
# "axis_z" is the height, in the gun's model space, at which the stock view axis crosses the holo window's depth. The
# stock pose is an animation, not the iron line, so it is measured in game: the window centre's offset from the dot
# down the holo, converted to metres by the opening's size, taken off the eye's rise.
WINDOW_MIN = 0.15
# SCOPE_PSO, the AK's side-mounted PSO-1: the Dragunov's scope (SCOPES["dragunov"]) with its side rail's islands
# (tris, xmin, ymin, zmin: the rail bars, the rail's stand-offs and rivets, which the Dragunov keeps in FRAME), moved
# by (x, y, z) so the rail's inner face meets the AK's left receiver wall (x 0.0159, the dust cover's lower edge) and
# the scope clears the dust cover (top 0.1169) and the rear sight (top 0.1268). The AK has no rail of its own.
PSO_RAIL = [(8, 0.0233, 0.1803, 0.0535), (8, 0.0233, 0.1803, 0.0632), (8, 0.0233, 0.1193, 0.0524),
            (8, 0.0233, 0.1193, 0.0621), (22, 0.0187, 0.1447, 0.0642), (50, 0.0195, 0.1476, 0.0556),
            (49, 0.0146, 0.1074, 0.0459)]
PSO_SHIFT = (-0.0036, 0.0, 0.022)
SIGHTS = {
    "ak47": {"y0": 0.105, "z": 0.119, "mount": "bracket", "side": 0.0165, "scope": "pso", "axis_z": 0.1262,
             "irons": {"rear": (0.0001, 0.235, 0.1245), "front": (0.0001, 0.57, 0.128)}},
    "ak47_gold": {"y0": 0.105, "z": 0.119, "mount": "bracket", "side": 0.0165, "scope": "pso", "axis_z": 0.1262,
                  "irons": {"rear": (0.0001, 0.235, 0.1245), "front": (0.0001, 0.57, 0.128)}},
    "fn_fal": {"y0": 0.105, "z": 0.140, "mount": "claw", "scope": "ar16", "axis_z": 0.1485,
               "irons": {"rear": (0.0064, -0.0182, 0.1487), "front": (0.0064, 0.62, 0.147)}},
    "g3ka4": {"y0": 0.105, "z": 0.159, "mount": "claw", "scope": "ar16", "axis_z": 0.1737,
              "irons": {"rear": (-0.002, 0.008, 0.1685), "front": (-0.002, 0.557, 0.1735)}},
    "mp5_sd3": {"y0": 0.105, "z": 0.1805, "mount": "claw", "scope": False, "axis_z": 0.1961,
                "irons": {"rear": (0.0, -0.037, 0.194), "front": (0.0, 0.335, 0.207)}},
    # On the feed cover's own rail (top z 0.1606, y 0.003..0.153, x +-0.0053), the cover's flat beside it at z 0.158.
    "m249": {"y0": 0.076, "z": 0.1606, "rail_half": 0.0053, "mount": "own_rail", "scope": "ar16", "axis_z": 0.1683,
             "irons": {"rear": (0.0, -0.07, 0.170), "front": (0.0, 0.455, 0.168)}},
    "spas12": {"y0": 0.105, "z": 0.140, "mount": "plate", "scope": False, "axis_z": 0.1502,
               "irons": {"rear": (-0.0178, 0.285, 0.1505), "front": (-0.0178, 0.695, 0.1497)}},
    # On the receiver's own flat-top rail (top z 0.1454, y 0.002..0.175) ahead of REAR_SIGHT, the rear aperture that
    # stands in place of the one in SCOPE_BODY.
    "m16": {"y0": 0.085, "z": 0.1454, "half": 0.0135, "mount": "own_rail", "scope": False, "axis_z": 0.1694,
            "irons": SCOPES["m16"]["irons"], "rear_sight": M16_REAR_SIGHT},
    # The feed cover (CASING, x -0.038..0.005 over the receiver) swings up 100 degrees about its front hinge at y 0.398;
    # the holo and its rail ride the CASING bone, on the cover's flat top (z 0.157, y 0.25..0.37) ahead of the rear
    # leaf (ears y 0.177..0.243). Irons: the leaf's notch (floor z 0.1517..0.1577, ears' tops z 0.1636) and the front
    # blade's top (y 0.897).
    "pkm": {"y0": 0.25, "z": 0.157, "half": 0.0165, "mount": "plate", "bone": "CASING", "axis_z": 0.1635,
            "scope": False, "irons": {"rear": (-0.0165, 0.21, 0.1603), "front": (-0.0165, 0.897, 0.1505)}},
    # On the receiver's flat top (z 0.0964, y 0.16..0.25) ahead of the rear aperture ring (y 0.133..0.144, centre z
    # 0.1014); the front bead tops at z 0.0968 (y 0.8125). The pump's fore-end lies below, at z 0.019..0.072.
    "ithaca": {"y0": 0.155, "z": 0.0964, "mount": "plate", "scope": False, "axis_z": 0.1012,
               "irons": {"rear": (-0.0017, 0.138, 0.1014), "front": (-0.0016, 0.8125, 0.0968)}},
}
for _name, _cfg in SIGHTS.items():
    GUNS[_name]["sights"] = _cfg
# The laser's place on each gun: the part carrying the handguard there, the lens face's y, the axis's x and z, and
# the handguard's left face x where the clamp meets it. Metres, model space; the module's axis runs along +y.
LASERS = {
    "ak47": ("FRAME", 0.40, -0.0245, 0.090, -0.013),
    "ak47_gold": ("FRAME", 0.40, -0.0245, 0.090, -0.013),
    "fn_fal": ("ACCESSORY", 0.60, -0.024, 0.113, -0.013),
    "g3ka4": ("ACCESSORY02", 0.50, -0.033, 0.130, -0.022),
    "m16": ("ACCESSORY", 0.488, -0.0285, 0.108, -0.0175),
    "mp5_sd3": ("ACCESSORY02", 0.43, -0.031, 0.143, -0.0199),
    "uzi": ("FRAME", 0.225, -0.025, 0.088, -0.014),
    "mac10": ("FRAME", 0.15, -0.042, 0.095, -0.031),
    "m249": ("M249", 0.385, -0.0325, 0.110, -0.0215),
    # In the valley between the barrel and the magazine tube, touching both.
    "spas12": ("FRAME", 0.72, -0.0322, 0.099, -0.0255),
    # Below the charging rod that runs along the shroud's left (z 0.119..0.129).
    "usas12": ("ACCESSORY02", 0.44, -0.0312, 0.097, -0.0202),
    # In the valley between the barrel (centre z 0.1135, radius 0.0106) and the gas tube (z 0.0825, 0.0109), ahead of the
    # gas block (to y 0.545) and the bipod's hinge ring (from y 0.72).
    "pkm": ("PKM", 0.70, -0.0315, 0.098, -0.0271),
    # In the valley between the barrel (z 0.0745, radius 0.0134) and the magazine tube (z 0.0455, 0.0131), ahead of the
    # fore-end, whose front stands at y 0.4936 and which only travels back (0.092), and short of the tube's cap (y 0.6).
    "ithaca": ("FRAME", 0.598, -0.0210, 0.0597, -0.0150),
}
for _name, _cfg in LASERS.items():
    GUNS[_name]["laser"] = dict(zip(("carrier", "y", "x", "z", "face"), _cfg))
# The pistols' laser, a module slung under the frame's dust cover just ahead of the trigger guard: the part carrying the
# frame, the lens face's y, the axis's x (the bore's) and z, the frame's underside z where the module's straps meet it,
# the module's length and diameter. Metres, model space.
UNDER_LASERS = {
    # The frame's underside is flat at z 0.0613 from y 0.125 to the muzzle and rises to meet the guard's front at y 0.108
    # (z 0.0547); the guard's front is at y 0.0983 (z 0.05). The slide's underside is z 0.065, its travel above.
    "deserteagle": ("FRAME", 0.157, 0.0032, 0.0513, 0.0597, 0.045, 0.016),
    # The dust cover's underside is flat at z 0.0824 from y 0.04 to 0.085; the guard's front is at y 0.028.
    "star_model_p": ("FRAME", 0.083, 0.0015, 0.0734, 0.0830, 0.045, 0.014),
}
for _name, _cfg in UNDER_LASERS.items():
    GUNS[_name]["laser"] = dict(zip(("carrier", "y", "x", "z", "top", "length", "diameter"), _cfg))
DATA = "WeaponCustomization."
# Where the eye is behind the rear sight, metres, until a measurement in game replaces it.
EYE_BEHIND_REAR = 0.08

CAN = "SUPPRESSOR"


def run(*args):
    subprocess.run(args, check=True, stdout=subprocess.DEVNULL)


def key(path):
    return path.replace("/", "\\").lower()


# How far REAR_SIGHT's bounds reach along the bore, metres, so the engine does not cull it close to the eye.
REAR_SIGHT_CULL_REACH = 0.25


def build_model(name, cfg):
    """Edit the gun's pack, write the xbg into the layer, return what the fragment and report need."""
    pack_module = sm.load_pack_module()
    pack = pack_module.Pack.load(os.path.join(PACKS, name + ".fc2model"))
    mesh = pack.mesh()
    original = pack.mesh()
    counts = {"lifted_tris": 0, "frame_tris_before": 0, "new_tris": 0, "changed": set()}
    # New part -> the bone that carries it.
    parts = {}
    if "variants" in cfg:
        counts.update(sm.split_stock(mesh, cfg["pieces"], cfg["variants"]))
        counts["new_tris"] = counts["lifted_tris"] * len(cfg["variants"])
        counts["changed"] = {"FRAME_LOD0"}
        parts.update((v[0], cfg["carrier"]) for v in cfg["variants"])
    if "scope" in cfg:
        cut = sm.split_stock(mesh, [{"cut": cfg["scope"]["cut"]}], [(SCOPE, False)])
        counts["lifted_tris"] += cut["lifted_tris"]
        counts["new_tris"] += cut["lifted_tris"]
        counts["frame_tris_before"] = cut["frame_tris_before"]
        counts["changed"] = {"FRAME_LOD0"}
        parts[SCOPE] = "FRAME"
    if "length" in cfg:
        can = add_can(mesh, cfg)
        counts["new_tris"] += can.pop("new_tris")
        counts.update(can)
        parts[CAN] = cfg["carrier"]
    if "user_edit" in cfg:
        counts["edited"] = sg.user_edit(mesh, cfg["user_edit"])
        counts["changed"] = counts["changed"] | {"ACCESSORY02_LOD0"}
    if "iron_sights" in cfg:
        for part, pieces in sg.user_irons(mesh, **cfg["iron_sights"]).items():
            counts["new_tris"] += sm.add_pieces(mesh, part, "FRAME", pieces)
            parts[part] = "FRAME"
    sight = None
    if "sights" in cfg:
        sight = add_sights(mesh, original, cfg)
        carrier = cfg["sights"].get("bone", cfg.get("root", "FRAME"))
        for part, pieces in sight["parts"].items():
            counts["new_tris"] += sm.add_pieces(mesh, part, carrier, pieces)
            parts[part] = carrier
    if sg.REAR_SIGHT in parts:
        sm.reach_along_bore(mesh, sg.REAR_SIGHT + "_LOD0", REAR_SIGHT_CULL_REACH)
    laser = None
    if "laser" in cfg:
        laser = add_laser(mesh, cfg["laser"])
        counts["new_tris"] += laser["tris"]
        parts[ls.LASER] = cfg["laser"]["carrier"]
    counts["laser"] = laser
    sm.grow_model_bounds(mesh, [p + "_LOD0" for p in parts])
    new_parts = {}
    for part, bone in parts.items():
        i = sm.part_index(mesh, part + "_LOD0")
        new_parts[part] = {"bounds": mesh["parts"][i]["bounds"], "bone": bone}
    counts.update(parts=new_parts, box=mesh["box"], original=original, built=mesh, carrier=cfg["carrier"], sight=sight,
                  laser_carrier=cfg["laser"]["carrier"] if laser else None)
    # No gun's stock .xbg is shipped: the layer holds the rebuilt model or the parts alone, at paths of its own.
    stock = os.path.join(LAYER, *cfg["xbg"].split("\\"))
    if os.path.exists(stock):
        os.remove(stock)
    rebuilt = name in REBUILT
    counts.update(rebuilt=rebuilt, file=(REBUILT_FILE if rebuilt else PARTS_FILE) % name)
    target = os.path.join(LAYER, *counts["file"].split("\\"))
    if rebuilt:
        counts["xbg"] = write_xbg(pack, mesh, name, target)
        return counts
    counts["after"] = mesh
    counts["xbg"] = write_xbg(pack, sm.parts_only(mesh, list(parts)), name + "_parts", target)
    return counts


def write_xbg(pack, mesh, name, target):
    """Save `mesh` as the pack's document, work\\<name>.fc2model, and extract its .xbg to `target` if given;
    returns `target`."""
    pack.replace_document(pack.model, mesh)
    out = os.path.join(WORK, name + ".fc2model")
    os.makedirs(WORK, exist_ok=True)
    pack.save(out)
    if target:
        extract = os.path.join(WORK, "extract", name)
        shutil.rmtree(extract, ignore_errors=True)
        run(CLI, "fc2model", "extract", out, "-o", extract)
        rel = os.path.join(*pack.model.split("/"))
        os.makedirs(os.path.dirname(target), exist_ok=True)
        shutil.copyfile(os.path.join(extract, "mods", rel), target)
    return target


def add_can(mesh, cfg):
    """Fit the silencer on the muzzle, its rear face its overlap behind the barrel's tip along the bore."""
    if cfg["rifle_can"]:
        signature, path = RIFLE_CAN
        donor = sm.island_donor(sm.load_mesh(os.path.join(TMP, path)), signature)
        mesh["materials"].append(fc3_material.RIFLE_MATERIAL)
    else:
        donor = sm.load_mesh(os.path.join(FC3, "fc2model", "_shared__silencer_smg.fc2model"))
        mesh["materials"].append(fc3_material.MATERIAL)
    tip, fire = sm.muzzle(mesh)
    overlap = cfg["overlap"]
    rear = tip - (0, overlap, 0)
    tris = sm.add_suppressor(mesh, donor, CAN, cfg["carrier"], rear, cfg["length"], cfg["diameter"],
                             len(mesh["materials"]) - 1)
    return {"new_tris": tris, "tip": tip, "fire_offset": fire, "rear": rear, "length": cfg["length"],
            "overlap": overlap}


def add_laser(mesh, spec):
    """Fit the LASER part: the silencer's tube as a small laser module held to the handguard's left face by clamps,
    a lens disc at its front. Returns its triangle count and the emitter (the lens face's centre)."""
    donor = sm.load_mesh(os.path.join(FC3, "fc2model", "_shared__silencer_smg.fc2model"))
    if "top" in spec:
        pieces, lens = ls.build_under(donor, fc3_material.MATERIAL, spec["x"], spec["y"], spec["z"], spec["top"],
                                      spec["length"], spec["diameter"])
    else:
        pieces, lens = ls.build(donor, fc3_material.MATERIAL, spec["x"], spec["y"], spec["z"], spec["face"])
    return {"tris": sm.add_pieces(mesh, ls.LASER, spec["carrier"], pieces), "lens": lens}


def add_sights(mesh, original, cfg):
    """Fit HOLO (and SCOPE_AR16 on the guns that take it) onto the gun's rail position; returns what the report and
    the data keys need. Both sights carry their own copy of the rail and mount, so each look is whole by itself."""
    s = cfg["sights"]
    bx = float(sm.muzzle(original)[0][0])
    y0, z = s["y0"], s["z"]
    metal, uv = sg.main_metal(mesh)
    # How wide the receiver is where the base plate lies.
    hidden = {"SCOPE_HI_LOD0", "SCOPE_BODY_LOD0", CAN + "_LOD0"}
    points = np.concatenate([t.reshape(-1, 3) for p in mesh["parts"] if p["name"].endswith("_LOD0")
                             and p["name"] not in hidden and not p["name"].startswith("STOCK")
                             for _, t in sm.model_points(mesh, p["name"])])
    near = points[(points[:, 2] > z - 0.003) & (points[:, 2] < z + 0.0005) & (points[:, 1] >= y0)
                  & (points[:, 1] <= y0 + sg.RAIL_LENGTH)]
    half = s.get("half") or float(np.clip(np.abs(near[:, 0] - bx).max() if len(near) else 0.015, 0.010, 0.023))
    as50 = sm.load_mesh(os.path.join(PACKS, "as50.fc2model"))
    bar = sg.pieces_of(as50, "FRAME_LOD0", sm.IslandSet(as50).pick([sg.AS50_BAR]))
    mount = []
    bed = (half, half)
    if s["mount"] == "bracket":
        bed = (half, s["side"] + 0.003 - bx)
        mount += sg.side_clamp(bx + s["side"], y0, z, metal, uv)
    donor = sm.load_mesh(os.path.join(FC3, "fc2model", "_shared__reflex_a.fc2model"))
    holo = sg.reflex(donor, fc3_material.REFLEX.material)
    centre, half_w, half_h = sg.window(holo)
    if s["mount"] == "own_rail":
        # The gun's own rail top is z: what the holo's body has over the rail (its middle, within the rail's half width
        # "rail_half", else all of it) rests on it, with nothing added between; the jaws beside go down past it.
        z_rail = z
        body = np.concatenate([p["pos"] for p in holo])
        body = body[np.abs(body[:, 0]) < s.get("rail_half", np.inf)]
        z_clamp = z - float(body[:, 2].min())
    else:
        base, z_rail = sg.rail(bar, bx, y0, z, metal, uv, bed)
        mount += base
        z_clamp = z_rail
    if s["mount"] == "claw":
        mount += sg.claws(bx, y0, z, half, metal, uv)
    origin = np.array([bx, y0 + 0.004 + sg.REFLEX_REAR, z_clamp])
    out = {"parts": {sg.HOLO: mount + sg.moved(holo, origin)}, "z_rail": z_rail, "half": half,
           "window": (centre + origin, half_w, half_h)}
    if "rear_sight" in s:
        out["parts"][sg.REAR_SIGHT] = sg.rear_sight(metal, uv, bx, **s["rear_sight"])
    if s["scope"] == "pso":
        dragunov = sm.load_mesh(os.path.join(PACKS, "dragunov.fc2model"))
        islands = sm.IslandSet(dragunov)
        scope = sg.pieces_of(dragunov, "FRAME_LOD0", islands.cut(SCOPES["dragunov"]["cut"]))
        scope += sg.pieces_of(dragunov, "FRAME_LOD0", islands.cut(PSO_RAIL))
        shift = np.array(PSO_SHIFT)
        out["parts"][sg.SCOPE_PSO] = sg.moved(scope, shift)
        out["ocular"] = np.array(sg.PSO_OCULAR) + shift
        out["ocular_radius"] = sg.PSO_OCULAR_RADIUS
        out["shift"] = shift
        out["scope_part"] = sg.SCOPE_PSO
    elif s["scope"] == "ar16":
        m16 = sm.load_mesh(os.path.join(PACKS, "m16.fc2model"))
        cut = dict(SCOPES["m16"]["cut"])
        cut["extra"] = [e for e in cut["extra"] if e not in M16_IRONS]
        scope = sg.pieces_of(m16, "FRAME_LOD0", sm.IslandSet(m16).cut(cut))
        everything = np.concatenate([p["pos"] for p in scope])
        lens = next(p for p in scope if "2008040342572454" in p["mat"])["pos"]
        axis = np.array([(lens[:, 0].min() + lens[:, 0].max()) / 2, 0, (lens[:, 2].min() + lens[:, 2].max()) / 2])
        shift = np.array([bx - axis[0], y0 + 0.002 - everything[:, 1].min(), z_rail - everything[:, 2].min()])
        out["parts"][sg.SCOPE_AR16] = mount + sg.moved(scope, shift)
        out["ocular"] = np.array(sg.M16_OCULAR) + shift
        out["ocular_radius"] = sg.OCULAR_RADIUS
        out["shift"] = shift
        out["scope_part"] = sg.SCOPE_AR16
    return out


def tri_table(mesh):
    """Triangle count per part name."""
    table = {}
    for lod in mesh["lods"]:
        for g in lod["geometry"]:
            name = mesh["parts"][g["part"]]["name"]
            table[name] = table.get(name, 0) + len(g["indices"]) // 3
    return table


def reexport(name, xbg):
    """The mesh document of the layer's .xbg, as the game will read it."""
    re_pack = os.path.join(WORK, name + "_reexport.fc2model")
    run(CLI, "fc2model", "export", xbg, "-o", re_pack, "--no-actor")
    return sm.load_mesh(re_pack)


def fitted(info, after):
    """Where the can and the laser stand in `after`, the layer's .xbg as the game will read it: on their carrier's
    node, drawn by the _LOD0 name, the can's box and the lens face where they were fitted, the laser's axis parallel
    to the bore. Returns the report lines and whether they hold."""
    lines, ok = [], True
    if "tip" in info:
        part = after["parts"][sm.part_index(after, CAN + "_LOD0")]
        node = after["nodes"][part["placement_node"]]["name"]
        points = np.concatenate([t.reshape(-1, 3) for _, t in sm.model_points(after, CAN + "_LOD0")])
        low, high = points.min(0), points.max(0)
        expected = info["rear"]
        placed = (abs(low[1] - expected[1]) < 1e-4 and abs(high[1] - low[1] - info["length"]) < 1e-4
                  and abs((low[0] + high[0]) / 2 - expected[0]) < 1e-4
                  and abs((low[2] + high[2]) / 2 - expected[2]) < 1e-4)
        lines.append("  %s_LOD0 on node %s, y %.4f..%.4f, centre x %.4f z %.4f, %.4f across"
                     % (CAN, node, low[1], high[1], (low[0] + high[0]) / 2, (low[2] + high[2]) / 2,
                        high[0] - low[0]))
        ok = ok and placed and node == info["carrier"]
    if info["laser"]:
        part = after["parts"][sm.part_index(after, ls.LASER + "_LOD0")]
        node = after["nodes"][part["placement_node"]]["name"]
        points = np.concatenate([t.reshape(-1, 3) for _, t in sm.model_points(after, ls.LASER + "_LOD0")])
        lens = info["laser"]["lens"]
        found = abs(points[:, 1].max() - lens[1]) < 1e-4
        lines.append("  %s_LOD0 on node %s, y %.4f..%.4f (lens face %.4f), x %.4f..%.4f, z %.4f..%.4f, %d tris"
                     % (ls.LASER, node, points[:, 1].min(), points[:, 1].max(), lens[1], points[:, 0].min(),
                        points[:, 0].max(), points[:, 2].min(), points[:, 2].max(), info["laser"]["tris"]))
        ok = ok and found and node == info["laser_carrier"]
    return lines, ok


def stock_shipped(name):
    """Whether the layer holds the gun's stock .xbg."""
    return os.path.exists(os.path.join(LAYER, *GUNS[name]["xbg"].split("\\")))


def validate_parts(name, info):
    """Re-export the layer's parts file and check it against the gun's stock model and the parts as built: a part
    in every LOD tier (in full at LOD0, a degenerate stub after), the part names and bounds, the nodes, LOD
    distances and metrics of the stock, only the materials the parts use, and no stock gun .xbg shipped."""
    after = reexport(name + "_parts", info["xbg"])
    stock, built = info["original"], tri_table(info["after"])
    tiers = len(stock["lods"])
    problems = []
    expected = {"%s_LOD%d" % (part, tier) for part in info["parts"] for tier in range(tiers)}
    names = {p["name"] for p in after["parts"]}
    if names != expected:
        problems.append("parts differ: missing %s, extra %s" % (sorted(expected - names), sorted(names - expected)))
    for tier, lod in enumerate(after["lods"]):
        if lod["distance"] != stock["lods"][tier]["distance"]:
            problems.append("LOD %d distance %s, the gun's %s" % (tier, lod["distance"], stock["lods"][tier]["distance"]))
        for part in info["parts"]:
            if "%s_LOD%d" % (part, tier) not in names:
                continue
            i = sm.part_index(after, "%s_LOD%d" % (part, tier))
            geometries = [g for g in lod["geometry"] if g["part"] == i]
            tris = sum(len(g["indices"]) // 3 for g in geometries)
            if tier == 0 and tris != built[part + "_LOD0"]:
                problems.append("%s_LOD0 holds %d tris, built %d" % (part, tris, built[part + "_LOD0"]))
            if tier >= sm.STUB_FROM_TIER and tris != sm.STUB_TRIS:
                problems.append("%s_LOD%d holds %d tris, not a %d-triangle stub" % (part, tier, tris, sm.STUB_TRIS))
            if tier >= sm.STUB_FROM_TIER and any(np.ptp(np.array(g["positions"]).reshape(-1, 3), axis=0).max() > 0 for g in geometries):
                problems.append("%s_LOD%d's triangle is not degenerate" % (part, tier))
            if after["parts"][i]["lod_metric"] != stock["parts"][sm.part_index(stock, "FRAME_LOD%d" % tier)]["lod_metric"]:
                problems.append("%s_LOD%d has the wrong LOD metric" % (part, tier))
            if not np.allclose(after["parts"][i]["bounds"], info["parts"][part]["bounds"], atol=1e-4):
                problems.append("%s_LOD%d bounds differ from the built part's" % (part, tier))
    keep = lambda mesh: [(n["name"], np.round(n["translation"], 5).tolist(), np.round(n["rotation"], 5).tolist())
                         for n in mesh["nodes"]]
    if keep(after) != keep(stock):
        problems.append("node table differs from the gun's")
    used = {after["materials"][c["material_index"]] for p in after["parts"] for c in p["clusters"]}
    if used != set(after["materials"]):
        problems.append("materials not used by a part: %s" % sorted(set(after["materials"]) - used))
    if stock_shipped(name):
        problems.append("the stock gun's .xbg is shipped")
    fit_lines, fit_ok = fitted(info, after)
    lines = ["%s: %s, %d parts in %d LOD tiers, %d bytes" % (name, info["file"], len(info["parts"]), tiers,
                                                          os.path.getsize(info["xbg"]))]
    lines += fit_lines + ["  " + p for p in problems]
    return lines, fit_ok and not problems


def validate(name, info):
    """Re-export a rebuilt model's xbg and compare it with the source: parts, triangles, untouched LODs."""
    after = reexport(name, info["xbg"])
    before = info["original"]
    t0, t1 = tri_table(before), tri_table(after)
    lines = ["%s: %s, %d parts -> %d parts, %d bytes" % (name, info["file"], len(t0), len(t1),
                                                         os.path.getsize(info["xbg"]))]
    shipped = stock_shipped(name)
    if shipped:
        lines.append("  the stock gun's .xbg is shipped")
    for part in sorted(set(t0) | set(t1)):
        if t0.get(part) != t1.get(part):
            lines.append("  %-22s %s -> %s tris" % (part, t0.get(part, "-"), t1.get(part, "-")))
    # Every geometry entry of a part the edit did not touch must come back with the same floats.
    same = differ = 0
    index0 = {(before["parts"][g["part"]]["name"], g["cluster"]): g
              for lod in before["lods"] for g in lod["geometry"]}
    for lod in after["lods"]:
        for g in lod["geometry"]:
            pname = after["parts"][g["part"]]["name"]
            if pname in info["changed"] or pname not in t0:
                continue
            old = index0[(pname, g["cluster"])]
            ok = old["indices"] == g["indices"] and all(
                np.array_equal(np.float32(old[c]), np.float32(g[c])) for c in sm.CHANNELS if c in old)
            same += ok
            differ += not ok
    lines.append("  other geometry entries identical: %d, different: %d" % (same, differ))
    info["after"] = after
    held = sum(t1[p + "_LOD0"] for p in info["parts"])
    lost = t0["FRAME_LOD0"] - t1["FRAME_LOD0"]
    lines.append("  FRAME_LOD0 lost %d tris, new parts hold %d" % (lost, held))
    ok = differ == 0 and lost == info["lifted_tris"] and held == info["new_tris"] and not shipped
    fit_lines, fit_ok = fitted(info, after)
    lines += fit_lines
    ok = ok and fit_ok
    if SCOPE in info["parts"]:
        part = after["parts"][sm.part_index(after, SCOPE + "_LOD0")]
        node = after["nodes"][part["placement_node"]]["name"]
        lines.append("  %s_LOD0 on node %s, SCOPE_HI_LOD0 %s -> %s tris" % (
            SCOPE, node, t0["SCOPE_HI_LOD0"], t1["SCOPE_HI_LOD0"]))
        ok = ok and node == "FRAME" and t0["SCOPE_HI_LOD0"] == t1["SCOPE_HI_LOD0"]
    return lines, ok


def hits_on_ray(triangles, origin, direction, lo, hi):
    """Parameters t in [lo, hi] at which the ray meets any of the (T,3,3) triangles (Moller-Trumbore)."""
    a, b, c = triangles[:, 0], triangles[:, 1], triangles[:, 2]
    e1, e2 = b - a, c - a
    p = np.cross(direction, e2)
    det = np.einsum("ij,ij->i", e1, p)
    ok = np.abs(det) > 1e-12
    inv = np.where(ok, 1 / np.where(ok, det, 1), 0)
    s = origin - a
    u = np.einsum("ij,ij->i", s, p) * inv
    q = np.cross(s, e1)
    v = (q @ direction) * inv
    t = np.einsum("ij,ij->i", e2, q) * inv
    return np.flatnonzero(ok & (u >= 0) & (v >= 0) & (u + v <= 1) & (t >= lo) & (t <= hi))


def sights(cfg, info):
    """Measure the scope's axis and the iron sight line on the source model; returns (report lines, data).

    The scope axis runs through the centres of the cut scope's rearmost and foremost external lens islands. The
    line of sight is the iron line from the eyepiece's plane to the front post, five rays 1 mm apart, against every
    LOD0 triangle of the rebuilt model but SCOPE_HI and SCOPE_BODY.
    """
    scope = cfg["scope"]
    mesh = info["original"]
    islands = sm.IslandSet(mesh)
    masks = islands.cut(scope["cut"])
    lenses = [(low, high) for slot, label, _, low, high in islands.islands()
              if slot == scope["lens"] and masks[slot][islands.labels[slot] == label].all()]
    rear_lens = min(lenses, key=lambda l: l[0][1])
    front_lens = max(lenses, key=lambda l: l[0][1])
    eye = (rear_lens[0] + rear_lens[1]) / 2
    objective = (front_lens[0] + front_lens[1]) / 2
    tip, _ = sm.muzzle(mesh)
    axis = objective - eye

    def at(a, d, y):
        return a + d * ((y - a[1]) / d[1])

    data = {"eye": eye, "objective": objective, "bore": tip, "irons": None}
    lines = ["  bore (barrel tip centre) x %.4f z %.4f; scope axis: eyepiece (%.4f, %.4f, %.4f) objective "
             "(%.4f, %.4f, %.4f), pitch %.3f deg, yaw %.3f deg"
             % (tip[0], tip[2], *eye, *objective, np.degrees(np.arctan2(axis[2], axis[1])),
                np.degrees(np.arctan2(axis[0], axis[1])))]
    lines.append("  scope axis height above bore at the eyepiece %.4f m, lateral %.4f m"
                 % (eye[2] - tip[2], eye[0] - tip[0]))
    irons = scope["irons"]
    if not irons:
        return lines + ["  no iron sights on this model"], data
    rear, front = np.array(irons["rear"], float), np.array(irons["front"], float)
    d = front - rear
    data.update(irons=(rear, front))
    at_rear = at(eye, axis, rear[1])
    at_eye = at(rear, d, eye[1])
    lines.append("  iron line: rear (%.4f, %.4f, %.4f) front post top (%.4f, %.4f, %.4f), length %.4f; pitch to "
                 "the bore %.3f deg, yaw %.3f deg; %.4f m above the bore at the rear sight, %.4f at the post"
                 % (*rear, *front, d[1], np.degrees(np.arctan2(d[2], d[1])), np.degrees(np.arctan2(d[0], d[1])),
                    rear[2] - tip[2], front[2] - tip[2]))
    lines.append("  at the rear sight (y %.4f): iron line minus scope axis dz %.4f, dx %.4f"
                 % (rear[1], rear[2] - at_rear[2], rear[0] - at_rear[0]))
    lines.append("  at the eyepiece (y %.4f): iron line extended back is dz %.4f, dx %.4f from the scope axis"
                 % (eye[1], at_eye[2] - eye[2], at_eye[0] - eye[0]))
    after = info["after"]
    triangles = np.concatenate([tris for p in after["parts"] if p["name"].endswith("_LOD0")
                                and p["name"] not in NOT_SEEN
                                for _, tris in sm.model_points(after, p["name"])])
    direction = d / np.linalg.norm(d)
    start = at_eye
    reach = np.linalg.norm(front - start) - POST_CLEAR
    blocked = 0
    for dx, dz in ((0, 0), (0.001, 0), (-0.001, 0), (0, 0.001), (0, -0.001)):
        origin = start + [dx, 0, dz]
        hits = hits_on_ray(triangles, origin, direction, 0, reach)
        blocked += bool(len(hits))
        if (dx, dz) == (0, 0):
            for i in hits:
                centre = triangles[i].mean(0)
                lines.append("    centre ray meets a triangle at y %.4f z %.4f" % (centre[1], centre[2]))
    lines.append("  line of sight eyepiece plane -> post, scope off: %d of 5 rays blocked" % blocked)
    return lines, data


def shade(ax, tris, ix, iy, colour, alpha, slab=None):
    """Draws the (T,3,3) triangles seen along the axes ix (right) and iy (up); `slab` = (axis, lo, hi) keeps the
    triangles whose centre on that axis lies inside."""
    if slab:
        centre = tris.mean(1)[:, slab[0]]
        tris = tris[(centre >= slab[1]) & (centre <= slab[2])]
    if len(tris):
        ax.add_collection(PolyCollection(tris[:, :, [ix, iy]], facecolors=colour, edgecolors="none", alpha=alpha))


def render(name, suffix, mesh, skip, views, draw, shape=(2, 2), figsize=(20, 12)):
    """work\\sheets\\<name><suffix>.png: `mesh`'s LOD0 parts but those in `skip`, on a grid of `shape`. `views` is
    called with the parts' bounding box (low, high) and returns what `draw(ax, view, mesh, parts, low, high)` draws,
    one axes each. Returns the path."""
    parts = [p["name"] for p in mesh["parts"] if p["name"].endswith("_LOD0") and p["name"] not in skip]
    everything = np.concatenate([t.reshape(-1, 3) for p in parts for _, t in sm.model_points(mesh, p)])
    low, high = everything.min(0), everything.max(0)
    fig, axes = plt.subplots(*shape, figsize=figsize, squeeze=False)
    for ax, view in zip(axes.ravel(), views(low, high)):
        draw(ax, view, mesh, parts, low, high)
        ax.set_aspect("equal")
        ax.grid(alpha=0.3)
    os.makedirs(os.path.join(WORK, "sheets"), exist_ok=True)
    path = os.path.join(WORK, "sheets", name + suffix + ".png")
    fig.tight_layout()
    fig.savefig(path, dpi=70)
    plt.close(fig)
    return path


def sheet(name, cfg, info):
    """Views of LOD0, FRAME grey. The SPAS-12: side and top, STOCK_FOLDED blue, STOCK_OPEN orange. A can: side,
    top, front and the side's muzzle end, SUPPRESSOR orange, the part carrying the barrel blue, FX_FIRE a red dot."""
    can = "tip" in info
    named = {"FRAME_LOD0": "#aaa", CAN + "_LOD0": "#d52"} if can else \
            {"FRAME_LOD0": "#aaa", "STOCK_FOLDED_LOD0": "#38c", "STOCK_OPEN_LOD0": "#d52"}
    if can and cfg["carrier"] != "FRAME":
        named[cfg["carrier"] + "_LOD0"] = "#38c"
    views = [(1, 2, "side (y right, z up)", None), (1, 0, "top (y right, x up)", None)]
    if can:
        views += [(0, 2, "front (x right, z up)", None),
                  (1, 2, "side, muzzle end", (info["tip"][1] - 0.2, info["tip"][1] + cfg["length"]))]

    def draw(ax, view, mesh, parts, low, high):
        ix, iy, title, window = view
        fire = np.array(mesh["nodes"][sm.node_index(mesh, "FX_FIRE")]["translation"])
        for part in sorted(parts, key=lambda n: n in named and n != "FRAME_LOD0"):
            for _, tris in sm.model_points(mesh, part):
                shade(ax, tris, ix, iy, named.get(part, "#ddd"), 0.65)
        ax.plot(fire[ix], fire[iy], "r.", markersize=9)
        ax.set_xlim(*(window if window else (low[ix] - 0.02, high[ix] + 0.02)))
        ax.set_ylim(low[iy] - 0.02, high[iy] + 0.02)
        ax.set_title("%s LOD0 %s: FRAME grey, %s" % (name, title, ", ".join(
            "%s %s" % (n[:-5], {"#38c": "blue", "#d52": "orange"}[c]) for n, c in named.items() if c != "#aaa")))

    skip = ("HOLO_LOD0", "SCOPE_AR16_LOD0", "SCOPE_PSO_LOD0", "LASER_LOD0")
    return render(name, "", info["built"], skip, lambda low, high: views, draw,
                  (len(views) // 2 + len(views) % 2, 2 if can else 1), (18, 11))


def laser_sheet(name, cfg, info):
    """work\\sheets\\<gun>_laser.png: the front half of the gun's LOD0 seen from the right (y right, z up; the laser on
    the far, left side is drawn over the rest), from above (y right, x up, the left side up), from the muzzle (x
    right, z up), and the laser's neighbourhood from the left (y left, z up, as the left side is seen), FRAME grey,
    LASER red, SUPPRESSOR orange, HOLO blue, the carrier of a non-FRAME handguard light blue; the lens face's centre
    a magenta cross, the bore a dashed line."""
    spec, lens = cfg["laser"], info["laser"]["lens"]
    colour = {"FRAME_LOD0": "#999", "LASER_LOD0": "#e11", "SUPPRESSOR_LOD0": "#e93", "HOLO_LOD0": "#27c"}
    if spec["carrier"] != "FRAME":
        colour[spec["carrier"] + "_LOD0"] = "#7bd"
    bore = sm.muzzle(info["original"])[0]
    rear = lens[1] - ls.LENGTH if "top" not in spec else lens[1] - spec["length"]
    around = (rear - 0.05, lens[1] + 0.08)

    def fore_of(high):
        return rear - 0.17, high[1] + 0.02

    def views(low, high):
        # (x axis, y axis, title, x limits, y limits, y slab for the triangles, flip the x axis)
        return [(1, 2, "right side", fore_of(high), (low[2] - 0.02, high[2] + 0.02), None, False),
                (1, 0, "top", fore_of(high), (low[0] - 0.02, high[0] + 0.02), None, False),
                (0, 2, "front, from the muzzle", (low[0] - 0.02, high[0] + 0.02), (low[2] - 0.02, high[2] + 0.02),
                 (rear - 0.17, high[1] + 1), False),
                (1, 2, "left side, up close", around, (lens[2] - 0.07, lens[2] + 0.07), None, True)]

    def draw(ax, view, mesh, parts, low, high):
        ix, iy, title, xl, yl, slab, flip = view
        fore = fore_of(high)
        for part in sorted(parts, key=lambda n: (n in colour and n != "FRAME_LOD0") + (n == "LASER_LOD0")):
            for _, tris in sm.model_points(mesh, part):
                shade(ax, tris, ix, iy, colour.get(part, "#ddd"), 0.7 if part in colour else 0.45,
                      slab and (1, *slab))
        ax.plot(lens[ix], lens[iy], "m+", ms=14, mew=2, label="lens face centre")
        if ix == 1 and iy == 2:
            ax.plot(fore, [bore[2]] * 2, "k--", lw=0.8, label="bore")
        if ix == 1 and iy == 0:
            ax.plot(fore, [bore[0]] * 2, "k--", lw=0.8, label="bore")
        if ix == 0:
            ax.plot(bore[0], bore[2], "kx", ms=8, label="bore")
        ax.set_xlim(*(xl[::-1] if flip else xl))
        ax.set_ylim(*yl)
        ax.legend(loc="upper right", fontsize=8)
        ax.set_title("%s LOD0 %s: FRAME grey, LASER red, SUPPRESSOR orange, HOLO blue" % (name, title))

    hidden = ("SCOPE_HI_LOD0", "STOCK_FOLDED_LOD0", "SCOPE_AR16_LOD0", "SCOPE_PSO_LOD0", "SCOPE_BODY_LOD0")
    return render(name, "_laser", info["built"], hidden, views, draw)


def scope_sheet(name, mesh, data):
    """Side, scope-end side, top and front views: FRAME grey, SCOPE_BODY blue, SCOPE_HI green, the iron line red
    from the eyepiece plane to the front post, the scope axis magenta, the bore dashed black."""
    colour = {"FRAME_LOD0": "#999", SCOPE + "_LOD0": "#38c", "SCOPE_HI_LOD0": "#3b4"}
    eye, objective, bore = data["eye"], data["objective"], data["bore"]
    near = (eye[1] - 0.05, objective[1] + 0.05)

    def views(low, high):
        return [(1, 2, "side", None, (low[1] - 0.02, high[1] + 0.02)), (1, 2, "side, scope end", None, near),
                (1, 0, "top, scope end", None, near), (0, 2, "front, from the muzzle", near, None)]

    def draw(ax, view, mesh, parts, low, high):
        ix, iy, title, slab, window = view
        for part in sorted(parts, key=lambda n: n in colour):
            for _, tris in sm.model_points(mesh, part):
                shade(ax, tris, ix, iy, colour.get(part, "#ccc"), 0.55, slab and (1, *slab))
        ends = [(eye, objective, "m", "scope axis")]
        if data["irons"]:
            ends.append((data["irons"][0], data["irons"][1], "r", "iron line"))
        for a, b, line, label in ends:
            reach = [a + (b - a) * k for k in (0, 1)]
            if line == "r":
                reach[0] = a + (b - a) * ((eye[1] - a[1]) / (b[1] - a[1]))
            ax.plot([reach[0][ix], reach[1][ix]], [reach[0][iy], reach[1][iy]], line + "-", lw=1.2, label=label)
            ax.plot([a[ix], b[ix]], [a[iy], b[iy]], line + "o", ms=5)
        if ix == 1 and iy == 2:
            ax.plot([low[1], high[1]], [bore[2]] * 2, "k--", lw=0.8, label="bore")
        ax.set_xlim(*(window if window else (low[ix] - 0.02, high[ix] + 0.02)))
        ax.set_ylim(low[iy] - 0.02, high[iy] + 0.02)
        if title == "side, scope end":
            ax.set_ylim(bore[2] - 0.03, eye[2] + 0.05)
        elif title == "top, scope end":
            ax.set_ylim(-0.05, 0.05)
        elif title.startswith("front"):
            ax.set_xlim(-0.06, 0.06)
            ax.set_ylim(bore[2] - 0.03, eye[2] + 0.05)
        ax.legend(loc="upper right", fontsize=8)
        ax.set_title("%s LOD0 %s: FRAME grey, SCOPE_BODY blue, SCOPE_HI green" % (name, title))

    return render(name, "_scope", mesh, ("LASER_LOD0",), views, draw)


# The iron line's rays stop this far short of the front post's top, so the post itself does not count as a block.
POST_CLEAR = 0.012
NOT_SEEN = ("SCOPE_HI_LOD0", "SCOPE_BODY_LOD0", "HOLO_LOD0", "SCOPE_AR16_LOD0", "SCOPE_PSO_LOD0",
            "STOCK_FOLDED_LOD0", "LASER_LOD0")


def sight_report(name, cfg, info, irons_up):
    """The iron line through the rebuilt gun's other parts (the sights off), the holo's window and the scope's axis,
    and the data keys they make, given the irons' rise (scope_data's IronsUp, 0 without irons); returns the report
    lines and fills info["data"]."""
    sight = info["sight"]
    irons = (cfg["sights"] if "sights" in cfg else cfg["scope"])["irons"]
    rear, front = np.array(irons["rear"], float), np.array(irons["front"], float)
    after = info["after"]
    triangles = np.concatenate([t for p in after["parts"] if p["name"].endswith("_LOD0") and p["name"] not in NOT_SEEN
                                for _, t in sm.model_points(after, p["name"])])
    d = (front - rear) / np.linalg.norm(front - rear)
    blocked, lines = 0, []
    for dx, dz in ((0, 0), (0.001, 0), (-0.001, 0), (0, 0.001), (0, -0.001)):
        hits = hits_on_ray(triangles, rear + [dx, 0, dz], d, 0, np.linalg.norm(front - rear) - POST_CLEAR)
        blocked += bool(len(hits))
        if (dx, dz) == (0, 0):
            lines += ["    centre ray meets a triangle at y %.4f z %.4f" % tuple(triangles[i].mean(0)[[1, 2]])
                      for i in hits[:4]]
    lines.insert(0, "  iron line rear (%.4f, %.4f, %.4f) -> front (%.4f, %.4f, %.4f): %d of 5 rays blocked"
                 % (*rear, *front, blocked))
    data = info.setdefault("data", {})
    if sight:
        win, half_w, half_h = sight["window"]
        # The eye rises by IronsUp down the irons, so the holo adds the rest of the way to the window's centre.
        holo_up = float(win[2]) - cfg["sights"]["axis_z"] - irons_up
        data.update({DATA + "HoloUp": round(holo_up, 4),
                     DATA + "HoloWindow.X": round(float(win[0]), 4), DATA + "HoloWindow.Y": round(float(win[1]), 4),
                     DATA + "HoloWindow.Z": round(float(win[2]), 4),
                     DATA + "HoloWindow.HalfWidth": round(float(half_w), 4),
                     DATA + "HoloWindow.HalfHeight": round(float(half_h), 4)})
        lines.append("  holo window centre (%.4f, %.4f, %.4f), half %.4f x %.4f, HoloUp %.4f; %.3f m "
                     "ahead of the eye" % (*win, half_w, half_h, data[DATA + "HoloUp"], win[1]))
        if win[1] < WINDOW_MIN:
            raise ValueError("%s: the holo window is %.3f m from the eye, under %.2f" % (name, win[1], WINDOW_MIN))
        if "ocular" in sight:
            x, y, z = (round(float(v), 4) for v in sight["ocular"])
            data.update({DATA + "ScopeOcularX": x, DATA + "ScopeOcularY": y, DATA + "ScopeOcularZ": z,
                         DATA + "ScopeOcularRadius": sight["ocular_radius"]})
            lines.append("  %s ocular (%.4f, %.4f, %.4f), radius %.4f"
                         % (sight["scope_part"], x, y, z, sight["ocular_radius"]))
    return lines


def sight_sheet(name, cfg, info):
    """work\\sheets\\<gun>_sights.png: the side, the side up close, the top and the front through the rail, LOD0 with
    FRAME grey, HOLO orange, SCOPE_AR16 blue, SCOPE_BODY green; the iron line red, the holo window's centre magenta
    with its opening, the scope axis cyan, the bore dashed."""
    colour = {"FRAME_LOD0": "#999", "HOLO_LOD0": "#e72", "SCOPE_AR16_LOD0": "#36c", "SCOPE_PSO_LOD0": "#36c",
              "SCOPE_BODY_LOD0": "#2a4", "REAR_SIGHT_LOD0": "#c4c"}
    sight = info["sight"]
    s = cfg["sights"] if "sights" in cfg else None
    irons = (s or cfg["scope"])["irons"]
    rear, front = np.array(irons["rear"], float), np.array(irons["front"], float)
    bore = sm.muzzle(info["original"])[0]
    y0 = s["y0"] if s else rear[1]
    scopes = ("SCOPE_AR16_LOD0", "SCOPE_PSO_LOD0")
    near_rail = (y0 - 0.06, y0 + 0.16)
    top = max(rear[2], front[2], sight["window"][0][2] + 0.03 if sight else 0)
    zlim = (rear[2] - 0.075, top + 0.045)
    # The PSO-1 is a long scope: its rows look at the whole receiver, up to the scope's height.
    zlim_long = (zlim[0], max(top, sight["ocular"][2] + 0.03 if "ocular" in sight else 0) + 0.045)
    near_long = (-0.11, 0.30)
    # The x limits take in the bore and a sight standing off it.
    mid, span = (bore[0] + sight["window"][0][0]) / 2, 0.05 + abs(bore[0] - sight["window"][0][0]) / 2
    # One row per sight: the other sight (and the gun's own scope) is left out of its row.
    rows = [p + "_LOD0" for p in sight["parts"] if p in (sg.HOLO, sg.SCOPE_AR16, sg.SCOPE_PSO)]

    def window_of(row):
        return (near_long, zlim_long) if row == "SCOPE_PSO_LOD0" else (near_rail, zlim)

    def views(low, high):
        out = []
        for r in rows:
            near, z = window_of(r)
            out += [((1, 2, "side", (low[1] - 0.02, high[1] + 0.02), (low[2] - 0.02, high[2] + 0.02), None), r),
                    ((1, 2, "side, at the rail", near, z, None), r),
                    ((1, 0, "top, at the rail", near, (mid - span, mid + span), None), r),
                    ((0, 2, "front, through the rail", (mid - span, mid + span), z, (1, *near)), r),
                    ((0, 2, "rear, from the shooter", (mid + span, mid - span), z, (1, *near)), r)]
        return out

    def draw(ax, view, mesh, parts, low, high):
        (ix, iy, title, xl, yl, slab), row = view
        near = window_of(row)[0]
        for part in sorted(parts, key=lambda n: n in colour and n != "FRAME_LOD0"):
            if part in ("HOLO_LOD0", "SCOPE_BODY_LOD0") + scopes and part != row:
                continue
            for _, tris in sm.model_points(mesh, part):
                shade(ax, tris, ix, iy, colour.get(part, "#ccc"), 0.55 if part in colour else 0.35, slab)
        start = rear + (front - rear) * ((near[0] - 0.05 - rear[1]) / (front[1] - rear[1]))
        ax.plot([start[ix], front[ix]], [start[iy], front[iy]], "r-", lw=1.2, label="iron line")
        ax.plot([rear[ix], front[ix]], [rear[iy], front[iy]], "ro", ms=4)
        if sight and row == "HOLO_LOD0":
            win, half_w, half_h = sight["window"]
            if ix == 0:
                ax.add_patch(Rectangle((win[0] - half_w, win[2] - half_h), 2 * half_w, 2 * half_h, fill=False,
                                       ec="m", lw=1.2))
            else:
                ax.plot([win[ix]] * 2, [win[iy] - half_h, win[iy] + half_h] if iy == 2 else
                        [win[iy] - half_w, win[iy] + half_w], "m-", lw=2)
            ax.plot(win[ix], win[iy], "m+", ms=12, label="holo window centre")
        if sight and row in scopes:
            if "ocular" in sight:
                ax_x, ax_y, ax_z = sight["ocular"]
                # The axis from the ocular on, as far as the PSO-1 reaches; the AR-16's from the rail.
                reach = (ax_y, ax_y + 0.33) if row == "SCOPE_PSO_LOD0" else (y0 - 0.02, y0 + 0.12)
                if ix == 0:
                    ax.plot(ax_x, ax_z, "c+", ms=12, label="scope axis")
                elif iy == 2:
                    ax.plot(reach, [ax_z] * 2, "c-", lw=1.2, label="scope axis")
                else:
                    ax.plot(reach, [ax_x] * 2, "c-", lw=1.2, label="scope axis")
        if ix == 1 and iy == 2:
            ax.plot([low[1], high[1]], [bore[2]] * 2, "k--", lw=0.8, label="bore")
        ax.set_xlim(*xl)
        ax.set_ylim(*yl)
        ax.legend(loc="upper right", fontsize=8)
        ax.set_title("%s %s, %s: FRAME grey, HOLO orange, scope blue" % (name, title, row[:-5]))

    skip = ("SCOPE_HI_LOD0", "STOCK_FOLDED_LOD0", "LASER_LOD0")
    return render(name, "_sights", info["built"], skip, views, draw, (len(rows), 5), (42, 8.5 * len(rows)))


def seen_from(eye, target, tris, mine):
    """The (T,3,3) triangles as a pinhole camera at `eye` looking at `target` sees them (x right, z up, the image plane
    at distance 1): polygons far to near, and a colour each, grey by how squarely it faces the camera, magenta for the
    triangles flagged in `mine`."""
    forward = (target - eye) / np.linalg.norm(target - eye)
    right = np.cross(forward, [0, 0, 1.0])
    right /= np.linalg.norm(right)
    up = np.cross(right, forward)
    rel = tris - eye
    depth = rel @ forward
    keep = (depth > 0.01).all(1)
    rel, depth, tris, mine = rel[keep], depth[keep], tris[keep], mine[keep]
    flat = np.stack([(rel @ right) / depth, (rel @ up) / depth], -1)
    normal = np.cross(tris[:, 1] - tris[:, 0], tris[:, 2] - tris[:, 0])
    grey = 0.35 + 0.55 * np.abs(normal @ forward) / np.maximum(np.linalg.norm(normal, axis=1), 1e-12)
    order = np.argsort(-depth.mean(1))
    tint = np.where(mine[:, None], [0.8, 0.2, 0.8], [1.0, 1.0, 1.0])
    return flat[order], (grey[:, None] * tint)[order]


def sight_parts_sheet(name, suffix, mesh, hidden, colours, views, caption, mark, reach, shape, figsize):
    """work\\sheets\\<name><suffix>.png: the sight parts up close. `colours` maps the parts drawn in a colour of their
    own (those in magenta also in the views from the eye), the rest grey. A view is (title, look, left out): look is
    (x axis, y axis, x limits, y limits) for a drawing, `mark(ax, ix, iy)` adds the iron line, or (eye, target) for the
    view a camera there sees, polygons within +-`reach` of the middle, with the parts in `left out` omitted."""
    def draw(ax, view, mesh, parts, low, high):
        title, look, left_out = view
        if len(look) == 4:
            ix, iy, xl, yl = look
            for part in sorted(parts, key=lambda n: n in colours):
                if part not in left_out:
                    for _, tris in sm.model_points(mesh, part):
                        shade(ax, tris, ix, iy, colours.get(part, "#999"), 0.6)
            mark(ax, ix, iy)
            ax.set_xlim(*xl)
            ax.set_ylim(*yl)
        else:
            tris, mine = [], []
            for part in parts:
                if part not in left_out:
                    for _, t in sm.model_points(mesh, part):
                        tris.append(t)
                        mine += [colours.get(part) == "#c4c"] * len(t)
            polygons, tints = seen_from(*look, np.concatenate(tris), np.array(mine))
            ax.add_collection(PolyCollection(polygons, facecolors=tints, edgecolors=(0, 0, 0, 0.2), linewidths=0.2))
            ax.set_xlim(-reach, reach)
            ax.set_ylim(-reach, reach)
            ax.plot(0, 0, "r+", ms=12)
        ax.set_title("%s %s: %s" % (name, title, caption))

    return render(name, suffix, mesh, hidden, lambda low, high: views, draw, shape, figsize)


def rear_sight_sheet(name, cfg, info):
    """work\\sheets\\<gun>_rear_sight.png: the rear sight's side and top up close (FRAME grey, REAR_SIGHT magenta, the
    iron line red, the aperture's centre a cross), the view down the iron line from 7 cm behind the aperture, and the
    view from there through the holo's window with REAR_SIGHT shown."""
    rear = np.array(cfg["sights"]["irons"]["rear"], float)
    front = np.array(cfg["sights"]["irons"]["front"], float)
    window = info["sight"]["window"][0]
    eye = rear - (front - rear) / np.linalg.norm(front - rear) * 0.07
    hidden = ("SCOPE_HI_LOD0", "SCOPE_BODY_LOD0", "SCOPE_AR16_LOD0", "SCOPE_PSO_LOD0", "LASER_LOD0", CAN + "_LOD0")
    views = [("side", (1, 2, (-0.03, 0.07), (0.12, 0.17)), ("HOLO_LOD0",)),
             ("top", (1, 0, (-0.03, 0.07), (-0.03, 0.04)), ("HOLO_LOD0",)),
             ("down the irons", (eye, front), ("HOLO_LOD0",)),
             ("down the holo", (np.array([window[0], eye[1], window[2]]), window), ())]
    return sight_parts_sheet(name, "_rear_sight", info["built"], hidden, {"REAR_SIGHT_LOD0": "#c4c"}, views,
                             "FRAME grey, REAR_SIGHT magenta",
                             lambda ax, ix, iy: ax.plot(rear[ix], rear[iy], "r+", ms=14, mew=2), 0.3, (2, 2), (20, 12))


def iron_sights_sheet(name, cfg, info):
    """work\\sheets\\<gun>_irons.png: the rear sight from the side and from above, the muzzle end from the side with
    the can on, and the view down the iron line from where the eye sits (y 0) with the can off and on. The gun grey,
    the sight parts magenta, the can orange, the iron line red."""
    rear = np.array(cfg["scope"]["irons"]["rear"], float)
    front = np.array(cfg["scope"]["irons"]["front"], float)
    eye = rear - (front - rear) / (front - rear)[1] * rear[1]
    hidden = ("SCOPE_HI_LOD0", "SCOPE_BODY_LOD0")
    colours = {sg.REAR_SIGHT + "_LOD0": "#c4c", sg.FRONT_SIGHT + "_LOD0": "#c4c", CAN + "_LOD0": "#e83"}
    views = [("side at the rear sight", (1, 2, (rear[1] - 0.04, rear[1] + 0.06), (rear[2] - 0.04, rear[2] + 0.015)), ()),
             ("top at the rear sight", (1, 0, (rear[1] - 0.04, rear[1] + 0.06), (rear[0] - 0.03, rear[0] + 0.03)), ()),
             ("side at the muzzle, can on", (1, 2, (0.75, 1.15), (0.04, 0.13)), ()),
             ("down the irons, can off", (eye, front), (CAN + "_LOD0",)),
             ("down the irons, can on", (eye, front), ())]

    def mark(ax, ix, iy):
        ax.plot([rear[ix], front[ix] + (front - rear)[ix] * 0.6], [rear[iy], front[iy] + (front - rear)[iy] * 0.6],
                "r-", lw=1)

    return sight_parts_sheet(name, "_irons", info["built"], hidden, colours, views,
                             "gun grey, sights magenta, can orange", mark, 0.08, (2, 3), (24, 14))


def fmt(values):
    return ",".join("%g" % v for v in values)


def skeleton_names(block, cfg):
    """The bone names of the gun's own skeleton, found beside its .xbg, or None when the archetype loads another
    one (a prop) or the file is not in tmp; the skeleton stores them as plain text."""
    text = next((re.search(r">([^<]*)<", l).group(1) for l in block if '"text_fileSkeleton"' in l), None)
    path = os.path.join(TMP, "gamefiles", "worlds", "worlds", *text.split("\\")) if text else ""
    if not os.path.exists(path) or key(os.path.dirname(text)) != key(os.path.dirname(cfg["xbg"])):
        return None
    with open(path, "rb") as handle:
        return {n.lower() for n in re.findall(rb"[A-Za-z][A-Za-z_0-9]{2,}", handle.read())}


def prove_entries(block, cfg, info):
    """Checks the patched archetype's graphic entries against the model that holds the parts, the rebuilt model or
    the parts file; returns the problems found. Every entry that draws it names the part it draws (none draws the
    whole model), each LOD0 name is a part of the .xbg that exactly one entry draws, and each node name is a bone
    of the skeleton, so the part binds."""
    first, last, _ = object_lines(block, "CGraphicComponent")
    xbg = key(info["file"])
    parts = {p["name"] for p in info["after"]["parts"]}
    bones = skeleton_names(block, cfg)
    problems, drawn, frame_node = [], {}, None
    entry = None
    for i in range(first, last):
        line = block[i]
        if line.strip() == '<object type="object">':
            entry = {}
        elif entry is not None and (m := re.search(r'name="(text_\w+)" type="String">([^<]*)<', line)):
            entry[m.group(1)] = m.group(2)
            if m.group(1) == "text_hidNodeNameLOD0":
                if key(entry["text_objModel"]) in (key(cfg["xbg"]), xbg) and entry["text_hidNodeNameLOD0"] == "FRAME_LOD0":
                    frame_node = entry["text_hidNodeName"]
                if key(entry["text_objModel"]) == xbg:
                    lod = entry["text_hidNodeNameLOD0"]
                    node = entry["text_hidNodeName"]
                    if not lod:
                        problems.append("an entry with no LOD0 name draws the whole model")
                    elif lod not in parts:
                        problems.append("%s is not a part of the .xbg" % lod)
                    elif lod in drawn:
                        problems.append("%s is drawn by two entries" % lod)
                    drawn[lod] = node
    for part, spec in info["parts"].items():
        node = spec["bone"]
        if drawn.get(part + "_LOD0") != node:
            problems.append("%s has no entry riding %s" % (part, node))
        # A part binds to a bone of the skeleton, or stays unbound as the gun's own FRAME part does.
        if bones is not None and node.lower().encode() not in bones and node != frame_node:
            problems.append("%s rides %s, which is no bone of the skeleton and not where FRAME is drawn" % (part, node))
    # The baked descriptor describes the model the entries draw: a rebuilt model's own path, else the stock gun's.
    described = [key(m.group(1)) for line in block if (m := re.search(r'<resource fileName="([^"]*\.xbg)"', line))]
    if described and described != [key(info["file"] if info["rebuilt"] else cfg["xbg"])]:
        problems.append("the descriptor's model resources are %s" % described)
    text = "\n".join(block)
    # The M249's descriptor names no part, so there is no object to look for.
    if "<object index=" in text and any(not re.search(r'meshName="%s" boneName="%s"' % (part, spec["bone"]), text)
                                         for part, spec in info["parts"].items()):
        problems.append("the descriptor lacks an object for a part")
    return problems


def patch_archetype(block, cfg, info):
    """Adds the new parts to the archetype's graphic component and baked descriptor, in place.

    A part's descriptor object names the bone that carries it (boneName), so it follows that bone's clips; the
    static bone entry named after the part is kept for a lookup by the part's own name.
    """
    xbg = key(cfg["xbg"])
    first, last, indent = object_lines(block, "CGraphicComponent")
    entries = [i for i in range(first, last) if block[i].strip() == '<object type="object">']
    entry_indent = block[entries[0]][:len(block[entries[0]]) - len(block[entries[0]].lstrip())]
    count = len(entries)
    drawn_from = info["file"]
    # A rebuilt model's own path replaces the stock one in every entry that draws it, the stock parts' too.
    if info["rebuilt"]:
        for i in range(first, last):
            if '"text_objModel"' in block[i] and key(block[i]).find(xbg) >= 0:
                block[i] = re.sub(r">[^<]*<", lambda _: ">%s<" % drawn_from, block[i])
                block[i + 1] = re.sub(r">[^<]*<", lambda _: ">%s<" % crc(drawn_from), block[i + 1])
    # A part rides the skeleton node its entry's node name finds, the carrier's; the mesh draws it by its
    # _LOD0 name, and the plugin knows it by that name too.
    added = []
    for slot, part in enumerate(info["parts"]):
        pad = entry_indent
        added += [pad + '<object type="object">',
                  pad + '  <value name="hidIndex" type="UInt32">%d</value>' % (count + slot),
                  pad + '  <value name="text_objModel" type="String">%s</value>' % drawn_from,
                  pad + '  <value name="objModel" type="Hash">%s</value>' % crc(drawn_from),
                  pad + '  <value name="hidMeshName" type="String">%s</value>' % part,
                  pad + '  <value name="text_hidNodeName" type="String">%s</value>' % info["parts"][part]["bone"],
                  pad + '  <value name="hidNodeName" type="Hash">%s</value>' % crc(info["parts"][part]["bone"]),
                  pad + '  <value name="text_hidNodeNameLOD0" type="String">%s_LOD0</value>' % part,
                  pad + '  <value name="hidNodeNameLOD0" type="Hash">%s</value>' % crc(part + "_LOD0"),
                  pad + '  <value name="hidDetailObject" type="Bool">False</value>',
                  pad + "</object>"]
    block[last:last] = added

    text = "\n".join(block)
    descriptor_objects = [i for i, l in enumerate(block) if l.strip().startswith("<object index=")]
    # The M249's descriptor names no part (its one graphic entry draws the whole model), so there is none to extend.
    if "<hidDescriptor>" in text and descriptor_objects:
        object_indent = block[descriptor_objects[0]][:len(block[descriptor_objects[0]]) -
                                                     len(block[descriptor_objects[0]].lstrip())]
        block[descriptor_objects[-1] + 1:descriptor_objects[-1] + 1] = [
            '%s<object index="%d" meshName="%s" boneName="%s" bboxMin="%s" bboxMax="%s" />' % (
                object_indent, len(descriptor_objects) + slot, part, info["parts"][part]["bone"],
                fmt(info["parts"][part]["bounds"][4:7]), fmt(info["parts"][part]["bounds"][7:10]))
            for slot, part in enumerate(info["parts"])]
        for i, line in enumerate(block):
            if "<resource " in line and xbg in key(line):
                block[i] = re.sub(r'bboxMin="[^"]*" bboxMax="[^"]*"',
                                  'bboxMin="%s" bboxMax="%s"' % (fmt(info["box"][:3]), fmt(info["box"][3:])),
                                  line)
                if info["rebuilt"]:
                    block[i] = re.sub(r'fileName="[^"]*"', lambda _: 'fileName="%s"' % drawn_from, block[i])


def held(name):
    """Whether the archetype is a gun in the player's hand: a weapons.* entity, not a mercenary's or an AI's own."""
    return name.startswith(("weapons.", "DLC1Weapons.")) and not name.endswith(("_Merc", ".AI"))


XBG_PATH = re.compile(r'>([^<]*\.xbg)<|fileName="([^"]*\.xbg)"')


def library_index():
    """Each entity library found in tmp, once: (library, its layer folder, its lines, {.xbg path -> [(name, start, end)] of the
    archetypes that name it}), the Multi variants left out."""
    libraries = []
    for lib, layer_library in LIBRARIES:
        path = os.path.join(TMP, "derived", lib + "-entitylibrary", "entitylibrary.xml")
        if not os.path.exists(path):
            continue
        with open(path, encoding="utf-8") as handle:
            lines = handle.read().splitlines()
        by_xbg = {}
        for name, start, end in prototypes(lines):
            if name.endswith(".Multi") or ".Multi." in name:
                continue
            for model in {key(m[0] or m[1]) for m in XBG_PATH.findall("\n".join(lines[start:end]))}:
                by_xbg.setdefault(model, []).append((name, start, end))
        libraries.append((lib, layer_library, lines, by_xbg))
    return libraries


def fragments(cfg, info, libraries):
    """One fragment per single-player archetype, in any library, that draws the gun's .xbg and is held by the player:
    it takes the parts and, for a rebuilt model, draws that model in place of the stock one. The others (pickups,
    dropped and storage guns, soldiers' own) lose the fragment an earlier build wrote and draw the stock model.
    Returns the archetypes written and the problems found."""
    written, problems = [], []
    for lib, layer_library, lines, by_xbg in libraries:
        for name, start, end in by_xbg.get(key(cfg["xbg"]), ()):
            out = fragment_path(LAYER, layer_library, name)
            if not held(name):
                if os.path.exists(out):
                    os.remove(out)
                continue
            block = lines[start:end]
            patch_archetype(block, cfg, info)
            problems += ["%s: %s: %s" % (lib, name, p) for p in prove_entries(block, cfg, info)]
            if info.get("data"):
                add_entity_data(block, info["data"])
            write(out, block)
            written.append("%s: %s" % (lib, name))
    return written, problems


def scope_data(name, cfg, info):
    """The scope's measurements and sheet, and the iron line's data keys (IronsUp, IronsPitch) set on info; returns
    the report lines."""
    lines, data = sights(cfg, info)
    lines.append("  scope sheet: " + scope_sheet(name, info["built"], data))
    if data["irons"]:
        rear, front = data["irons"]
        eye, objective = data["eye"], data["objective"]
        # The eye sits EYE_BEHIND_REAR behind the rear sight (at the scope's "eye_y" where measured), on the iron line
        # extended back.
        slope = (front[2] - rear[2]) / (front[1] - rear[1])
        eye_y = cfg["scope"].get("eye_y")
        eye_behind = EYE_BEHIND_REAR if eye_y is None else rear[1] - eye_y
        eye_y = rear[1] - eye_behind
        iron_z = rear[2] - slope * eye_behind
        axis_z = eye[2] + (objective[2] - eye[2]) * (eye_y - eye[1]) / (objective[1] - eye[1])
        pitch = float(np.degrees(np.arctan(slope)))
        # "irons_axis", where measured in game with no eye offset and no pitch, is the stock view axis in model space
        # (x, z of its crossing at the sights' depth; "up", degrees it points above the bore); it replaces the scope's.
        measured = cfg["scope"].get("irons_axis")
        if measured:
            axis_z = measured["z"]
            pitch -= measured["up"]
        up = float(iron_z - axis_z)
        irons_data = {DATA + "IronsUp": round(up, 4), DATA + "IronsPitch": round(pitch, 3)}
        if measured:
            irons_data[DATA + "IronsRight"] = round(float(rear[0] - measured["x"]), 4)
        info.setdefault("data", {}).update(irons_data)
        lines.append("  IronsUp (iron line below the scope axis at the eye, %.2f m behind the rear sight) %.4f, "
                     "IronsPitch %.3f deg" % (eye_behind, up, pitch))
    return lines


def report_gun(name, cfg, info):
    """Renders the gun's sheets, sets the data keys its archetypes take on info, and returns the lines to print."""
    lines = []
    if "variants" in cfg or "tip" in info:
        lines.append("  sheet: " + sheet(name, cfg, info))
    if "scope" in cfg:
        lines += scope_data(name, cfg, info)
    if "sights" in cfg:
        lines += sight_report(name, cfg, info, info.get("data", {}).get(DATA + "IronsUp", 0.0))
        lines.append("  sights sheet: " + sight_sheet(name, cfg, info))
        if "rear_sight" in cfg["sights"]:
            points = np.concatenate([t.reshape(-1, 3) for _, t in sm.model_points(info["after"], sg.REAR_SIGHT + "_LOD0")])
            lines.append("  %s box (%.4f, %.4f, %.4f) .. (%.4f, %.4f, %.4f), aperture centre (%.4f, %.4f, %.4f); sheet: %s"
                         % (sg.REAR_SIGHT, *points.min(0), *points.max(0), *cfg["sights"]["irons"]["rear"],
                            rear_sight_sheet(name, cfg, info)))
        if "shift" in info["sight"]:
            lines.append("  %s moved by (%.4f, %.4f, %.4f)" % (info["sight"]["scope_part"],
                                                               *info["sight"]["shift"]))
        lines.append("  sight parts: " + ", ".join("%s %d tris" % (p, tri_table(info["after"]).get(p + "_LOD0", 0))
                                                  for p in info["sight"]["parts"]))
    if "edited" in info:
        lines.append("  the user's ACCESSORY02 edit: %d vertices moved" % info["edited"])
    if "iron_sights" in cfg:
        table = tri_table(info["after"])
        for part in (sg.REAR_SIGHT, sg.FRONT_SIGHT):
            points = np.concatenate([t.reshape(-1, 3) for _, t in sm.model_points(info["after"], part + "_LOD0")])
            lines.append("  %s %d tris, %.1f x %.1f x %.1f mm (x, y, z), box (%.4f, %.4f, %.4f) .. (%.4f, %.4f, %.4f)"
                         % (part, table[part + "_LOD0"], *np.ptp(points, axis=0) * 1000, *points.min(0),
                            *points.max(0)))
        lines.append("  irons sheet: " + iron_sights_sheet(name, cfg, info))
    if info["laser"]:
        lens = info["laser"]["lens"]
        info.setdefault("data", {}).update({DATA + "LaserX": round(float(lens[0]), 4),
                                            DATA + "LaserY": round(float(lens[1]), 4),
                                            DATA + "LaserZ": round(float(lens[2]), 4)})
        lines.append("  laser emitter (%.4f, %.4f, %.4f) on %s; laser sheet: %s"
                     % (*lens, cfg["laser"]["carrier"], laser_sheet(name, cfg, info)))
    if "tip" in info:
        lines.append("  muzzle tip %s, FX_FIRE offset %s, can rear %s on %s"
                     % (info["tip"].round(4), info["fire_offset"].round(4), info["rear"].round(4), cfg["carrier"]))
    if "variants" in cfg:
        lines.append("  lifted %d of FRAME's %d tris in %d pieces turned %s degrees"
                     % (info["lifted_tris"], info["frame_tris_before"], len(cfg["pieces"]),
                        [p["turn"][2] for p in cfg["pieces"]]))
    elif "scope" in cfg:
        lines.append("  %s: cut %d of FRAME's %d tris" % (SCOPE, info["lifted_tris"], info["frame_tris_before"]))
    return lines


def main(names):
    # The HUD's icons come with a whole build, not with one gun's.
    if not names:
        variants = hud_layer.build(CLI, os.path.join(TMP, "gamefiles", "common", "ui", "localized"),
                                   os.path.join(LAYER, "ui", "localized"), WORK)
        print("hud icons: %d hud.mgb fragment folders" % len(variants))
    names = names or list(GUNS)
    if any(GUNS[n].get("rifle_can") is False or "laser" in GUNS[n] for n in names):
        level = fc3_material.build(CLI, TEXCONV, os.path.join(FC3, "png", "textures"), GAME, MATERIAL_TEMPLATE, LAYER)
        print("suppressor material %s: effective albedo %.3f" % (fc3_material.MATERIAL, level))
    if any(GUNS[n].get("rifle_can") for n in names):
        level = fc3_material.build(CLI, TEXCONV, None, GAME, None, LAYER, fc3_material.RIFLE_SUPPRESSOR, TMP)
        print("rifle suppressor material %s: effective albedo %.3f" % (fc3_material.RIFLE_MATERIAL, level))
    if any("sights" in GUNS[n] for n in names):
        level = fc3_material.build(CLI, TEXCONV, os.path.join(FC3, "png", "textures"), GAME, MATERIAL_TEMPLATE, LAYER,
                                   fc3_material.REFLEX)
        print("reflex material %s: effective albedo %.3f" % (fc3_material.REFLEX.material, level))
    libraries = library_index()
    for name in names:
        cfg = GUNS[name]
        info = build_model(name, cfg)
        report, ok = (validate if name in REBUILT else validate_parts)(name, info)
        print("\n".join(report), "OK" if ok else "MISMATCH")
        print("\n".join(report_gun(name, cfg, info)))
        written, problems = fragments(cfg, info, libraries)
        print("  %d fragments, entries %s" % (len(written), "MISMATCH" if problems else "OK"))
        for problem in problems:
            print("    " + problem)
        for line in written:
            print("    " + line)


if __name__ == "__main__":
    main(sys.argv[1:])
