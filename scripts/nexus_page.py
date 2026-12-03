"""A project's Nexus Mods page text: the rules it is held to and the page it becomes.

    python scripts/nexus_page.py mods/UFCP ...   lists each project's problems, exit 1 on any
    python scripts/nexus_page.py --json mods/UFCP the page nexus-page.ps1 sends, with its problems
    python scripts/nexus_page.py --hook           the Write/Edit hook: checks the page file just written
"""
import json
import re
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent
SUMMARY = "assets/nexus-summary.txt"
DESCRIPTION = "assets/nexus-description.bbcode"
SUMMARY_LIMIT = 153
DESCRIPTION_LIMIT = 4000
# The description's headings in page order; a fix collection calls its list Fixes.
HEADINGS = (
    ("Features", "Fixes"),
    ("Settings and controls",),
    ("Requirements",),
    ("Installing",),
    ("Game settings",),
    ("Saves",),
    ("Compatibility",),
    ("Known issues",),
    ("For modders",),
    ("Credits",),
)
AUTHOR_NOTE = ("[quote]I make these mods on my own. If you'd like to fix or extend one, or make a new one "
               "together, message me here on Nexus or on the FarCry:Modding Discord server.[/quote]")
SPONSOR = ("[center][url=https://ko-fi.com/jbebe][img]https://raster.shields.io/badge/Support_me_on_Ko--fi-FF5E5B"
           "?style=for-the-badge&logo=kofi&logoColor=white[/img][/url] "
           "[url=https://github.com/sponsors/jbebe][img]https://raster.shields.io/badge/Sponsor_me_on_GitHub-EA4AAA"
           "?style=for-the-badge&logo=githubsponsors&logoColor=white[/img][/url][/center]")
UNSPONSORED = {"mods/legacy-plugin"}
HEADING = re.compile(r"\[size=4\]\[b\]([^\[\]]+)\[/b\]\[/size\]")
UNSEEN = re.compile(r"\[(img|youtube)\].*?\[/\1\]", re.S | re.I)
TAG = re.compile(r"\[/?(?:b|i|u|s|size|color|font|url|img|quote|spoiler|list|\*|center|left|right|code|youtube|line)"
                 r"(?:=[^\]]*)?\]", re.I)


def read(path):
    return path.read_text(encoding="utf-8-sig").replace("\r\n", "\n").strip() if path.exists() else None


def flat(text):
    return " ".join(text.split())


def summary_problems(text):
    length = len(flat(text))
    return [f"summary {length} characters, over {SUMMARY_LIMIT}"] if length > SUMMARY_LIMIT else []


def description_problems(text):
    problems = []
    length = len(flat(TAG.sub("", UNSEEN.sub("", text))))
    if length > DESCRIPTION_LIMIT:
        problems.append(f"description {length} visible characters, over {DESCRIPTION_LIMIT}")
    if not text.startswith("[size=4][b]"):
        problems.append("text before the first heading; the description starts at Features")
    if AUTHOR_NOTE.removeprefix("[quote]").split(".")[0] in text:
        problems.append("the author's note is in the file; nexus-page.ps1 adds it")
    if "ko-fi.com/jbebe" in text:
        problems.append("the sponsor badges are in the file; nexus-page.ps1 adds them")
    markup, unknown, misplaced, last = 0, [], [], -1
    for start in (m.start() for m in re.finditer(r"\[size=", text, re.I)):
        heading = HEADING.match(text, start)
        if not heading:
            markup += 1
            continue
        name = heading.group(1).strip()
        slot = next((i for i, names in enumerate(HEADINGS) if name in names), None)
        if slot is None:
            unknown.append(name)
        elif slot <= last:
            misplaced.append(name)
        else:
            last = slot
    if markup:
        problems.append(f"{markup} [size] tags outside the heading form [size=4][b]Heading[/b][/size]")
    if unknown:
        problems.append("headings not in the list: " + ", ".join(unknown))
    if misplaced:
        problems.append("headings out of order or repeated: " + ", ".join(misplaced))
    return problems


CHECKS = {SUMMARY: summary_problems, DESCRIPTION: description_problems}


def texts(directory):
    return {name: read(directory / name) for name in CHECKS}


def checked(texts):
    return [problem for name, text in texts.items() if text for problem in CHECKS[name](text)]


def problems(directory):
    return checked(texts(directory))


def page(directory):
    """The summary and description as sent: the description between the note and the source line, then the badges."""
    found = texts(REPO / directory)
    summary, description = found[SUMMARY], found[DESCRIPTION]
    if description:
        source = f"https://github.com/jbebe/farcry-sdk/tree/main/{directory}"
        description = (f"{AUTHOR_NOTE}\n\n{description}\n\n[b]Open source[/b]: every line of it is on GitHub, "
                       f"in [url={source}]farcry-sdk/{directory}[/url].")
        if directory not in UNSPONSORED:
            description += f"\n\n{SPONSOR}"
    return {"summary": flat(summary) if summary else None, "description": description,
            "problems": checked(found)}


def hook():
    event = json.loads(sys.stdin.buffer.read().decode("utf-8-sig"))
    path = Path(event.get("tool_input", {}).get("file_path", ""))
    check = CHECKS.get(f"{path.parent.name}/{path.name}")
    found = check(read(path) or "") if check else []
    if not found:
        return 0
    print(f"{path} breaks the page text rules (scripts/nexus_page.py):", *found, sep="\n- ", file=sys.stderr)
    return 2


def main(args):
    if args[:1] == ["--hook"]:
        return hook()
    if args[:1] == ["--json"]:
        print(json.dumps(page(Path(args[1]).as_posix())))
        return 0
    failed = False
    for directory in args:
        found = problems(REPO / directory)
        print(f"{directory}: " + ("; ".join(found) if found else "ok"))
        failed |= bool(found)
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
