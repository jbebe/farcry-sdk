"""The post's icon on the map in the hand: red while the post is hostile, the game's own white once it is
taken. Two pictures from the same spot 65 m south of the post, one before and one after the post is taken,
for a look; the check is that the map comes up at all on the test range. Needs Map Overhaul out of the
install, as it keeps the game's icons. God mode is on throughout.
"""

import time

from outpost import OUTSIDE, Events, Run, go, set_god, stage, take_post

# Seconds for the map to come up or go away, and the pitch that looks down at the sheet.
GADGET_SECONDS = 4.0
LOOK_DOWN = -35.0
# Where the icon lies on the held map seen from 65 m south of the post, as shares of the frame's width and
# height, and half the box searched around it as a share of the width; the red pixels it takes to be red.
ICON = (0.52, 0.634)
HALF = 0.02
RED = 100


def read_map(game, run, label):
    game.action("toggle_gadget", 1.0)
    time.sleep(GADGET_SECONDS)
    game.look(0.0, LOOK_DOWN)
    time.sleep(1.0)
    picture = run.shot(game, label)
    game.action("toggle_gadget", 1.0)
    time.sleep(GADGET_SECONDS)
    return picture


def red_pixels(picture):
    """The strongly red pixels around where the post's icon lies on the sheet, as shares of the frame."""
    from PIL import Image

    image = Image.open(picture).convert("RGB")
    width, height = image.size
    box = (int(width * ICON[0] - width * HALF), int(height * ICON[1] - width * HALF),
           int(width * ICON[0] + width * HALF), int(height * ICON[1] + width * HALF))
    return sum(r > 100 and r > g + 50 and r > b + 50 for r, g, b in image.crop(box).get_flattened_data())


run = Run("outpost icons", mods=["outpost-overhaul"])
with run.launch("demorange") as game:
    events = Events()
    set_god(game, True)
    stage(game, events, run, OUTSIDE, 0)
    hostile = red_pixels(read_map(game, run, "the post hostile, the map in the hand"))
    run.expect("a red icon at the hostile post", hostile >= RED, f"{hostile} red pixels")
    take_post(game, events, run)
    go(game, OUTSIDE)
    time.sleep(3.0)
    taken = red_pixels(read_map(game, run, "the post taken, the map in the hand"))
    run.expect("no red icon at the taken post", taken < RED, f"{taken} red pixels")
run.finish()
