"""Check every FCSE::Pattern in an FCSE plugin's sources against the shipped Dunia.dll builds.

A pattern is the only thing standing between a feature and the wrong bytes, and both ways it can be
wrong are silent. Matching in two places resolves to nothing at runtime, because FCSE reports
ambiguity as absence - the feature quietly does not apply. Matching nowhere on either build means it
was mistyped or the code moved, and again nothing happens and nothing is obviously broken. Neither
shows up in a build, and in a game both look exactly like "that fix does not work on my machine".

So the rule enforced here is: at least one build must match exactly once, and no build may match
more than once. A pattern deliberately present in only one build - UFCP's predecessor-tapes gate is
a privileges call on Steam and a registry read on GOG - passes on one and scores zero on the other,
which is correct rather than a failure.

Patterns are parsed out of the .cpp files rather than listed here, so this checks what is actually
compiled into the DLL and cannot drift away from it. Every plugin's patterns are checked the same
way against the same two builds, which is why this lives in scripts/ rather than in either plugin.

    python ..\\..\\scripts\\verify_patterns.py                   # from mods/UFCP or mods/DevTools
    python scripts\\verify_patterns.py mods\\UFCP\\src
    python scripts\\verify_patterns.py --uplay <Dunia.dll> --retail <Dunia.dll>

The patterns in tools/FCSE/include/dunia/*.h are checked too, on every run.

Needs pefile. Run it after adding or editing a pattern, and after any game update.
"""
import argparse
import glob
import os
import re
import sys
from pathlib import Path

import pefile

from modstatus import MAIN_TREE

DEFAULT_UPLAY = r"C:\Program Files (x86)\Steam\steamapps\common\Far Cry 2\bin\Dunia.dll"
DEFAULT_RETAIL = str(MAIN_TREE / "tmp" / "compare-dlls" / "dlls" / "1.03.gog.Dunia.dll")
# The patterns in the shared Dunia headers are checked on every run, whichever plugin's tree is scanned.
DUNIA_HEADERS = str(Path(__file__).resolve().parent.parent / "tools" / "FCSE" / "include" / "dunia")

# FCSE::Pattern("aa bb" "cc dd") - adjacent string literals are concatenated by the compiler, and a
# long pattern is usually wrapped across two of them, so every quoted chunk in the call is joined.
PATTERN_CALL = re.compile(r"FCSE::Pattern\(\s*((?:\"[^\"]*\"\s*)+)\)", re.S)


def text_section(path):
    """The executable section's RVA and bytes - the only place FCSE's own scanner looks."""
    pe = pefile.PE(path, fast_load=True)
    text = next(s for s in pe.sections if s.Name.rstrip(b"\x00") == b".text")
    return text.VirtualAddress, text.get_data()


def code_section(path):
    return text_section(path)[1]


def to_regex(pattern):
    return b"".join(b"." if token == "??" else re.escape(bytes([int(token, 16)]))
                    for token in pattern.split())


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--uplay", default=DEFAULT_UPLAY, help="Steam/Ubisoft Connect Dunia.dll")
    parser.add_argument("--retail", default=DEFAULT_RETAIL, help="GOG/retail Dunia.dll")
    parser.add_argument("source", nargs="?", default="src",
                        help="plugin source tree to scan, defaulting to src\\ in the current "
                             "directory - so a plugin runs this from its own folder")
    args = parser.parse_args()

    builds = {}
    for name, path in (("uplay", args.uplay), ("retail", args.retail)):
        if not os.path.exists(path):
            print(f"error: no {name} Dunia.dll at {path}")
            return 2
        builds[name] = code_section(path)

    if not os.path.isdir(args.source):
        print(f"error: no source tree at {os.path.abspath(args.source)}")
        return 2

    failures = 0
    checked = 0

    sources = [(path, os.path.basename(path))
               for path in sorted(glob.glob(os.path.join(args.source, "**", "*.cpp"), recursive=True))]
    sources += [(path, "dunia/" + os.path.basename(path))
                for path in sorted(glob.glob(os.path.join(DUNIA_HEADERS, "*.h")))]

    for path, label in sources:
        with open(path, encoding="ascii") as handle:
            source = handle.read()
        for call in PATTERN_CALL.finditer(source):
            pattern = "".join(re.findall(r"\"([^\"]*)\"", call.group(1)))
            regex = to_regex(pattern)
            counts = {name: len(re.findall(regex, code, re.DOTALL))
                      for name, code in builds.items()}

            ok = max(counts.values()) == 1 and all(count <= 1 for count in counts.values())
            checked += 1
            failures += 0 if ok else 1
            print(f"{'ok  ' if ok else 'FAIL'}  {label:<20} "
                  f"{len(pattern.split()):>2} bytes  "
                  + "  ".join(f"{name}={count}" for name, count in counts.items()))
            print(f"        {pattern}")

    if failures:
        print(f"\n{failures} of {checked} patterns would resolve wrongly or not at all")
        return 1
    print(f"\nall {checked} patterns resolve unambiguously")
    return 0


if __name__ == "__main__":
    sys.exit(main())
