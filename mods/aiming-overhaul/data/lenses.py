"""Write the layer's opaque scope glass: the five materials every scope's front and rear lens disc
draws with, copied from the game's own and made dark coated glass instead of see-through glass.

    python data\\lenses.py <the game folder> <the worlds archive's graphics\\_materials folder> <the dlc1 entitylibrary's graphics\\_materials folder>

Each copy keeps its file name and the material's own name, so every model that draws it changes. The
alpha blend is off, the diffuse colours are near black with the original hue as a faint tint, and the
reflection is faint, as a coated lens's is; the textures and the specular are the game's. The copies are written to
layer\\mods\\graphics\\_materials\\.
"""
import os
import sys

from breath import HERE, run

LAYER = os.path.join(HERE, "..", "layer", "mods", "graphics", "_materials")

# Where the tint peaks, and the base colour, in the diffuse's 0..1 range.
TINT = 0.05
BASE = 0.02

# File, source folder (0 worlds, 1 dlc1), the material's DiffuseColor1, and the reflection power.
LENSES = (
    ("sdore2-m-2008031144053153.xbm", 0, (0.51, 0.84, 0.99), 0.3),   # DART_RIFLE_EXT_LENS
    ("jlesage-m-2007072651111617.xbm", 0, (0.0, 1.07, 0.25), 0.35),  # DRAGUNOV_LENS_REFLECTIVE
    ("sdore2-m-2008040342572454.xbm", 0, (0.64, 1.44, 0.15), 0.3),   # M16_LENS_EXT
    ("sdore2-m-2008022858577422.xbm", 0, (2.0, 0.94, 0.0), 0.3),     # MGL140_LENS_EXT
    ("sdore2-m-2008091060593594.xbm", 1, (0.61, 1.0, 1.18), 0.3),    # CROSSBOW_EXT_LENS
)


def floats(values):
    return ",".join("%.4f" % value for value in values)


def main(game, *folders):
    os.makedirs(LAYER, exist_ok=True)
    for name, source, hue, reflection in LENSES:
        peak = max(hue)
        tint = [TINT * channel / peak for channel in hue]
        run("xbm", "set", os.path.join(folders[source], name), "-g", game,
            "-o", os.path.join(LAYER, name),
            "AlphaBlendEnabled=0",
            "DiffuseColorBase=" + floats((BASE,) * 3),
            "DiffuseColor1=" + floats(tint),
            "ReflectionPower=%.2f" % reflection)
        print(name)


if __name__ == "__main__":
    main(*sys.argv[1:4])
