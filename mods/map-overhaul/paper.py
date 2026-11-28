# The printed sheet on paper that has aged a little, and the ballpoint written over it; and the held sheet
# worn along its folds.
import math

import numpy as np
from PIL import Image, ImageDraw
from scipy import ndimage

# What the print fades toward, and how far.
YELLOWED = np.array([0.965, 0.945, 0.885], np.float32)
FADE = 0.2
DESATURATE = 0.1
# The held sheet's folds, a third of it in from each side: the print rubbed toward bare paper in a band
# WORN_WIDTH across, millimetres, by up to WORN, unevenly, and CROSSING_WEAR times more within CROSSING_REACH,
# millimetres, of where folds cross; down each fold a broken crease line darkening by up to CREASE_LINE.
WORN_WIDTH, WORN = 5.0, 0.55
CROSSING_REACH, CROSSING_WEAR = 12.0, 1.0
CREASE_LINE = 0.3
# Short wrinkles across each fold, a third of them by the crossings: how many to a fold, how far they reach,
# millimetres, how far from square to the fold they lean, degrees, and how much one turns along its length,
# radians. Each is a crease line with a band either side, shadowed on one and lit on the other, which faces
# the light from the picture's top left: how much each darkens or lightens, the bands' width and how far they
# are softened, pixels.
WRINKLES, WRINKLE_REACH, WRINKLE_LEAN, WRINKLE_BEND = (30, 45), (2.0, 12.0), 50.0, 0.15
FOLD, SHADOW, LIGHT = 0.25, 0.12, 0.15
BAND, BAND_SOFTENING, FOLD_SOFTENING = 3, 1.2, 0.4
TOWARD_LIGHT = (-math.sqrt(0.5), -math.sqrt(0.5))


def noise(rng, shape, scale):
    # Smooth noise with features about `scale` pixels across, unit variance.
    h, w = shape
    small = rng.standard_normal((h // scale + 4, w // scale + 4)).astype(np.float32)
    big = ndimage.zoom(ndimage.gaussian_filter(small, 1), scale, order=3)[:h, :w] if scale > 1 else small[:h, :w]
    return (big - big.mean()) / big.std()


def finish(base, ink, seed=7):
    rng = np.random.default_rng(seed)
    shape = base.shape[:2]
    img = base[..., :3].astype(np.float32) / 255

    grey = img @ np.array([0.299, 0.587, 0.114], np.float32)
    img += (grey[..., None] - img) * DESATURATE
    img += (YELLOWED - img) * FADE

    # Uneven tone, and yellowing only where it is darker, so the paper never turns grey or blue.
    blotches = noise(rng, shape, 400) * 0.6 + noise(rng, shape, 60) * 0.4
    grain = ndimage.gaussian_filter(rng.standard_normal(shape).astype(np.float32), 0.7)
    grain /= grain.std()
    img *= (1 - np.abs(blotches) * 0.012 + grain * 0.016)[..., None]
    img *= 1 - np.clip(blotches, 0, None)[..., None] * np.array([0.0, 0.012, 0.045], np.float32)

    # Ballpoint sits in the paper as a multiply, and skips a little where the grain stands up.
    cover = ink[..., 3].astype(np.float32) / 255 * np.clip(0.9 - grain * 0.08, 0, 1)
    colour = ink[..., :3].astype(np.float32) / 255
    img *= 1 - cover[..., None] * (1 - colour)
    return (np.clip(img, 0, 1) * 255).astype(np.uint8)


def folds(picture, px_per_mm, seed=11):
    """The whole sheet's picture, RGB bytes, worn along its folds: the print rubbed toward bare paper, the most
    where folds cross, a broken crease line down each fold, and short wrinkles across it, each a crease line
    between a shadowed band and a lit one, fading toward its far end."""
    rng = np.random.default_rng(seed)
    h, w = picture.shape[:2]
    masks = {part: Image.new("L", (w, h)) for part in ("fold", "shadow", "light")}
    pens = {part: ImageDraw.Draw(mask) for part, mask in masks.items()}

    def crease(x, y, angle, reach):
        # Short ones the most often.
        steps = max(int((reach[0] + (reach[1] - reach[0]) * rng.random() ** 2) * px_per_mm), 2)
        bend = rng.uniform(-WRINKLE_BEND, WRINKLE_BEND) / steps
        for step in range(steps):
            fade = int(255 * (1 - step / steps))
            ahead = (x + math.cos(angle), y + math.sin(angle))
            lit = (-math.sin(angle), math.cos(angle))
            if lit[0] * TOWARD_LIGHT[0] + lit[1] * TOWARD_LIGHT[1] < 0:
                lit = (-lit[0], -lit[1])
            pens["fold"].line([(x, y), ahead], fill=fade)
            for part, side in (("light", BAND / 2), ("shadow", -BAND / 2)):
                across = (lit[0] * side, lit[1] * side)
                pens[part].line([(x + across[0], y + across[1]), (ahead[0] + across[0], ahead[1] + across[1])],
                                fill=fade, width=BAND)
            (x, y), angle = ahead, angle + bend

    # Each fold by the point at a share of the way along it and its direction, in the picture's x right, y
    # down, and where folds cross.
    lines = [(lambda t, k=k: (w * k / 3, t * h), math.pi / 2) for k in (1, 2)]
    lines += [(lambda t, k=k: (t * w, h * k / 3), 0.0) for k in (1, 2)]
    crossings = [(w * i / 3, h * j / 3) for i in (1, 2) for j in (1, 2)]
    for at, along in lines:
        count = rng.integers(*WRINKLES)
        for n in range(count):
            # A third of them by the crossings, the rest anywhere along the fold.
            t = rng.choice([1 / 3, 2 / 3]) + rng.normal(0, 0.02) if n < count // 3 else rng.uniform(0.02, 0.98)
            x, y = at(min(max(t, 0.0), 1.0))
            across = along + math.pi / 2 * rng.choice([-1, 1])
            crease(x, y, across + math.radians(rng.uniform(-WRINKLE_LEAN, WRINKLE_LEAN)), WRINKLE_REACH)

    img = picture[..., :3].astype(np.float32) / 255
    ys, xs = np.mgrid[0:h, 0:w].astype(np.float32)
    off = [xs - w * k / 3 for k in (1, 2)] + [ys - h * k / 3 for k in (1, 2)]
    # The rub, uneven along the folds and heaviest where they cross.
    band = sum(np.exp(-0.5 * (d / (WORN_WIDTH * px_per_mm / 2)) ** 2) for d in off)
    unevenly = np.clip(0.7 + 0.3 * noise(rng, (h, w), 30), 0.2, 1.0)
    reach = CROSSING_REACH * px_per_mm
    near = sum(np.exp(-0.5 * ((xs - cx) ** 2 + (ys - cy) ** 2) / reach ** 2) for cx, cy in crossings)
    rubbed = np.clip(band * unevenly * (1 + CROSSING_WEAR * near) * WORN, 0, 0.85)
    img += (YELLOWED - img) * rubbed[..., None]
    # The crease line, broken where the noise runs low.
    line = sum(np.exp(-0.5 * (d / 0.6) ** 2) for d in off) * np.clip(noise(rng, (h, w), 12) + 0.5, 0, 1)
    img *= (1 - CREASE_LINE * np.clip(line, 0, 1))[..., None]

    def softened(part, softening):
        return ndimage.gaussian_filter(np.asarray(masks[part], np.float32) / 255, softening)

    img *= (1 - FOLD * softened("fold", FOLD_SOFTENING) - SHADOW * softened("shadow", BAND_SOFTENING))[..., None]
    img += (LIGHT * softened("light", BAND_SOFTENING))[..., None] * (1 - img)
    return (np.clip(img, 0, 1) * 255).astype(np.uint8)
