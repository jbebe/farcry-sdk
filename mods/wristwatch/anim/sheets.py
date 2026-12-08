"""Contact sheets from review.py's renders: one per bank, captioned, and an overview of each bank's hold.

    python sheets.py <review folder>
"""
import json
import os
import sys

from PIL import Image, ImageDraw, ImageFont

FOLDER = sys.argv[1]
CELL = (480, 270)
COLUMNS = 4
CAPTION = 62
# The frame each bank is shown at in the overview: the hold, or where the clip comes closest to it.
HOLD = {"draw_+000fw_watch_i1": "last", "draw_+000fw_watchbedroll_i1": "last", "holster_+000fw_watch_i1": "first",
        "idle_+000fw_watch_i1": "middle", "rotate_+000fw_watchbedroll_i1": "first",
        "transitionccw_+000fw_watch_i1": "first", "transitioncw_+000fw_watch_i1": "first",
        "agree_+000fw_watchbedroll_i1": "first"}
review = json.load(open(os.path.join(FOLDER, "review.json")))
try:
    font = ImageFont.truetype("arial.ttf", 14)
    big = ImageFont.truetype("arial.ttf", 18)
except OSError:
    font = big = ImageFont.load_default()


def picture(bank, frame):
    name = bank.split("_")[0] + "_" + bank.split("_")[2]
    return Image.open(os.path.join(FOLDER, "%s_f%02d.png" % (name, frame))).convert("RGB").resize(CELL)


def worst(entries):
    return max(entries, key=lambda e: max(e["right_in_left_mm"], e["left_in_right_mm"], e["right_in_case_mm"]))


def caption(entry):
    gaps = entry["gap_mm"]
    return ["f%02d  hands overlap %d tris, R in L %.1f mm, L in R %.1f mm" % (
                entry["frame"], entry["overlaps"], entry["right_in_left_mm"], entry["left_in_right_mm"]),
            "R digits in watch case %.1f mm   gap to bezel: thumb %.1f mm, index %.1f mm" % (
                entry["right_in_case_mm"], gaps["Thumb"], gaps["Index"])]


for bank, entries in review.items():
    if bank not in HOLD:
        continue
    rows = (len(entries) + COLUMNS - 1) // COLUMNS
    top = 70
    sheet = Image.new("RGB", (CELL[0] * COLUMNS, top + rows * (CELL[1] + CAPTION)), (28, 28, 34))
    draw = ImageDraw.Draw(sheet)
    bad = worst(entries)
    depth = max(bad["right_in_left_mm"], bad["left_in_right_mm"], bad["right_in_case_mm"])
    draw.text((8, 6), bank, font=big, fill=(255, 255, 255))
    draw.text((8, 32), "worst remaining intersection: frame %d, %.1f mm deep (R in L %.1f, L in R %.1f, R in case %.1f), "
              "%d overlapping triangles; red border marks it" % (
                  bad["frame"], depth, bad["right_in_left_mm"], bad["left_in_right_mm"], bad["right_in_case_mm"],
                  bad["overlaps"]), font=font, fill=(255, 200, 120))
    for i, entry in enumerate(entries):
        x, y = (i % COLUMNS) * CELL[0], top + (i // COLUMNS) * (CELL[1] + CAPTION)
        sheet.paste(picture(bank, entry["frame"]), (x, y))
        if entry is bad and depth > 0:
            draw.rectangle([x, y, x + CELL[0] - 1, y + CELL[1] - 1], outline=(230, 40, 40), width=4)
        for line, text in enumerate(caption(entry)):
            draw.text((x + 6, y + CELL[1] + 4 + line * 18), text, font=font, fill=(235, 235, 235))
    sheet.save(os.path.join(FOLDER, "sheet_%s_%s.png" % (bank.split("_")[0], bank.split("_")[2])))

picks = []
for bank, entries in review.items():
    if bank not in HOLD:
        continue
    where = HOLD[bank]
    entry = entries[0] if where == "first" else entries[-1] if where == "last" else entries[len(entries) // 2]
    picks.append((bank, entry))
sheet = Image.new("RGB", (CELL[0] * 4, 2 * (CELL[1] + 30)), (28, 28, 34))
draw = ImageDraw.Draw(sheet)
for i, (bank, entry) in enumerate(picks):
    x, y = (i % 4) * CELL[0], (i // 4) * (CELL[1] + 30)
    sheet.paste(picture(bank, entry["frame"]), (x, y))
    draw.text((x + 6, y + CELL[1] + 6), "%s f%02d" % (bank.replace("_+000fw", "").replace("_i1", ""), entry["frame"]),
              font=font, fill=(235, 235, 235))
sheet.save(os.path.join(FOLDER, "sheet_overview.png"))
print("sheets written")
