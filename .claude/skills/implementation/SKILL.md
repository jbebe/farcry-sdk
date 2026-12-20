---
name: implementation
description: Use when the user asks to implement, add, alter, extend, refactor, or fix something in this repo
---

When the user has said to build, implement or create a feature and the session is not in a worktree
yet, bind one first with `/worktree`. A small fix in the main tree needs none.

## Comment rules

Applies to every language and every file. No exceptions per-language.

**Placement**

- A comment goes on its own line, directly above what it describes - never on the same line as an
  expression.
- Attach it to the thing itself: a class comment sits on the class, not above the enclosing
  namespace.
- Never comment a namespace.
- Never close a scope with a comment (`} // namespace FCSE`, `#endif // GUARD`).

**Length**

- 1 line is the norm, 2-3 lines rare, 4-5 lines extra rare. 6+ lines means it is over-written: cut
  it, or move the knowledge to the docs.
- Comments in header files may run longer than in implementation files, but stay concise and
  relevant.

**Content**

- State what the thing is, then stop. Cut rationale, history, decompile provenance, and surveys of
  who calls it.
- Self-documenting code gets no comment. `Register(void* fn, const char* name)` needs none.
- Spend more length only when the code is genuinely complex, or looks simple but does something
  surprisingly different.
- Knowledge about the code belongs in a comment. Knowledge about how Dunia.dll behaves belongs in
  `docs/docs/engine-internals/`.

## Bias to subtraction

Writing more is the easy failure. Noticing what could be shared, collapsed, or deleted is the hard
one, so spend the effort there.

- Search for an existing implementation before writing a new one. Duplicated logic is the default
  failure mode, not a rare one.
- Prefer changing a call site over adding a parameter, and a parameter over a new function.
- A change that only adds lines is suspect. Say what it made redundant - or say that nothing did,
  and why.
- When the change is complete, run `/simplify` and apply what it finds. The pass that wrote the
  code is anchored on it, so the review needs a different objective than the one that produced it.
- Then, for a change to a mod, run `/reach` over it: the situations it reaches beyond the one it was
  tried in, each settled before the user plays it.

## Size

- Keep both the game's loaded size and the mod's download small. A changed game file replaces the
  stock one at its own path, not a copy shipped beside it that the game loads as well.

## Features and commits

Each mod's `STATUS.md` holds its feature list; the format is in `.claude/skills/status/SKILL.md`.

- When a new feature or idea comes up during work, add it to that mod's feature list as `new` before
  continuing, and tell the user in one line. A commit that finishes or changes a feature updates its
  STATUS.md line in the same commit.
- A fix for a bug that broke in a situation `docs/docs/modding/what-a-change-reaches.md` lacks adds
  that situation to it in the same commit.
- Before every commit, run `python scripts/affected_mods.py <the paths being committed>` (PowerShell
  tool). Add a line under `## [Unreleased]` in the CHANGELOG.md of every mod it lists as affected,
  creating the section, or the file, where it is missing. A mod listed only as running on the
  change gets a line only if it now needs the new version, and a change that leaves what a mod ships
  untouched - a moved build input, a renamed local path - gets none: say so when committing. For every collision it finds with no
  decision, ask the user - deploy apart, or fixed by what - and record the answer under
  `## Collisions` in both mods' STATUS.md files.

## Logging

- A plugin logs errors and warnings only: a part that found no site, a call the engine refused, a
  file it could not read. A log of what went right - a feature on, an event, a value, a pointer - is
  for debugging only: temporary, and gone before the work is committed as done.

## Hooking Dunia.dll

- The GhidraMCP server (`ghidra` in `.mcp.json`) is running at all times, with `Dunia.dll` (the
  Steam build) and the symbolized `FarCry2_server` open. Read engine code through it, decompiling and
  following xrefs, never by disassembling the DLL with dumpbin or a script. `check_connection` or
  `list_open_programs` shows it; `list_instances` comes back empty while it is connected.

- Before binding anything in `Dunia.dll`, look in `tools/FCSE/include/dunia/`. A binding another
  plugin already has moves there instead of being copied; the folder's rules are in
  `tools/FCSE/include/README.md`, Dunia bindings.

- Before declaring a detour's signature, find the function's `RET n` and make the detour pop exactly
  n bytes. Ghidra drops stack arguments a function never reads, and a wrong pop drifts the stack
  every frame until the game drops to desktop with nothing in the crash log.
- Before a mid-hook reads a stack argument away from the entry, list every `[esp+X]` write between
  the entry and the hook site, converted to entry-relative offsets: MSVC reuses an argument's slot
  once the argument lives in a register. A pointer-looking `0x42xxxxxx` is a float in a reused slot.
- When a hook crashes, read `bin\fcse.log` first: it logs the faulting module, offset and registers.
  `dumpbin /disasm` of the plugin maps the offset to the instruction.

## Tests

- Ground truth is retail files only. Community samples (`tools/misc/format-samples/`, files from
  Discord) may be modded or from another Dunia game: never pin a test or validate a parser on them.
- A heuristic that removes things from view (filtering, collapsing, culling, dedup) is run over the
  whole retail corpus before it ships, printing per-object before and after counts. At least one
  test uses the shape that dominates the data, not a synthetic one.
- A format test reads 2, at most 3, deliberately chosen special-case files, named one per row.
  Never loop over every file of a type: a sweep only grows, and the suite must stay under a minute.
- JackAll tests read retail files from `src/JackAll.Tests/Fixtures/<Format>/` (gitignored, via
  `Fixture.Locate`). Never from `tmp/`, never by enumerating a directory of game files.
- A new edge case is a new fixture file copied out of `tmp/` plus a new row. Copying out is the only
  thing a test change does to `tmp/`.
- A fixture comes from the Steam install, and `jackall-cli fixtures record` writes its line in
  `Fixtures/manifest.tsv` (JackAll's README, Building). `tmp/gamefiles` may hold GOG's copy of a patch
  file, and record refuses a file the Steam install does not have.
