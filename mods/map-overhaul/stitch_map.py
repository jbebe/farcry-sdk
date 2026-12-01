# Stitches a campaign world's 25 area maps, one per level cell, into work/<world>-map.png: 5120 px a side at
# 1 m per pixel, row a (the highest Y) at the top and column 1 (the lowest X) at the left.
import argparse
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

from PIL import Image

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[1]
sys.path.insert(0, str(REPO / "scripts"))
from modstatus import MAIN_TREE  # noqa: E402

TILE = 1024


def run(cli, *args):
    result = subprocess.run([cli, *args], capture_output=True, text=True)
    if result.returncode != 0:
        sys.exit(f"jackall-cli {' '.join(args[:2])} failed:\n{result.stdout}{result.stderr}")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--source", default=str(MAIN_TREE / "tmp/gamefiles/worlds/worlds"),
                        help="an extracted worlds.fat")
    parser.add_argument("--cli", default=str(REPO / "tools/JackAll/src/JackAll.Cli/bin/Release/net10.0/jackall-cli.exe"))
    parser.add_argument("--world", choices=("world1", "world2"), default="world1")
    args = parser.parse_args()
    prefix = f"w{args.world[-1]}_"

    with tempfile.TemporaryDirectory() as work:
        work = Path(work)
        full = Image.new("RGB", (5 * TILE, 5 * TILE))
        for r, row in enumerate("abcde"):
            for c in range(5):
                # Copied out first: extracting writes the picture beside the file.
                xbt = work / f"{row}{c + 1}.xbt"
                shutil.copy(Path(args.source) / "levels" / f"{prefix}{row}_{c + 1}" / "mapcompass_mip0.xbt", xbt)
                run(args.cli, "xbt", "extract", str(xbt))
                with Image.open(xbt.with_suffix(".dds")) as tile:
                    full.paste(tile.convert("RGB"), (c * TILE, r * TILE))

    out = HERE / "work" / f"{args.world}-map.png"
    out.parent.mkdir(exist_ok=True)
    full.save(out, optimize=True)
    print(f"Wrote {out}")


if __name__ == "__main__":
    main()
