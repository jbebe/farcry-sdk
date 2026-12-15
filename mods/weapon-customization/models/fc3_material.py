"""The suppressor's material: Far Cry 3's silencer texture set made into Far Cry 2 textures and a Weapon material.

Weapon samples a diffuse map and a control map (red the specular weight, green the rust layer's weight, blue
the tint weight) and no normal map, so silencer_d becomes the albedo, silencer_m the control map's red, and
silencer_n goes unused. Far Cry 3 has no wear mask: the control map's green is 0, so the can never rusts.
"""
import os
import subprocess
import sys
import tempfile

import numpy as np
from PIL import Image

class Set:
    """One converted texture set: its game folder and file stem, its material's name, and the PNG stems of the
    Far Cry 3 diffuse and mask maps."""

    def __init__(self, stem, name, diffuse, mask, textures=None, template=None):
        self.folder = "graphics\\weapons\\weaponcustomization\\" + stem
        self.material = self.folder + "\\" + stem + ".xbm"
        self.albedo = self.folder + "\\" + stem + "_d.xbt"
        self.control = self.folder + "\\" + stem + "_c.xbt"
        self.name, self.diffuse, self.mask = name, diffuse, mask
        # A folder of PNGs of its own and a material to copy, in place of build()'s arguments.
        self.textures, self.template = textures, template


SUPPRESSOR = Set("suppressor", "SUPPRESSOR", "silencer_d", "silencer_m")
REFLEX = Set("reflex", "REFLEX", "reflex_a_2_d", "reflex_a_2_m")
# The rifles' can, the DLC silenced shotgun's: its own material (a Weapon one) is copied for its tilings and its
# diffuse and mask are the shotgun's, regraded black by RIFLE_BAND and rifle_control().
SHOTGUN = os.path.join("derived", "dlc1-silenced-shotgun")
RIFLE_SUPPRESSOR = Set("rifle_suppressor", "RIFLE_SUPPRESSOR", "infra_bridges_metal_s", "silenced_shotgun_state01_m",
                       SHOTGUN, os.path.join("downloadcontent", "dlc1", "entitylibrary",
                                                                  "graphics", "_materials",
                                                                  "sdore2-m-2008092937234280.xbm"))
MATERIAL = SUPPRESSOR.material
RIFLE_MATERIAL = RIFLE_SUPPRESSOR.material
# The rifle can's albedo band: gunmetal near black once dimmed by TINT.
RIFLE_BAND = (0.07, 0.25)
# The material's albedo fitted to the band the texturing doc gives, then dimmed by a neutral tint.
BAND = (0.13, 0.52)
TINT = 0.45
LUMA = np.array([0.3, 0.59, 0.11], np.float32)


def albedo(image, band=BAND):
    """The silencer's diffuse with its luma's 1st to 99th percentile mapped onto the weapon band."""
    rgb = np.asarray(image.convert("RGB"), np.float32) / 255
    luma = rgb @ LUMA
    low, high = np.percentile(luma, [1, 99])
    target = band[0] + (np.clip(luma, low, high) - low) / (high - low) * (band[1] - band[0])
    scaled = np.where((luma > 0.02)[..., None], rgb * (target / np.maximum(luma, 1e-4))[..., None], target[..., None])
    return Image.fromarray((np.clip(scaled, 0, 1) * 255 + 0.5).astype(np.uint8), "RGB")


def control(mask):
    """Red the specular weight from the mask's blue, which is bare metal: a bimodal range like retail's,
    green 0 and blue full."""
    blue = np.asarray(mask.convert("RGB"), np.float32)[..., 2] / 255
    red = (0.05 + 0.75 * blue) * 255
    out = np.zeros(blue.shape + (3,), np.uint8)
    out[..., 0] = (red + 0.5).astype(np.uint8)
    out[..., 2] = 255
    return Image.fromarray(out, "RGB")


def rifle_control(mask):
    """The shotgun's mask, whose red is its specular weight, kept modest: a dull base and 0.3 of the mask on top;
    green (rust) 0, blue (tint) full."""
    red = np.asarray(mask.convert("RGB"), np.float32)[..., 0]
    out = np.zeros(red.shape + (3,), np.uint8)
    out[..., 0] = ((0.04 * 255 + 0.3 * red) + 0.5).astype(np.uint8)
    out[..., 2] = 255
    return Image.fromarray(out, "RGB")


def build(cli, texconv, textures, game, template, layer, spec=SUPPRESSOR, tmp=None):
    """Writes the set's two textures and its material into the layer; returns the albedo's mean times its tint.
    A set with its own `textures` folder (under `tmp`) and `template` (under tmp\\gamefiles) is the rifle can's."""
    rifle = spec.template is not None
    if rifle:
        textures = os.path.join(tmp, spec.textures)
        template = os.path.join(tmp, "gamefiles", spec.template)
    def run(*args):
        result = subprocess.run([str(a) for a in args], capture_output=True, text=True)
        if result.returncode != 0:
            sys.exit("%s failed:\n%s%s" % (os.path.basename(str(args[0])), result.stdout, result.stderr))

    def encode(image, game_path):
        out = os.path.join(layer, game_path.replace("\\", os.sep))
        os.makedirs(os.path.dirname(out), exist_ok=True)
        with tempfile.TemporaryDirectory() as scratch:
            png = os.path.join(scratch, "t.png")
            image.save(png)
            run(texconv, "-nologo", "-f", "BC1_UNORM", "-m", "0", "-dx9", "-y", "-o", scratch, png)
            run(cli, "xbt", "build", os.path.join(scratch, "t.dds"), "-o", out)

    mask = Image.open(os.path.join(textures, spec.mask + ".png"))
    diffuse = albedo(Image.open(os.path.join(textures, spec.diffuse + ".png")), RIFLE_BAND if rifle else BAND)
    encode(diffuse, spec.albedo)
    encode(rifle_control(mask) if rifle else control(mask), spec.control)
    out = os.path.join(layer, spec.material.replace("\\", os.sep))
    run(cli, "xbm", "new", out, "--name", spec.name, "--from", template)
    tint = ",".join([str(TINT)] * 3)
    values = {"DiffuseTexture1": spec.albedo, "MaskTexture1": spec.control, "MaskTextureBroken": spec.control,
              "DiffuseColor1": tint, "DiffuseColorBase": tint,
              "DiffuseColor1Broken": tint, "DiffuseColorBaseBroken": tint}
    if rifle:
        # The shotgun's material keeps its tilings and its brushed specular; its shine and reflection are dimmed.
        values.update({"SpecularPower": "20", "SpecularColorBase": "0.02", "SpecularColorBaseBroken": "0.02",
                       "ReflectionPower": "0.15"})
    else:
        values.update({"DiffuseTiling1": "1,1",
                       "SpecularTexture1": "graphics\\_textures\\specular\\metalweapon02_s.xbt",
                       "SpecularTiling1": "12,12", "SpecularPower": "30", "SpecularColor1": "2",
                       "SpecularColor1Broken": "2", "SpecularColorBase": "0.043",
                       "SpecularColorBaseBroken": "0.043"})
    run(cli, "xbm", "set", out, *["%s=%s" % item for item in values.items()], "-g", game)
    return float((np.asarray(diffuse, np.float32) / 255 @ LUMA).mean()) * TINT
