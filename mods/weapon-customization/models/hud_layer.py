r"""Weapon Customization's HUD: the bullet icon of the weapon panel in three forms, as fragments of every
retail hud.mgb.

The stock icon in area a_ammo_bullet_fade draws four bullets, which is what a full-auto gun shows. Two
copies, cropped with ImageState TILING and OFFSET on the same material, draw the left three bullets and
the left one, where the stock icon has them. All three are exported by name; the plugin shows the one
that fits the gun's fire mode.

    called from build_layer.py's main
"""
import os
import re
import subprocess

STOCK_IMAGE = "#4143B0F3"
PACKAGE_PATH = "#A1126B78 #F2CDBA4C #4FA801E9 #4FA801E9 #2BE1806F #2BE1806F"
LANGUAGES = ("eng", "fre", "ger", "ita", "spa")
TEXTURE_WIDTH = 32
# The stock image's LEFT, so that a kept bullet stays where the stock icon has it.
STOCK_LEFT = 84

# Export name, element and the texel columns of the texture it keeps, None for the stock image itself; a kept
# range starts and ends on empty columns.
ICONS = (("WC_FIREMODE_FOUR", STOCK_IMAGE, None), ("WC_FIREMODE_THREE", "wc_firemode_three", (4, 22)),
         ("WC_FIREMODE_ONE", "wc_firemode_one", (4, 10)))


def element_range(lines, name):
    """The first and last line of the element called `name`."""
    first = next(i for i, line in enumerate(lines) if '<USERDATA name="%s">' % name in line) - 1
    indent = lines[first][:lines[first].index("<")]
    return first, next(i for i in range(first, len(lines)) if lines[i] == indent + "</Element>")


def crop(element, name, first, last):
    """A copy of the stock image's lines named `name`, drawing texel columns first to last."""
    left = STOCK_LEFT + first
    out = []
    for line in element:
        line = re.sub(r'LEFT="\d+" RIGHT="\d+"', 'LEFT="%d" RIGHT="%d"' % (left, left + last - first), line)
        line = re.sub(r'TILING\.x="[^"]*"', 'TILING.x="%s"' % ((last - first) / TEXTURE_WIDTH), line)
        line = re.sub(r'OFFSET\.x="[^"]*"', 'OFFSET.x="%s"' % (first / TEXTURE_WIDTH), line)
        out.append(line.replace('<USERDATA name="%s">' % STOCK_IMAGE, '<USERDATA name="%s">' % name))
    return out


def add_icons(lines):
    """`lines`, a decoded hud.mgb, with the two cropped images after the stock one and all three exported."""
    first, last = element_range(lines, STOCK_IMAGE)
    stock = lines[first:last + 1]
    copies = [crop(stock, element, *kept) for _, element, kept in ICONS if kept]
    lines = lines[:last + 1] + [line for copy in copies for line in copy] + lines[last + 1:]
    exports = ['    <GENERICOBJECT name="%s">\n      <LINK slot="69" LASTOBJECTTYPE="Element" IDS="%s %s" />\n'
               '    </GENERICOBJECT>' % (export, PACKAGE_PATH, element) for export, element, _ in ICONS]
    objects = next(i for i, line in enumerate(lines) if "<GENERICOBJECTS>" in line)
    return lines[:objects + 1] + exports + lines[objects + 1:]


def build(cli, retail, layer, work):
    """Writes the fragments of every retail hud.mgb under `retail` into `layer`, as
    <pc|pcwidescreen>\\<language>\\ui\\hud.mgb\\. Returns the variants written."""
    os.makedirs(work, exist_ok=True)
    written = []
    for pack in ("pc", "pcwidescreen"):
        for language in LANGUAGES:
            source = os.path.join(retail, pack, language, "ui", "hud.mgb")
            xml = os.path.join(work, "%s_%s_hud.xml" % (pack, language))
            subprocess.run([cli, "mgb", "decode", source, "-o", xml], check=True, stdout=subprocess.DEVNULL)
            with open(xml, encoding="utf-8") as stream:
                lines = stream.read().splitlines()
            with open(xml, "w", encoding="utf-8", newline="\n") as stream:
                stream.write("\n".join(add_icons(lines)) + "\n")
            subprocess.run([cli, "mgb", "verify", xml], check=True, stdout=subprocess.DEVNULL)
            target = os.path.join(layer, pack, language, "ui", "hud.mgb")
            subprocess.run([cli, "mgb", "fragments", xml, "--base", source, "--out", target], check=True,
                           stdout=subprocess.DEVNULL)
            written.append(pack + "\\" + language)
    return written
