---
name: reach
description: Use when a mod feature or fix is finalized (after /simplify), when /release-check asks for the reach row, or for /reach <mod> [since <rev>] - finds the game situations a change reaches beyond the one it was tried in, settles each, and writes the user's test card
---

# Reach

A change is tried where it was built; the game runs the same systems in many other situations
(`docs/docs/modding/what-a-change-reaches.md`). `/reach` settles every situation a change reaches
before the user plays it, so only what needs eyes reaches them.

1. **Range.** At a feature's finalize, the feature's commits: in a worktree
   `$(git merge-base main HEAD)..HEAD`, for a fix in the main tree the fix's commits. At release, the
   range the reach row of `python scripts/release_check.py <mod>` names. Given `since <rev>`,
   `<rev>..HEAD`.
2. **Review.** Start the `reach` agent (Agent tool, `subagent_type: reach`) with a brief of three lines:
   the mod's folder, the range, and its output file in the session scratchpad. Nothing else - it must
   not see your reasoning.
3. **Verify every row.** Accept `unaffected` only after reading the code that keeps the situation out.
   A `suspect` is confirmed or cleared by the code or a test, not by the agent's word.
4. **Settle each situation with one verdict:**
   - **unaffected** - the code proves it; nothing is written.
   - **fixed** - fix it now: it is finalize of agreed work. A fix that changes what the feature does
     for the user is asked first.
   - **state test** - an fc2drive test in the mod's `tests/` that reads the outcome from the game's
     state (`tools/fc2drive/README.md`, A mod's tests). A value the remote control cannot read is added
     to DevTools. Running it needs the session's live-test OK.
   - **needs eyes** - a line on the test card (step 6).
   - **the user's call** - the code does what it says, but whether that is wanted is a design
     question (a gadget that raises the gun for free): asked in the report, never put on the card.
5. **New situations** the agent found, or you did, go into the catalog page in their section, in the
   page's form, in the same commit.
6. **Test card.** Each needs-eyes situation is a line under `## To validate` in the mod's STATUS.md,
   setup first (the status skill has the form); the test range comes first. A save is one of
   fc2drive's `SAVES` or a bank save (`tmp\saves\SOURCE.txt`, fc2drive's README, The save bank). A
   place the range cannot hold gets a bank save made with `fc2drive.py bank`, under the session's
   live-test OK; one only mission progress reaches is asked from the user once and banked. Lines
   with the same setup sit together, so one load covers them. More than about 10 lines for one mod
   means turning the rest into state tests: the card has to fit one short session.
7. **Record** `- reach: <sha> <date> - since <rev>` under `## Checks` in the mod's STATUS.md, at
   `git rev-parse --short HEAD` after the fixes, replacing the earlier reach line.
8. **Report** in a few lines: the count per verdict, what was fixed, and the card's lines.
