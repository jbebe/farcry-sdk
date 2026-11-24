# Dialog System

Conversations with NPCs for new missions. The NPC speaks recorded lines with lip motion and
subtitles; the player answers by picking a row from a list, Skyrim-style. A mod writes its dialogs as
Python data tables, and one command builds each into a Domino graph and a voice bank.

Writing a dialog is in [docs/docs/modding/writing-a-dialog.md](../../docs/docs/modding/writing-a-dialog.md).

## What it is made of

| Part | Where | What it does |
| --- | --- | --- |
| FCSE plugin | `src/` | the Lua functions the nodes call, the view held on the NPC, the input while the list is up, a voice bank put on the bark manager's list |
| Domino nodes | `layer/mods/domino/system/ds_*.lua` | DS Conversation, DS Say, DS Choice, DS GiveDiamonds |
| Input map | `layer/mods/config/` | `dialogsystem`: the mouse, the wheel and the left button while talking |
| List of answers | `layer/mods/ui/`, from `tools/hud_build.py` | six rows added to every `hud.mgb`, under the subtitle |
| Strings | `layer/mods/languages/` | Goodbye, in each language |
| Generator | `tools/dialog_build.py` | a mod's `dialogs/*.py` data tables into its layer: graph, bank, streams, strings |

## Building

```powershell
.\build.ps1                                          # the plugin, staged into layer\plugins\dialog-system
python tools\hud_build.py <ui\localized>             # the list's HUD fragments, from the common archive's ui\localized
python tools\dialog_build.py ..\bus-stop             # a mod's dialogs into its layer
```

The generator needs Python with numpy, ffmpeg on `PATH`, and a Release build of
`jackall-cli`.

## A mod that uses it

A mod with dialogs lists Dialog System as required. Without it, its graphs log one line and the NPC
stands there silent.
