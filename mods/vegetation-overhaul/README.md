# Vegetation Overhaul

Vegetation that looks real, grass first, then bushes and trees, at about the frame rate the game has
and with fire burning it as before. Nothing is built yet; the research is in `research/`.

| Report | What it holds |
|---|---|
| [fc3-realtree-simulation.md](research/fc3-realtree-simulation.md) | Far Cry 3's RealTree step read in `FC3.dll` against Far Cry 2's: its force law and per-tree wind, what it shares with Far Cry 2, and what bringing each part over would take |
| [fc3-vegetation-tech.md](research/fc3-vegetation-tech.md) | Far Cry 3's vegetation as a whole: RealTree for trees, grass wind in the vertex shader, fire on trees and grass, LOD |
| [fc3-vegetation-assets.md](research/fc3-vegetation-assets.md) | Far Cry 3's vegetation files: its `.rtx` revision, the `.xbg` plants and grass, what converts, the species |
| [fc2-grass.md](research/fc2-grass.md) | Far Cry 2's grass today: every tuft mesh, density, LODs and draw distance, the grass vertex shader's wind and turn against Far Cry 3's, cost, displacement and burning |
| [fc2-grass-render.md](research/fc2-grass-render.md) | every pass and shader object that draws grass, how Sky Overhaul swaps the grass shader, free constants and the feet position, the instance record, the vehicle bend, burning |
| [fc2-grass-authoring.md](research/fc2-grass-authoring.md) | the grass `.xbg` exactly, the round trip through JackAll, a generated blade patch built and read back, limits, the texture, shipping in a layer |
| [fc2-fire-contract.md](research/fc2-fire-contract.md) | what fire needs from a tree, bush or grass in Far Cry 2, its vegetation today, and authoring `.rtx` |

The reports read the binaries and data; nothing in them was seen in game, and each claim is marked
with how it is known. The extracted and decoded game files they cite are in the main tree's
`tmp/derived/` (`fc3-vegetation`, `fc3-shaders`, `fc3-vegetation-config`, `vegetation`, `fc2-grass`, `fc2-grass-authoring`), each with
its `SOURCE.txt`. The design log is [Vegetation](../../docs/docs/design/vegetation.md).
