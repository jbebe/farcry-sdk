"""Builds a mod's dialogs into its layer: one Domino graph and one voice bank per dialog, and the strings.

    python mods/dialog-system/tools/dialog_build.py mods/bus-stop

Reads <mod>/dialogs/settings.yaml and every other <mod>/dialogs/*.yaml. Owns, and rewrites on every
run, the layer's barkdata, soundbinary\\loc, domino\\user\\<mod> and oasisstrings fragments.
"""
import argparse
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path
from xml.sax.saxutils import quoteattr

sys.path.insert(0, str(Path(__file__).resolve().parent))

from dialogsystem import graph, model, voice  # noqa: E402

LANGUAGES = ["chinese", "czech", "english", "french", "german", "hungarian", "italian", "japanese", "polish",
             "russian", "spanish"]
CHOICE_SECTION = "DialogSystem"
CLI = Path("tools/JackAll/src/JackAll.Cli/bin/Release/net10.0/jackall-cli.exe")


def find_cli(start):
    """jackall-cli from this tree, or from the main tree when this one is a worktree without a build."""
    top = Path(subprocess.run(["git", "-C", str(start), "rev-parse", "--show-toplevel"], capture_output=True,
                              text=True, check=True).stdout.strip())
    common = Path(subprocess.run(["git", "-C", str(start), "rev-parse", "--path-format=absolute", "--git-common-dir"],
                                 capture_output=True, text=True, check=True).stdout.strip()).parent
    for root in (top, common):
        if (root / CLI).exists():
            return str(root / CLI)
    raise SystemExit(f"jackall-cli not found; build it with: dotnet build tools\\JackAll\\src\\JackAll.Cli -c Release")


def choice_keys(dialog):
    keys = {}

    def walk(steps):
        for step in steps:
            for choice in step.branches:
                keys.setdefault(choice.text, f"DS_{dialog.name.upper()}_{len(keys) + 1}")
                walk(choice.then)

    walk(dialog.flow)
    if dialog.goodbye_text:
        keys.setdefault(dialog.goodbye_text, f"DS_{dialog.name.upper()}_{len(keys) + 1}")
    return keys


def strings_xml(subtitles, choices):
    out = ["<oasisstrings>", '  <section name="Subtitles">']
    out += [f"    <string enum=\"{sound}\" value={quoteattr(text)} />" for sound, text in subtitles]
    out += ["  </section>", f'  <section name="{CHOICE_SECTION}">']
    out += [f"    <string enum=\"{key}\" value={quoteattr(text)} />" for text, key in choices]
    out += ["  </section>", "</oasisstrings>"]
    return "\n".join(out) + "\n"


def build(folder):
    folder = Path(folder).resolve()
    settings, dialogs = model.load(folder)
    layer = folder / "layer" / "mods"
    for owned in (layer / "scripts" / "game" / "barkdata", layer / "soundbinary" / "loc",
                  layer / "domino" / "user" / settings.mod):
        shutil.rmtree(owned, ignore_errors=True)
    cli = find_cli(folder)
    subtitles, choices = [], []
    next_sound = settings.sounds << 16
    with tempfile.TemporaryDirectory() as temp:
        for index, dialog in enumerate(dialogs):
            plan, lines = voice.plan(dialog, settings, index, next_sound)
            next_sound += len(lines) * voice.IDS_PER_LINE
            keys = choice_keys(dialog)
            work = Path(temp) / dialog.name
            work.mkdir()
            subtitles += voice.build(dialog, plan, lines, folder / "layer", work, cli)
            choices += keys.items()
            graph_path = layer / "domino" / "user" / settings.mod / f"{settings.mod}.{dialog.name}.lua"
            graph_path.parent.mkdir(parents=True, exist_ok=True)
            graph_path.write_text(graph.write(dialog, plan, keys), encoding="utf-8", newline="\n")
            print(f"{dialog.name}: bank {plan.bank} ({plan.mission}), {len(lines)} lines, "
                  f"sounds 0x{lines[0].sound:08x}-0x{lines[-1].sound + 2:08x}, graph {graph_path.relative_to(folder)}")
    text = strings_xml(subtitles, choices)
    for language in LANGUAGES:
        path = layer / "languages" / language / "oasisstrings.fragment.xml"
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text, encoding="utf-8", newline="\n")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("mod", help="the mod's folder, holding dialogs\\")
    args = parser.parse_args()
    try:
        build(args.mod)
    except model.DialogError as error:
        raise SystemExit(str(error))


if __name__ == "__main__":
    main()
