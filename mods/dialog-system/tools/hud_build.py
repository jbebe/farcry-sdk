"""Writes the layer's HUD fragments: the list of answers, in every aspect and language of hud.mgb.

    python mods/dialog-system/tools/hud_build.py <the common archive's ui\\localized folder>

The list sits where the subtitle sits, in the subtitle's font, size and stretch. Six rows, each an area
of its own holding two gun stains and the row's text twice, dim and lit; the plugin fills them, shows
the ones it uses and lights one. Each row's timeline sets its stains' width and the list's timeline its
left edge, a frame per unit of text width (docs/docs/magma-ui/engine-interop.md, Driving an area's
timeline from code).
"""
import shutil
import subprocess
import sys
import tempfile
import xml.etree.ElementTree as ET
from pathlib import Path

from dialog_build import find_cli

HERE = Path(__file__).resolve().parent
LAYER = HERE.parent / "layer" / "mods" / "ui" / "localized"
VARIANTS = [(aspect, lang) for aspect in ("pc", "pcwidescreen") for lang in ("eng", "fre", "ger", "ita", "spa")]

PACKAGE = "#A1126B78"
HUD_PAGE = "#F2CDBA4C"
SUBTITLE = "#44E3C147"
SUBTITLE_WIDTH = 750
# As many as the plugin's Choices::kMaxRows.
ROWS = 6
# Below the subtitle's first line, the last row's top; and from row to row.
LAST_ROW_DROP = 16
ROW_STEP = 31
# The stains reach this far past the text on either side, and above and below its box.
STAIN_PAD_X = 31
STAIN_TOP = -8
STAIN_BOTTOM = 39
# The widest row the timelines reach, in text units; a wider one keeps this width.
MAX_WIDTH = 1280
# Interpolation flags: an instance's POSITION.x, an image's RIGHT.
FLAG_POSITION_X = 2
FLAG_RIGHT = 0x200
SPACE = "base64:IAA="


def u16(value):
    return str(value % 65536)


def scale_state(x, y, scale_x, flags=0):
    return (f'<ScaleState INTERPOLATIONFLAGS="{flags}" STATECOLOR="FFFFFFFF" ROTATION="0" ORIGIN.x="0" '
            f'ORIGIN.y="0" POSITION.x="{u16(round(x))}" POSITION.y="{u16(y)}" SCALEX="{scale_x}" SCALEY="1" />')


def instance(name, keyframes):
    return f"""<Element slot="33" type="AreaInstance" HIDDEN="false" ISDUPLICATABLE="true" MASKMODE="NOMASK">
  <USERDATA name="{name}"><PROPERTIES /></USERDATA>
  <KEYFRAMES>{keyframes}</KEYFRAMES>
  <AreaInstance LABEL="" INDEXOFFSET="0">
    <MATERIALLINK present="false" />
    <LINK slot="151" TIMING="NoTimingStrategy" PACKAGE="{PACKAGE}" AREA="{name}" ISUSINGDUPLICATEDAREA="false" />
  </AreaInstance>
</Element>"""


def stain(name):
    def state(right, flags=0):
        return (f'<ImageState INTERPOLATIONFLAGS="{flags}" STATECOLOR="FFFFFFFF" ROTATION="0" ORIGIN.x="0" '
                f'ORIGIN.y="0" LEFT="{u16(-STAIN_PAD_X)}" RIGHT="{u16(right)}" TOP="{u16(STAIN_TOP)}" '
                f'BOTTOM="{STAIN_BOTTOM}" SHADOWCOLOR="00000000" SHADOWOFFSETX="0" SHADOWOFFSETY="0" '
                'TILING.x="1" TILING.y="1" OFFSET.x="0" OFFSET.y="0" FLIPHORIZONTAL="false" FLIPVERTICAL="false" '
                'ACTUALSIZE="false" COLOR1="FFFFFFFF" COLOR2="FFFFFFFF" COLOR3="FFFFFFFF" COLOR4="FFFFFFFF" />')

    # Frame 0 is no stain at all; from frame 1, a text `frame - 1` units wide. A keyframe's easing is
    # the one into it from the keyframe before.
    return f"""<Element slot="74" type="Image" HIDDEN="false" ISDUPLICATABLE="true" MASKMODE="NOMASK">
  <USERDATA name="{name}"><PROPERTIES /></USERDATA>
  <KEYFRAMES>
    <Keyframe name="{name}_none" IDX="0" INTERPOLATION="None">{state(-STAIN_PAD_X)}</Keyframe>
    <Keyframe name="{name}_narrowest" IDX="1" INTERPOLATION="None">{state(STAIN_PAD_X)}</Keyframe>
    <Keyframe name="{name}_widest" IDX="{MAX_WIDTH + 1}" INTERPOLATION="Linear">{state(MAX_WIDTH + STAIN_PAD_X, FLAG_RIGHT)}</Keyframe>
  </KEYFRAMES>
  <Image BLENDINGMODE="Normal" ALPHABLENDFIRST="false" ADDRESSINGMODEU="Clamp" ADDRESSINGMODEV="Clamp">
    <MATERIALLINK present="true" id="hud_gun_stain" PACKAGE="" />
  </Image>
</Element>"""


def text(name, color, shadow):
    return f"""<Element slot="50" type="Text" HIDDEN="false" ISDUPLICATABLE="true" MASKMODE="NOMASK">
  <USERDATA name="{name}"><PROPERTIES /></USERDATA>
  <KEYFRAMES>
    <Keyframe name="{name}_kf" IDX="0" INTERPOLATION="None">
      <TextState INTERPOLATIONFLAGS="0" STATECOLOR="{color}" ROTATION="0" ORIGIN.x="0" ORIGIN.y="0" LEFT="0" RIGHT="{MAX_WIDTH}" TOP="0" BOTTOM="44" OFFSETY="0" ABSOFFSETY="0" SHADOWCOLOR="{shadow}" HEIGHT="22" SHADOWOFFSETX="2" SHADOWOFFSETY="2" LEADING="22" TRACKING="65526" />
    </Keyframe>
  </KEYFRAMES>
  <Text useStringTable="false" STRING="{SPACE}" ALIGNMENTX="LEFT" ALIGNMENTY="TOP" WRAPPING="false" CLIPPING="false" ELLIPSIS="false" AUTOSIZED="false" BOLD="false" ITALICS="false" UNDERLINED="false" BLENDINGMODE="Normal" ALPHABLENDFIRST="false">
    <FONTFAMILY present="true" id="#24EE0F45" PACKAGE="\\fonts.mgb" />
  </Text>
</Element>"""


def area(name, children):
    return f"""<Area slot="44" type="Area" FRAMERATE="30" CURRENTFRAME="0" STATICBOX="0 0 0 0">
  <USERDATA name="{name}"><PROPERTIES /></USERDATA>
  <CHILDREN>{''.join(children)}</CHILDREN>
</Area>"""


def row_area(n):
    # The subtitle's ink and shadow at 0.6 for the rest, white with a 0.6 shadow for the lit row.
    return area(f"a_ds_row{n}", [stain(f"i_ds_row{n}_stain1"), stain(f"i_ds_row{n}_stain2"),
                                 text(f"t_ds_row{n}_dim", "99AAAAAA", "5A000000"),
                                 text(f"t_ds_row{n}_lit", "FFFFFFFF", "99000000")])


def list_area(centre, last_top, scale_x):
    # Frame w puts the rows' left edge where a block w text units wide sits centred.
    rows = []
    for n in range(1, ROWS + 1):
        y = last_top - (ROWS - n) * ROW_STEP
        keyframes = (f'<Keyframe name="a_ds_row{n}_narrowest" IDX="0" INTERPOLATION="None">'
                     f"{scale_state(centre, y, scale_x)}</Keyframe>"
                     f'<Keyframe name="a_ds_row{n}_widest" IDX="{MAX_WIDTH}" INTERPOLATION="Linear">'
                     f"{scale_state(centre - MAX_WIDTH * float(scale_x) / 2, y, scale_x, FLAG_POSITION_X)}</Keyframe>")
        rows.append(instance(f"a_ds_row{n}", keyframes))
    return area("a_ds_list", rows)


def export(name, kind, path):
    slot = {"Area": 44, "Element": 69}[kind]
    return f'<GENERICOBJECT name="{name}"><LINK slot="{slot}" LASTOBJECTTYPE="{kind}" IDS="{PACKAGE} {HUD_PAGE} {path}" /></GENERICOBJECT>'


def exports():
    out = [export("DS_LIST", "Element", "a_ds_list"), export("DS_LIST_AREA", "Area", "a_ds_list a_ds_list")]
    for n in range(1, ROWS + 1):
        row = f"a_ds_list a_ds_list a_ds_row{n}"
        out += [export(f"DS_SLOT{n}", "Element", row), export(f"DS_ROW{n}", "Area", f"{row} a_ds_row{n}")]
        out += [export(f"DS_ROW{n}_{part.upper()}", "Element", f"{row} a_ds_row{n} {kind}_ds_row{n}_{part}")
                for kind, part in (("i", "stain1"), ("i", "stain2"), ("t", "dim"), ("t", "lit"))]
    return out


def edit(root):
    page = next(a for a in root.find("CHILDREN") if a.find("USERDATA").get("name") == HUD_PAGE)
    subtitle = next(e for e in page.find("CHILDREN") if e.find("USERDATA").get("name") == SUBTITLE)
    place = subtitle.find("KEYFRAMES/Keyframe/ScaleState")
    x, y, scale_x = int(place.get("POSITION.x")), int(place.get("POSITION.y")), place.get("SCALEX")
    centre = x + SUBTITLE_WIDTH * float(scale_x) / 2
    page.find("CHILDREN").append(ET.fromstring(instance("a_ds_list", f'<Keyframe name="a_ds_list_place" IDX="0" '
                                                         f'INTERPOLATION="None">{scale_state(0, 0, 1)}</Keyframe>')))
    root.find("CHILDREN").append(ET.fromstring(list_area(centre, y + LAST_ROW_DROP, scale_x)))
    for n in range(1, ROWS + 1):
        root.find("CHILDREN").append(ET.fromstring(row_area(n)))
    for line in exports():
        root.find("GENERICOBJECTTABLE/GENERICOBJECTS").append(ET.fromstring(line))
    return x, y, scale_x


def main(localized):
    cli = find_cli(HERE)

    def run(*args):
        done = subprocess.run([cli, *args], capture_output=True, text=True)
        if done.returncode != 0:
            raise SystemExit(f"jackall-cli {' '.join(args)}:\n{done.stdout}{done.stderr}")

    for aspect, lang in VARIANTS:
        retail = Path(localized) / aspect / lang / "ui" / "hud.mgb"
        out = LAYER / aspect / lang / "ui" / "hud.mgb"
        with tempfile.TemporaryDirectory() as work:
            xml = Path(work) / "hud.xml"
            run("mgb", "decode", str(retail), "-o", str(xml))
            tree = ET.parse(xml)
            x, y, scale_x = edit(tree.getroot())
            tree.write(xml, encoding="utf-8")
            run("mgb", "verify", str(xml))
            shutil.rmtree(out, ignore_errors=True)
            run("mgb", "fragments", str(xml), "--base", str(retail), "--out", str(out))
        print(f"{aspect}/{lang}: subtitle at {x},{y} scaled {scale_x}")


if __name__ == "__main__":
    main(sys.argv[1])
