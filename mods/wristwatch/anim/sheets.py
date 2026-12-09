"""Contact sheets from review.py's renders: one per bank, the overview of each bank's hold, the turning bank's
five frames with a transition's re-grip, and the idle's last five frames running into its first five.

    python sheets.py <review folder>
"""
import json
import os
import sys

from PIL import Image, ImageDraw, ImageFont

FOLDER = sys.argv[1]
CELL = (480, 270)
CAPTION = 44
HOLD = {"draw_+000fw_watch_i1": -1, "draw_+000fw_watchbedroll_i1": -1, "holster_+000fw_watch_i1": 0,
        "idle_+000fw_watch_i1": 90, "rotate_+000fw_watchbedroll_i1": 0, "transitionccw_+000fw_watch_i1": 0,
        "transitioncw_+000fw_watch_i1": 0, "agree_+000fw_watchbedroll_i1": 0}
TURNING = [("rotate_+000fw_watchbedroll_i1", f) for f in (0, 6, 13, 19, 26)] + [("transitioncw_+000fw_watch_i1", 16)]
IDLE = "idle_+000fw_watch_i1"
review = json.load(open(os.path.join(FOLDER, "review.json")))
banks = review["banks"]
try:
    font = ImageFont.truetype("arial.ttf", 14)
    big = ImageFont.truetype("arial.ttf", 18)
except OSError:
    font = big = ImageFont.load_default()


def short(bank):
    return bank.split("_")[0] + "_" + bank.split("_")[2]


def cell(bank, f):
    """A frame's picture, its two caption lines and whether the arms meet or a right digit cuts the watch."""
    entry = banks[bank][str(f)]
    image = Image.open(os.path.join(FOLDER, "%s_f%03d.png" % (short(bank), f))).convert("RGB").resize(CELL)
    gaps, arms = entry["gap_mm"], entry["overlaps"]["left hand"] + entry["overlaps"]["left forearm"]
    return image, [
        "%s frame %d (f%02d)  L/R cuts %d, R digits/watch cuts %d" % (short(bank), f + 1, f, arms, entry["into_watch"]),
        "R tip to rim: thumb %.1f, index %.1f, middle %.1f mm" % (gaps["Thumb"], gaps["Index"], gaps["Middle"])], \
        arms + entry["into_watch"] > 0


def sheet(title, cells, columns, name):
    rows = (len(cells) + columns - 1) // columns
    top = 36
    out = Image.new("RGB", (CELL[0] * columns, top + rows * (CELL[1] + CAPTION)), (28, 28, 34))
    draw = ImageDraw.Draw(out)
    draw.text((8, 8), title, font=big, fill=(255, 255, 255))
    for i, (image, lines, bad) in enumerate(cells):
        x, y = (i % columns) * CELL[0], top + (i // columns) * (CELL[1] + CAPTION)
        out.paste(image, (x, y))
        if bad:
            draw.rectangle([x, y, x + CELL[0] - 1, y + CELL[1] - 1], outline=(230, 40, 40), width=4)
        for n, text in enumerate(lines):
            draw.text((x + 6, y + CELL[1] + 4 + n * 18), text, font=font, fill=(235, 235, 235))
    out.save(os.path.join(FOLDER, name))


for bank, entries in banks.items():
    sheet("%s (red: the arms meet, or a right digit is inside the watch)" % bank,
          [cell(bank, int(f)) for f in sorted(entries, key=int)], 4, "sheet_%s.png" % short(bank))
cells = []
for bank, entries in banks.items():
    last = max(int(f) for f in entries)
    cells.append(cell(bank, HOLD[bank] % (last + 1)))
sheet("Each bank at its hold", cells, 4, "sheet_overview.png")
sheet("The turning bank's frames 1, 7, 14, 20, 27 and a transition's re-grip", [cell(b, f) for b, f in TURNING], 3,
      "sheet_turning.png")
last = max(int(f) for f in banks[IDLE])
seam = list(range(last - 4, last + 1)) + list(range(5))
sheet("The idle loop's seam: its last five frames, then its first five", [cell(IDLE, f) for f in seam], len(seam),
      "sheet_idle_seam.png")
print("sheets written")
