# Wristwatch fit on each first-person arm

Written by `fit.py` from the built watch and the ten arm meshes. The watch and its strap are fitted to Warren Clyde's
left wrist: the watch's centre 30 mm from the wrist, its strap running 17 to 43 mm from it. Measured on each arm at
rest, in millimetres:

- **Axis to surface under the watch**: the distance from the forearm axis (elbow to wrist) to the arm's outermost
  surface under the watch's centre, along the dial normal.
- **Mean surface radius at the ring**: the mean distance from that axis to the outermost surface round the strap's
  ring, 72 angles at 5 places along the strap's width.
- The arm's outermost surface leaves out wristwear, a small object of the mesh lying within 60 mm of the wrist.

Rule: within 3 mm of Warren Clyde's number the one fit serves. Beyond it, the offset along the dial normal that
would seat the watch is the difference of the first number, a positive one outward. A cuff or glove buries the strap
where its edge reaches the strap's near edge.

| Arm | Axis to surface under the watch (mm) | Against Warren Clyde | Mean surface radius at the ring (mm) | Against Warren Clyde | Verdict |
|---|---|---|---|---|---|
| Andre | 25.0 | +0.0 | 32.2 | +0.0 | the one fit serves; its own wristwear ANDREHYPPOLITE.009 (167 vertices, 3 to 23 mm from the wrist) overlaps the strap along 6 of its 26 mm |
| Frank | 25.0 | +0.0 | 32.2 | +0.0 | the one fit serves; its own wristwear FRANKBILDERS.007 (304 vertices, 17 to 38 mm from the wrist) overlaps the strap along 21 of its 26 mm |
| Hakim | 25.0 | +0.0 | 32.2 | +0.0 | the one fit serves |
| Josip | 24.7 | -0.3 | 30.4 | -1.8 | the one fit serves |
| Marty | 24.9 | -0.1 | 32.0 | -0.2 | the one fit serves; the strap sinks up to 2.1 mm into the arm at -135 deg from the dial normal, on the underside (2 of 108 vertices); a cuff over the back of the wrist ends 8 mm from the wrist, up to 3.0 mm over the baseline arm, 9 mm short of the strap's near edge; a cover stands up to 3.9 mm over the skin at +115 deg, on the underside |
| Paul | 25.0 | +0.0 | 32.2 | +0.0 | the one fit serves |
| Quarbani | 24.8 | -0.2 | 32.0 | -0.2 | the one fit serves; the strap sinks up to 2.2 mm into the arm at -139 deg from the dial normal, on the underside (1 of 108 vertices); a cuff over the back of the wrist ends 8 mm from the wrist, up to 1.1 mm over the baseline arm, 9 mm short of the strap's near edge; a cover stands up to 6.1 mm over the skin at +110 deg, on the underside |
| Warren Clyde | 25.0 | +0.0 | 32.2 | +0.0 | the one fit serves |
| Xianyong | 25.0 | -0.0 | 32.2 | -0.0 | the one fit serves |
| Warren (characters) | 30.9 | +5.9 | 35.5 | +3.3 | seat the watch +5.9 mm along the dial normal; its strap ring is +3.3 mm of radius off; the strap sinks up to 8.6 mm into the arm at -140 deg from the dial normal, on the underside (44 of 108 vertices); a cover stands up to 6.5 mm over the skin at -55 deg |

## The strap in motion

Written from `clearance.py`. The strap rides the bone `L D Forearm twist U`; the skin is skinned to the hand and
the forearm's four twist bones, which take 1.0, 0.75, 0.5 and 0.25 of the hand's roll from the wrist up. Depth is how
far the skin's outermost surface lies beyond the strap's inner face along a ray from the strap's axis, in millimetres;
a negative one is a gap. Josip's and the shared arm's are measured with the watch seated as the plugin seats it, 4.8
and 3.2 mm lower. The underside is more than 90 degrees from the dial normal.

The constant poses are the rest pose and every third frame of the idles, aiming, walking, running and sprinting of a
rifle, a pistol and the machete, and of the watch hold. They size the strap: `strap.py` pushes its inner face out
by the worst depth, at most 1.5 mm. Before is the strap fitted to the rest skin, after the strap pushed out.

| Arm | Constant poses | Sinking before | Sinking after | Worst before | Worst after | Worst on the underside before | Worst on the underside after |
|---|---|---|---|---|---|---|---|
| Andre | 459 | 189 | 9 | 1.9 mm at +159 deg, walkiron_prak4@24 | 0.2 mm at +39 deg, run_semak@6 | 1.9 mm at +159 deg, walkiron_prak4@24 | -2.6 mm at +159 deg, walkiron_prak4@24 |
| Frank | 459 | 189 | 9 | 1.9 mm at +159 deg, walkiron_prak4@24 | 0.2 mm at +39 deg, run_semak@6 | 1.9 mm at +159 deg, walkiron_prak4@24 | -2.6 mm at +159 deg, walkiron_prak4@24 |
| Hakim | 459 | 336 | 0 | 1.0 mm at +140 deg, sprint_prak4@3 | -0.2 mm at +39 deg, run_semak@6 | 1.0 mm at +140 deg, sprint_prak4@3 | -3.4 mm at -158 deg, run_semak@21 |
| Josip | 459 | 350 | 345 | 1.2 mm at +39 deg, run_semak@9 | 1.2 mm at +39 deg, run_semak@9 | -0.5 mm at +101 deg, walkiron_semak@6 | -3.6 mm at +101 deg, walkiron_semak@6 |
| Marty | 459 | 459 | 0 | 3.4 mm at +138 deg, run_semak@18 | -0.0 mm at +39 deg, run_semak@6 | 3.4 mm at +138 deg, run_semak@18 | -1.1 mm at +138 deg, run_semak@18 |
| Paul | 459 | 189 | 9 | 1.9 mm at +159 deg, walkiron_prak4@24 | 0.2 mm at +39 deg, run_semak@6 | 1.9 mm at +159 deg, walkiron_prak4@24 | -2.6 mm at +159 deg, walkiron_prak4@24 |
| Quarbani | 459 | 394 | 0 | 2.8 mm at +159 deg, sprint_prak4@12 | -0.4 mm at -30 deg, sprint_hhmac@6 | 2.8 mm at +159 deg, sprint_prak4@12 | -1.7 mm at +159 deg, sprint_prak4@12 |
| Warren Clyde | 459 | 189 | 9 | 1.9 mm at +159 deg, walkiron_prak4@24 | 0.2 mm at +39 deg, run_semak@6 | 1.9 mm at +159 deg, walkiron_prak4@24 | -2.6 mm at +159 deg, walkiron_prak4@24 |
| Xianyong | 459 | 189 | 9 | 1.8 mm at +159 deg, walkiron_prak4@24 | 0.2 mm at -30 deg, run_semak@6 | 1.8 mm at +159 deg, walkiron_prak4@24 | -2.7 mm at +159 deg, walkiron_prak4@24 |
| Warren (characters) | 459 | 459 | 459 | 8.8 mm at -122 deg, run_semak@12 | 4.4 mm at -122 deg, run_semak@12 | 8.8 mm at -122 deg, run_semak@12 | 4.4 mm at -122 deg, run_semak@12 |

The extreme clips, which do not size the strap: every other first-person clip of those weapons (fidgets, reloads, jams,
draws, holsters, jumps, slides, slashes).

| Arm | Clip poses | Sinking before | Sinking after | Worst before | Worst after |
|---|---|---|---|---|---|
| Andre | 735 | 313 | 34 | 16.8 mm at -50 deg, wait_prak4@30 | 12.3 mm at -50 deg, wait_prak4@30 |
| Frank | 735 | 313 | 34 | 16.8 mm at -50 deg, wait_prak4@30 | 12.3 mm at -50 deg, wait_prak4@30 |
| Hakim | 735 | 540 | 0 | 1.8 mm at +160 deg, unjam_semak@24 | -0.2 mm at +39 deg, draw_watchbedroll@3 |
| Josip | 735 | 639 | 587 | 4.3 mm at +102 deg, draw_prak4@0 | 1.3 mm at +39 deg, holster_watch@12 |
| Marty | 735 | 727 | 18 | 16.8 mm at -50 deg, wait_prak4@30 | 12.3 mm at -50 deg, wait_prak4@30 |
| Paul | 735 | 313 | 34 | 16.8 mm at -50 deg, wait_prak4@30 | 12.3 mm at -50 deg, wait_prak4@30 |
| Quarbani | 735 | 663 | 0 | 2.6 mm at -120 deg, jamcycle_prak4@114 | -0.3 mm at -30 deg, jamcycle_prak4@123 |
| Warren Clyde | 735 | 313 | 34 | 16.8 mm at -50 deg, wait_prak4@30 | 12.3 mm at -50 deg, wait_prak4@30 |
| Xianyong | 735 | 363 | 78 | 17.3 mm at -50 deg, wait_prak4@30 | 12.8 mm at -50 deg, wait_prak4@30 |
| Warren (characters) | 735 | 735 | 735 | 19.6 mm at -48 deg, wait_prak4@24 | 19.7 mm at -48 deg, wait_prak4@27 |
