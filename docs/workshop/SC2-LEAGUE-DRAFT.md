# SC2 league encounters — implementation / test handoff

Implemented locally 2026-11-29. No website or GitHub publication in this change.

## Events
- Independent 12% roll for each mechanic once per eligible outdoor area and game.
- Placement starts after the player travels 60 subtiles from the recorded entry; every building stays at least 45 subtiles away from it. Explicit outdoor allowlist excludes Act I caves and towns. Collision probes reject narrow/blocked footprints. Placement retries up to 30 times.
- Protoss: one Nexus, two vulnerable Pylons, two Warp Gates. Pylons protect nearby gates within 24 subtiles; Nexus stays protected until all other buildings die. Pylons never protect each other.
- Zerg: 4–5 canals on a ring 32–44 subtiles around the player. Each has an independently rolled roster.
- Six wave batches over the first 30 seconds. Killing a gate/canal stops its remaining waves. All remaining event entities retire at 60 seconds without a death/loot call. Clearing all buildings also cleans up remaining wave units.
- Only Nexus/canals generate rewards. Private wave classes have no TC and no XP. Native loot hook pays once and refuses payout at/after the deadline. A native death notification retains building deaths across room unloads.
- Reward total = 8 + floor(clamp(area or Trial monster level, 1, 120) / 10) orbs. Nydus distributes exactly this total across 4/5 canals. Tier weights: levels 1–35 = 80/15/4/1; 36–65 = 65/25/8/2; 66+ = 50/32/15/3. Existing league tier weights reused.
- Rare League trial cards now choose one of five mechanics; SC2 events have the same deadline. A timed-out event pays no remaining building reward; the Trial advances after cleanup. Failure to find any safe placement ends the run without event loot.

## Balance
Reference extracted directly from installed StarCraft II CASC `unitdata.xml` (Liberty, Swarm, Void and multiplayer/balance overrides), archived in `build/sc2_ground/sc2-unit-reference.json`.
Reference life/shields: Zergling 35; Zealot 100+50; Ultralisk 500; Archon 10+350; Adept 70+70; Queen 175; High Templar 40+40.
D2R translation is intentionally approximate, not an SC2 combat simulator. Zealot effective life including the existing 25% Protoss shield is four Zerglings. Ultralisk effective life is slightly above Archon including shield; both exceed Adept substantially. Spellcaster basic attacks are reduced; existing heal/storm/poison/shield mechanics remain their primary contribution. Existing SC2 class logic recognizes private aliases. Colossus remains excluded; Locust remains summon-only.

## Orbs
T1/T2/T3/T4: 1/4/9/16, +2/+4/+6/+10 required levels, cap 120; all additive.
Protoss: weapon min+max damage, T4 +5% crushing blow; armor/shield flat physical reduction, T4 +10 magic reduction; jewelry aura effect, T4 +5% aura mana efficiency.
Zerg: weapon enemy fire/cold/lightning/poison pierce, T4 +5% universal spell damage; armor/shield Replenish Life 10/40/90/160, T4 +25% mana regeneration; jewelry attack/cast/run/block/recovery speed, T4 +1% chance to avoid incoming hit damage.
Compound native properties stay within five Cube modifier slots. Stat 255 was unused and is now saved `ws_orb_avoid_damage`; existing saved stat widths unchanged. Avoidance is a hit roll, not immunity to ground/periodic damage ticks that bypass hit resolution.

## Buildings and reproducibility
`SC2_IMPORT_CONFIG=src/workshop/model_import/building-config.json` selects the building set for ground_extract/import/build/validate without changing the established ground roster. Import each model via Blender/m3studio, export, build native model/rig/animations/textures, validate poses, then merge private model/cache records with `sc2_leagues/models.py`.
Warpgate uses the Gateway model's `Stand Superior` clip. Pylon/Nexus crystal ALPHAB meshes are explicitly included in the solid native mesh. Preview: `build/sc2_ground/building-preview.png`. No fabricated in-game verification: actual spawn/targeting/appearance still needs the user's game test.

## Validation
`build/sc2_ground/check-events.cmd`: protection graph, loot conservation, roster/outdoor/12% simulation, native loot adapter, expiry boundary, double-payout prevention, orb costs/caps, avoidance/spell effects, existing Trial regression and UI build.
`build/sc2_ground/compile.cmd`: existing SC2 ability/corpse tests and combat DLL build.
`python src/workshop/sc2_leagues/verify.py <root>`: exact data and model dependencies in both difficulty table sets.

## Temporary area tests
Blood Moor (2): guaranteed Zerg Nydus event. Cold Plains (3): guaranteed Protoss base. One event per area per new game; still requires travel away from entry and a clear placement footprint. Test areas keep retrying until safe placement succeeds. Ordinary spawn pools restored from the pre-SC2-import backup, including NumMon, mon, nmon and umon slots for both table sets. Disable SC2League::TestAreas after testing to restore the independent 12% rolls.
