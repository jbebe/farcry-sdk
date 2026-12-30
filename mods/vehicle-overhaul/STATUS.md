# Vehicle Overhaul

Purpose: Realistic suspension physics: the car you drive handles, revs and sounds like the real vehicle it depicts, with touches to the cars' looks.
Stage: active

## Features

- [done] Suspension physics on the car you drive: no limiter, weak locking brakes, the ground's grip, soft springs - user: "feel good"
- [done] Each car tuned as the real vehicle it depicts, its own start values per car - Datsun, Liberty, Wrangler, Buggy "good"; Rover "golden", its top speed raised to 90 km/h (user 2026-11-12: "it all works")
- [done] Real centre of mass and front-axle weight per car, from the real vehicle's tip-over g - Datsun's 54% "perfect"
- [done] Solid axles on the Land Rover, ZIL-130 and Unimog, damped at the wheels, the wheels hanging and leaning with the beam
- [done] The big truck's inertia at 3.6 times the game's, so it rocks and turns slowly
- [done] A wider steering lock, at a crawl and at speed
- [done] A real engine: revs from Havok's gearbox over each car's idle and redline, a slipping clutch - user: "sounds more realistic"
- [done] Gear changes as in Far Cry 3: never with the clutch out, down in 0.1 s, a car climbing a hill holds its gear
- [done] A rev limiter at the redline, in top gear and reverse
- [done] The ZIL-130's real five-speed gearbox
- [done] An automatic gearbox (shift times 0) on the Jeep Liberty - unfelt
- [done] Cars known by their archetype's iAnimVehicleType, so mods that retune cars keep them known - 1.0.1 fixed wrong-tuning entries
- [done] Datsun 1200 engine sound, sliced from rising sweeps - user: "perfect" (7485455e)
- [done] ZIL-130 engine sound from its own V8 takes, spread up the revs - user: "it was better now!"; ZIL done for now (2026-10-17)
- [done] Unimog 406 engine sound, an idle and sweep slices - user: "good" (ca2b4e4b)
- [done] Land Rover engine sound - user: "perfect!" (49bb31c0)
- [done] Buggy engine sound - user: "good like this" (3423d93d)
- [done] Quad engine sound - user: "perfect on first try" (53651baa)
- [done] Jeep Wrangler and taxi engine sound, from a Cummins six (9a1a4884)
- [done] Jeep Liberty engine sound, from a Volvo diesel five - no listening verdict recorded (67debd02)
- [done] Recorded starts the engine fades in after as it catches
- [done] A gear-change clunk on the Datsun, ZIL-130 and Unimog - clunk at peaks: "perfect"
- [done] A recorded engine-off on the ZIL-130, Unimog and quad
- [done] Quieter tyres on the car the player drives, 7 dB down (user 2026-11-12: 7, not 10); every other car's at the game's level
- [done] Headlamps you can see: a bright lens and glare on every lit lamp - user: "the angle is good"; oval and lens tweaks unseen
- [done] Headlamps drawn through the engine with no Direct3D hooks, so they work under dgVoodoo and DLSS injectors, as Aiming and Sky Overhaul do - user 2026-11-14, without and under dgVoodoo with DLSS 5: "it works in both" #63
- [done] New muted paints for the Datsun, Land Rover, big truck and buggy - user: "flawless"
- [done] The Datsun's chrome: bumpers, door handles, rims, grille frame and badge
- [done] The big truck's grille with thirteen openings - user: "perfect!" (b4ce9584)
- [done] The big truck's radiator fan spinning with the engine - user: "perfect!" (859d1f21)
- [done] Tuning file and DevTools window, a set of values per car, with a Sounds tab
- [postponed] Chassis centre of mass baked into each car's .hkx in place of the plugin's override - user's rule 2026-10-13; user 2026-11-18: "not starting it now"
- [done] The new engine sounds only on the car the player drives, under ids of the overhaul's own; cars NPCs drive play the game's own engine, revs and tyres, also with the player a passenger - #37; the user chose the base game's sound for them over gear-following revs (a looping sawtooth) and one steady note (still cycled); 2026-11-12: "everything seem to be working"
- [scrapped] Own sound ids packed from 0x00FD0000 with no gap per car - kept as shipped, user 2026-11-13: a save keeps the ids in a car's sound slots, and 1.1.0 put 0x00FD0240 in the Zil's
- [postponed] Shooting from the windows, ported from a legacy mod - post-1.0 #11
- [postponed] Wrecks (bus, UAZ, a car) revived as drivable vehicles - the user's own work, post-1.0 #12
- [postponed] Further revamps of the existing car models, next the Datsun's grille - post-1.0 #10
- [scrapped] Third-person view and chase camera - moved to Third Person (db5067a); user: "vehicle overhaul should not have a third person view"
- [scrapped] The driver's full body at the wheel and the quad's centred steering - moved to Third Person with the view
- [scrapped] Headlights lighting the grass - moved to UFCP as a bug fix (82a964ad)
- [done] Suspension physics on every car, parked and AI-driven ones too, all of it: each car's own tuning, the real gearbox, the rev limiter, centre of mass and solid axles; the player's car alone keeps the engine revs model, the sounds and the window's readout - user 2026-11-28: "all vehicles should have custom physics", the full set picked over the car's build alone (1b), knowing the AI may slide, miss turns and roll over; retail kept before, their driving logic tuned for it; the chase's catch-up boost dropped, chasers on their real power alone - the user's pick (2026-12-01); convoys, patrols, a chase, cars nearing from far, the opening taxi to its end, a technical's gun after driving and a car dropped from 5 m, user 2026-12-01: "all verified"
- [scrapped] Far Cry 3's engine sound layout - A/B'd worse; user: "keep everything as before FC3"
- [scrapped] Engine braking sound from a down-sweep - user: "get rid of the decelerate idea"
- [scrapped] Undone-upshift memory against hill hunting - discarded by the user
- [scrapped] ZIL-130 bank from the bigtruck2 sweeps - user: "keep the original"
- [scrapped] Kickdown, throttle-dependent shift points and creep for the automatic - offered, not wanted
- [scrapped] Formant-preserved in-between engine takes - the user heard no difference
- [scrapped] Climb assist on by default, for jeeps that stall on gentle slopes from a standstill #111 - asked by two players; user 2026-12-30: "dont do it, we dont care"

## To validate

## Approvals

- played: df829cb4 2026-12-01 - the test card since 1.2.0: "1,2,3,4 all verified"
- page text: e202aad6 2026-12-01 - the off-road physics bullet on every car: "yes, the text is approved"

## Checks

- simplify: df829cb4 2026-12-01 - since vehicle-overhaul-1.2.0; the pairing table sized by the cars the overhaul changes, the free slot found where it is taken; the subscriber lists kept as the frame tick's, one record per car and the per-step scans left
- reach: df829cb4 2026-12-01 - since vehicle-overhaul-1.2.0

## Release order

- after fcse-1.5.0

## Collisions

- flashlight: deploy apart - user 2026-10-08: "flashlight is not needed, dont deploy it"; VO's input hook beside Flashlight's left with db5067a
- sky-overhaul: stacks - both hook the engine's EndScene, which FCSE chains; VO's reset seam is the engine's own Reset, not Sky's teardown
- aiming-overhaul: stacks - both hook the engine's EndScene and Reset, which FCSE chains
- 0x00422510: stacks - the engine device's EndScene, which Sky, Aiming, Vehicle and Inventory Overhaul, Third Person and DevTools hook; FCSE chains them
- 0x00422630: stacks - the engine device's Reset, which Aiming, Vehicle and Inventory Overhaul and DevTools hook; FCSE chains them
- third-person: fixed by db5067a - both hook SetDriver, the call that gives a car its driver (patterns wildcard its first 6 bytes)
