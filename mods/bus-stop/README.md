# Bus Stop

A ticket seller at Pala's bus station. Walk up, press Use, and he asks where you are headed; pick
one of the four corner stops and he gives you a diamond (the ride itself comes later). "I changed my
mind" ends the talk.

**Requires [Dialog System](../dialog-system/README.md).**

## Files

| Path | What it is |
| --- | --- |
| `assets/` | the seller's three recorded lines |
| `dialogs/` | the dialog as a Python data table, and the mod's sound id prefix and voice bank mission |
| `layer/mods/levels/w1_c_3/.../worldsector3000.data.fcb/` | the seller and the host that starts his graph |
| `layer/mods/domino`, `scripts`, `soundbinary`, `languages` | built by Dialog System's generator; do not edit |

## Building

```powershell
python ..\dialog-system\tools\dialog_build.py .
```
