# Native D2R model import: verified Ultralisk workflow

Verified by the user on 2026-11-28 in the isolated UltraliskTest mod: correct walking direction, frontal attack, simultaneous claw attack. Workshop integration is installed for the user's next in-game test.

## Entry points and retained files

- `src/workshop/model_import/ultralisk/`: retained copies of import_sc2.py, export_sc2.py, build_d2r.py, attack_pose.py, validate.py.
- `src/workshop/model_import/integrate_ultralisk.py`: merges the validated overlay into the repository, build/workshop-clusters and installed ReimaginedWorkshop, with backups. It does not replace shared tables with vanilla files.
- `src/workshop/model_import/ultralisk-assets.json`: deployment manifest, included by scripts/Deploy-Workshop.py.
- `build/ultralisk/`: local working directory containing source M3/textures, ultralisk.blend, mesh NPZ, rig JSON, extracted ThornHulk donor, tools and the ready overlay. This ignored directory must be retained locally. The script copies in src are a durable recipe; run them from build/ultralisk (copy there first), because their relative dependencies live there. export_sc2.py currently has this directory explicitly configured.
- `docs/workshop/MODEL-IMPORT.md`: this record. Start here for future model imports.

## Toolchain and source

Source: existing local `B:/StarCraft II` CASC installation, `assets/units/zerg/ultralisk/ultralisk.m3` and ultralisk_diffuse/normal/specular/emissive.dds. D2R donor: ThornHulk1 from local D2R 3.4 build 95032.

Local tooling under build/ultralisk/tools: d2rAI-toolkit (Nugwa628), built CascLib DLL, Blender 3.6.23, m3studio (headless GPU draw disabled), and Python packages. Use C:/Python312/python.exe outside Blender. Use the local Pillow 13 installation; older Pillow silently emitted uncompressed data under a BC3 tag.

Reproduction order:

1. Extract the source model/textures and donor files with CASC. Preserve source assets separately from generated assets.
2. Run Blender headless with import_sc2.py, then export_sc2.py. The latter writes mesh NPZ and rig JSON with bind matrices and local animated bone transforms.
3. Run Python build_d2r.py and validate.py in the working directory.
4. Use the isolated deploy_test.py only for UltraliskTest. NEVER use its vanilla tables/caches for Workshop.
5. Test visibility, movement in several directions, facing, attacks, hits, death and a second spawn in the isolated mod. User confirmed the final root/claw changes.
6. Run integrate_ultralisk.py to merge into Workshop. Retain and verify all pre-existing model-cache records, texture entries, monster IDs and localization entries.
7. Fully restart D2R through Play Workshop.cmd; test in a new game. No automatic publishing.

## Coordinate and animation rules (critical)

- Export transforms from Blender Z-up to D2R Y-up with C=((12,0,0,0),(0,0,12,0),(0,-12,0,0),(0,0,0,1)); use C * world * inverse(C) for bones. Final build translation/vertex scale is 5/12. Apply the same conversion to bind matrices, geometry and animation.
- The SC2 root Dummy09 contains -90 degrees of yaw. D2R controls the top root for facing. Keeping Dummy09 as the top bone made walking AND attacking sideways. Add an identity bone named root above the entire original rig, increment mesh bone indices and parent indices, and add identity tracks in every animation. Do not bake an arbitrary second turn into the mesh. This fixed the direction in game.
- 72 original SC2 bones + 1 neutral root = 73 bones. Preserve inverse bind matrices and identical hierarchy across model, skeleton and clips.
- Animation TrackGroup Name must match Model Name: root. A mismatch caused a native null-pointer crash. Skeleton/model references must agree.
- Use native Granny float curves, Format 1 / DaK32fC32f, degree 1. Sort tracks and animations by name. Keep quaternion signs continuous. Sample at 30 fps.
- Export original Stand, Walk, Attack, Attack 01 and Death at the animation-group frame ranges, resetting channels absent from each action to imported defaults.
- Original Attack primarily strikes right; Attack 01 primarily strikes left. For the requested simultaneous strike, attack_pose.py takes Attack's torso/right tracks and replaces the complete Bone_Shoulder_L and Bone_ArmLow_L subtrees with Attack 01's local tracks at the same time. Both attack1 and attack2 use this combination. Smaller claws are included. User confirmed appearance.
- Donor ThornHulk state machine/AI, sound and classic animation timing remain. Strip donor timelines/IK/FX that assume donor bones. The modern model is new; Classic mode still has the TH placeholder. No SC2 special abilities or SC2 sound conversion yet.

## Model and texture registration

- Model: native skinned Granny .model, own embedded skeleton, mesh format 4, render layer 1, model type 256. Write torso_lod0.model and register the virtual torso.model path.
- model_lod_desc.bin is essential. Without a new entry, the engine may load without drawing. Use exact new bounds, mesh count, bone bindings and vertex format. Merge using add_own into the CURRENT Workshop cache, never replace with the stock donor cache. Also add model_lod_desc.json entry with lods=2 (LOD0 bit mask, not two LOD files).
- Merge four new texture entries into texture_desc_cache.json, preserving all others.
- Albedo: BC3 sRGB format 62, alpha 255. Normal: BC3 linear format 61. SC2 normal X is in alpha, Y is green; converted channels are (255, 255-G, 0, A). Ordinary RGB normal interpretation was wrong.
- ORM currently flat (255,170,0,255); mask (0,0,0,255). Validate every mip byte size: ceil(width/4)*ceil(height/4)*16. The earlier wrong compression produced a rainbow grid.

## Current Workshop test placement

Own monster ID ultralisk_test, appended after existing IDs (currently hcIdx 1780), cloned from Workshop thornhulk1 with its existing AI/MonStatsEx/Code. Name key UltraliskTest, unique localization ID 61815 (check ALL string JSON files when allocating IDs, not only monsters.json).

In both normal and base levels.txt, Blood Moor (Id 2) mon1/nmon1/umon1 replace zombie1 with ultralisk_test. Other area entries, Fallen/Quill Rat slots and density remain unchanged. Installed densities differ from repository values due to launcher configuration; preserve those per-root differences. Normal HP/damage values are temporary test values. To remove the spawn test later, restore just those three Blood Moor slots to zombie1; keep asset registration for other placements.

The active mod uses the normal D2RLoader, plugins and ReimaginedWorkshop-v2 save path. No modinfo or save changes. No new executable/plugin required.

Backups: archive/local/backups/ultralisk-integration/<timestamp>/{repo,build,installed}, with changed-files.json. Newly added files are listed but have no previous copy. Do not replace current tables wholesale when undoing a test after subsequent changes.

## Validation checklist for each new model

- Native parsed skeletal poses match expected exported matrices; finite skinned vertices and plausible bounds.
- All attack slots and frames tested against intended animation; all intended limbs have nonzero movement.
- Identity top root and preserved original orientation below it.
- Every cache entry added; prior model records and texture registrations unchanged.
- New monstats index unique and stable; no shifts of existing rows. Localization ID unique across all string tables.
- Installed asset hashes match generated assets; shared table changes are scoped to intended rows/columns.
- In-game facing, targetability, attack, damage/death, reload and multiple spawns. Do not claim visual verification based only on matrix checks.


## Four-species batch: Zergling, Baneling, Hydralisk, Roach (2026-11-28)

Implemented locally in Workshop; in-game verification is delegated to the user. Native pose/texture validation and a rendered preview passed. Original Ultralisk assets are preserved. The current Blood Moor test pool now contains all five imported species (NumMon=5, mon/nmon/umon slots 1..5); this supersedes the earlier single-slot zombie substitution above. Density and all other areas are preserved.

Persistent scripts in src/workshop/model_import:

- zerg_extract.py: deterministic base Liberty assets from local SC2 CASC, main/death M3 and diffuse/normal/specular/emissive DDS. Source paths are in build/zerg/extracted.json.
- zerg_import.py: Blender import, per-species .blend and bone/animation inventory. Accepts species or species+death after --.
- zerg_export.py: exports main skinned mesh, local bone curves, source clips and death handling into build/zerg/<species>/{mesh.npz,rig.json}.
- zerg_build.py: Python builder with species argument; emits independent native model, skeleton, 16 animation slots, unit/state-machine JSON and four textures. Reuses the verified neutral-root and BC3 conversion. Its species identifier must remain separate from the unit-definition JSON variable (an earlier variable collision was fixed).
- zerg_validate.py: checks parsed native poses against exports, finite deformation/bounds, identity root and compressed mip sizes. Writes build/zerg/validation.json and posed preview geometry.
- zerg_preview.py: renders exported native poses with source diffuse textures; output build/zerg/zerg-preview.png. This is a conversion preview, not an in-game screenshot.
- integrate_zerg.py: backs up and merges all four into repo, local build and installed Workshop; preserves existing shared cache records and local density settings. Adds unique global localization IDs and stable appended monster rows. zerg-assets.json is included by Deploy-Workshop.py.

Run extract once; for each species run Blender import for both <species> and <species>death, then Blender export for <species>, then Python zerg_build.py <species>. Run zerg_validate.py before integrate_zerg.py. All Blender commands use the retained Blender 3.6.23 under build/ultralisk/tools. Do not publish automatically.

Test behavior:

| Species | Native skeleton | D2R behavior | Source/limitations |
| --- | --- | --- | --- |
| Zergling | 44 SC2 + identity root | fast ThornHulk melee AI | original Stand/Walk/Attack/Attack 01, death retargeted from matching SC2 death bones |
| Baneling | 45 SC2 + identity root | SuicideMinion AI | original Stand/Walk; own burst/shrink death/attack transition; native D2R explosion effects, not SC2 particles |
| Hydralisk | 45 SC2 + identity root | QuillRat AI, spike1 ranged missile | original Stand/Walk/Attack/Attack 01; own collapse death; separate SC2 projectile mesh omitted because D2R emits missiles |
| Roach | 44 SC2 + identity root | QuillRat AI with goospit1 missile | original Stand/Walk/Attack, death retargeted from matching SC2 death bones |

The Hydralisk and Baneling death M3 files use entirely different fragment skeletons, so they cannot be copied onto the living rig. Zergling/Roach retain compatible deformation bones: retarget death world transforms by source inverse-bind delta onto the living bind. Missing helper bones follow their living parent bind. Never blindly substitute a death skeleton into the living mesh.

No burrowing gameplay, SC2 projectile models, SC2 sound or original SC2 fragment effects yet. Balance values are provisional for this local test. Rendering, facing in multiple directions, missile launch points, suicide behavior and native AI compatibility still need the user's in-game check in a new game after fully restarting D2R.

Integration backups: archive/local/backups/zerg-integration/20261128-210954, per species and destination. Shared files are backed up at each incremental merge; the zergling backup is the pre-batch state. No website/GitHub publication performed.

## Regular SC2 ground roster (2026-11-28)

Scope: regular multiplayer ground units, no workers, Changeling, Larva, Broodling or air units. The previously approved five models are preserved. New sources and repeatable tools are in `src/workshop/model_import/ground-*.json`, `ground_*.py`, and `integrate_ground.py`; native behavior is in `src/workshop/sc2_ground`.

Test locations: Blood Moor contains the five existing Zerg plus Queen, Ravager, Lurker, Infestor and Swarm Host. Cold Plains contains Zealot, Adept, Stalker, Sentry, High Templar, Dark Templar, Archon, Immortal, Colossus and Disruptor. Locust is only created by Swarm Host, never in any area pool. Normal/Nightmare/Hell test pools are populated. This is local testing, not a published release.

| Unit | Implemented D2R adaptation |
| --- | --- |
| Queen | Transfusion heals a nearby living wounded ally |
| Ravager | Telegraph, then delayed corrosive area hit |
| Lurker | Burrows before attacking; rooted while buried; linear physical spikes |
| Infestor | Fungal area slow and periodic poison damage |
| Swarm Host | Burrows, then summons two ground Locusts per cycle, maximum four living |
| Locust | Ranged attack; 12-second lifetime; removed when host dies; no XP/treasure |
| Zealot | Temporary charge movement boost |
| Adept | Shade marker followed by delayed relocation |
| Stalker | Blink to create distance |
| Sentry | Temporary guardian field reduces nearby allies' incoming damage |
| High Templar | Delayed, four-pulse lightning Psi Storm |
| Dark Templar | Periodic cloak, revealed by attack |
| Archon | Lightning splash |
| Immortal | Temporary absorption barrier |
| Colossus | Linear fire sweep |
| Disruptor | Telegraph followed by delayed magic nova |

Protoss additionally have a finite regenerating shield pool, initially 25% of max life; regeneration starts seven seconds after damage. Abilities use existing D2R native effects and damage paths, not SC2 particle systems, energy economics, or exact competitive balance. Transfusion does not resurrect corpses. The normal actor class remains stable while burrow states select private alternate graphics classes.

Pipeline additions: per-mesh material atlas, up to four skin weights, identity root, prefixed source bones. Standard opaque body meshes plus selected blade/core geometry are retained; SC2 distortion/particle planes are excluded. Missing source death animations use procedural collapse. Dark Templar has a source attachment hardpoint with sentinel translations around 1e9: reset only that unweighted leaf to identity; weighted bones and ancestors must never be sanitized this way. Main and burrowed exports share stable ID allocation in `sc2_ground/data.json`.

Run `ground_extract.py`, Blender `ground_import.py`/`ground_export.py`, Python `ground_build.py <species>` (also `swarmhost --burrowed` and `lurker --burrowed`), then `ground_validate.py`. Stage via `integrate_ground.py`; only use `--install` after model validation, rules/runtime tests and plugin build. Rebuild the combat plugin because `aura_features.h` now calls SC2Ground Tick/Incoming. The normal `Play Workshop.cmd` remains the launcher. User performs final in-game behavior testing.


### SC2 ground attack visuals (2026-11-28)

Build `src/workshop/sc2_ground/fx_build.py`, then run `fx_install.py` after `model_import/integrate_ground.py`. The ground integrator regenerates actor definitions; the FX installer must run last to restore the Sentry core, Archon halo and persistent burrow holes. Run both installers with `--install` in the same order for the installed mod. Deploy-Workshop includes `fx-deploy-assets.json`.

Native static GR2 meshes use the Fanaticism disk donor vertex schema and private LOD records. The Disruptor echo bakes the verified neutral skin, then uses orange alpha-blended particles. PopcornFX renderer 0 is retained; CBVM spawn/evolve scripts set scale, orientation, colour and effect-local position. Disable inherited aura stencil and soft particles. Both base and blend contributions must be 1 for the inherited multiply blend operation; zero blend contribution makes the entire effect invisible. Preview roots point at the **data directory**, not the repository root. Standalone additive previews require `Post.bare_alpha=True` to retain additive RGB when exporting transparent PNGs.

Private missiles provide Lurker bone spikes, Colossus thermal segments, plasma/phase/acid shots and a moving Disruptor echo. Ravager bile is visual-only; impact damage is applied once by runtime. Infestor uses the native green poison smoke effect. High Templar creates a cloud and recurring lightning strikes for 100 game frames (4 seconds), with four damage pulses and a 200-frame cooldown (8 seconds). The Sentry shield overlay follows its actor for 100 frames. Burrow holes persist on the alternate buried actor definitions.

Colossus source clip `Walk` has no meaningful bone motion. Use `Walk A`; exported poses are checked against the Blender source rig. Attack tests verify projectile origin/target/travel time, effect IDs, storm lifetime/cooldown/pulses and poison cloud duration. Model validation and existing aura/monster/Trial regression tests pass. Final appearance, attachment placement and pacing still require the user's in-game test.


### SC2 visibility and combat follow-up (2026-11-28)

The user reported that external renders did not match in-game visibility. Do not treat simulator/preview success as in-game validation. Private missile/state names now use `workshop_sc_` (no digits); D2R uses digit-separated HD registry keys (for example `spike1` -> `spike_1`). Compatibility aliases also cover `sc_2_`. SC2 actor roots now explicitly preload their missile and overlay definitions. Disable inherited particle ModelInstanceTracking when no native tracked model instance exists. Sentry/Archon ambient glows and the shield use unchanged native emitter programs, preserving their engine lifecycle. Model/particle preview-only success does not prove runtime visibility.

Queen and Locust use native needles, Roach uses native poison spit, Ravager uses a slow native fireball with runtime fire impact; Hydralisk needles have a 2.5x model scale. Infestor uses Poison Explosion cloud rendering (client function 4), with an 8-second ability cooldown. Server-created visual missiles disable automatic ClientSend and are explicitly published once. Lurker and Colossus retain dedicated spike/thermal geometry rather than ground-fire aliases.

Run `fx_build.py`, `fx_install.py`, then `gameplay_install.py`; the latter installs private MonStats2 rows (no donor changes), stationarity, Zergling swarm balance, Colossus click rectangle and the Baneling `Walk Superior` rolling animation. Repeat the two installers with `--install`. Include `gameplay-assets.json` in deployment. Ground/model reintegration must run before these overlays.

SC2 corpses (class range 1780..1802, including the original five models) are queued for native room/unit removal 75 frames after death, with a bounded queue cleared on a new game. Zerglings use attackrate +180, packs 8..14, velocity 15/run20 and low HP/damage. Swarm Host and Lurker have zero velocity/run and disabled movement modes. Colossus gets a private 130x200 selection rectangle with height 220. Runtime tests cover delayed corpse deletion and native room removal; static checks cover final tables and preloads. User in-game verification remains necessary.


### SC2 connected geometry and native area events (2026-11-28, latest)

Latest sequence: `fx_build.py` -> `solid_build.py` -> `fx_install.py` -> `gameplay_install.py`. The solid builder must run after the particle builder. Install with both installers' `--install` flags after runtime tests and DLL build. The native Energy Shield source is cached in `build/sc2_ground/fx_sources/energyshield.particles`; extract from CASC `data/hd/vfx/particles/overlays/sorceress/energyshield/energyshield_Overlay.particles` if rebuilding the cache.

Zerg actor root scales are absolute, idempotent: Zergling 0.5, other Zerg 0.7, Ultralisk unchanged. Both buried graphics variants share their normal model factor. Ultralisk gets an additive timed +50 velocitypercent stat list, renewed while alive; base integer velocity/run rows remain unchanged.

Lurker spikes, Disruptor orange silhouette and Immortal cannon orb now have direct ModelDefinitionComponent meshes using the native arrow material/schema. These replace the prior particle-only shapes. The echo's direct body is opaque in this fallback. Colossus uses one connected twin-beam model per cast, selected from lengths 1..20 subtiles; no chain of light markers. Damage still follows the line. Native model LOD records and BC3 texture descriptors must be merged. Never parse texture dimensions at fixed offsets across RGBA8/BC3 formats; use read_texture.

Infestor uses a harmless private Corpse Explosion poison visual skill (client missile function 11), High Templar a harmless private Shock Web ground visual skill. Invoke Curses::Cast(anchor, visualSkill, 1, anchor, 0) to send the native client skill event. Server-only missile creation was insufficient for the Assassin area effects as well. Visual skills have zero damage; runtime owns poison/slow and lightning damage. Storm lasts 100 frames, pulses four times, cooldown 200 frames. No extra falling-lightning markers. Fungal slow/damage lasts 75 frames, cooldown 200.

Sentry creates a native timed overlay stat list. Its blue alpha dome preserves Energy Shield's original emitter/event bytecode and changes only repeated constants: radius 30 model units (6 subtiles / 4 yards), centered at floor height. Disable opaque inner orb, model tracking and monster fade for the custom actor. Offline simulation verifies center, radius and tint, with no unknown functions. The same six-subtile radius controls allied damage reduction (30%).

Archon uses native ThornHulk melee AI, melee range 4, no ranged missile and no timer-triggered remote attack. A successful resolved hit queues 50% splash against nearby opponents, excludes the primary victim and ignores recursive area-hit callbacks. Runtime tests cover the melee trigger and recursion guard. Final game visibility and beam orientation still require the user's playtest; offline asset and code tests are not proof of in-game rendering.


### SC2 playtest corrections (2026-11-29, supersedes prior scale assumptions)

User screenshots showed an opaque yellow oversized dome and misdirected Colossus bars. Native effect scale is one model unit per subtile here, not the prior assumed five. Guardian radius is now 6 model units / 4 yards, beam lengths 1..20 model units. Beam missile rows require NumDirections=32 (the ground-marker donor had only 1); give the path a minimal velocity of 1 so heading is initialized. Beam mesh thickness is reduced and endpoints use local heights 6 and 0.8.

Energy Shield has both Transparency and Opaque features enabled in its donor. Explicitly disable Opaque on ALL renderer/platform copies. Tint repeated constants across all compiled copies (the graph editor by default selected only the simulator's platform), not only one graph. Current tint RGBA=(.04,.28,1,.12), only outer renderer enabled, inner opaque orb disabled. Offline tests inspect all opaque flags and the simulated scale/color; actual in-game appearance remains for user testing.

Infestor uses poisonexplosioncloud's client function 4 and MUST retain CltSubMissile1=poisonpuff. Previous generic cleanup deleted this child, which is the visible smoke. Emit three native puffs every four frames across radius four; visual parent lasts 75 frames and carries no damage. High Templar skill maps to sc2_storm_area, 21 native Shock Web instances in one definition, hard-killed with the 100-frame parent. Gameplay radius is 6 subtiles / 4 yards, cooldown remains 200 frames.

Disruptor preserves the user-approved model and follows its selected target through successive five-frame native flight segments. Direction is recalculated from current target coordinates; floating-point position prevents accumulating integer rounding errors. Maximum flight 75 frames / 3 seconds; detonation on arrival or deadline; one damage pulse, cooldown 225 frames / 9 seconds. Target/owner disappearance ends pursuit. Runtime tests move the target sideways and verify that the new segment follows it, plus the fixed deadline.


### SC2 weapon origins, area size and detonation (2026-11-29)

User confirmed Infestor smoke and Disruptor pursuit. Preserve both. Poison puff spread, poison damage, slow and Psi Storm damage now use nine subtiles / six yards. Storm definition uses 37 native emitters, still four-second duration / eight-second cooldown.

Colossus laser origins are now read from rig.json Ref_Weapon Right/Left bind translations, converted by 5/12 to the exported model coordinates (height approximately 21.55, not the former height 6 near its legs). Native arrow mesh faces negative Z: laser endpoints must use -distance. Two sloping beams start at the upper weapon mounts and end at target height 0.8.

The Sentry donor's gold opaque inner sphere remained visible despite disabling its renderer. Collapse its native .75 scale constant to zero while keeping the .752 outer-shell scale at six. Replace both base/diffuse texture references with a private blue RGBA texture (12,95,255,32); the original gold diffuse texture cannot leak through. Existing alpha/color/opaque feature corrections are retained. This is not an in-game visibility confirmation.

Disruptor now uses its own harmless native exp_arrow_explode detonation visual, not the modifier WarcryShockwave marker. Swept segment contact against any living opponent triggers early detonation; expiry detonates once at the final projectile position. Runtime tests cover contact with a second opponent, expiry coordinates, and no duplicate explosion. Native flight segmentation and three-second lifetime / nine-second cooldown are preserved.


### Sentry passive aura / Colossus beam donor correction (2026-11-29)
Sentry now passively reduces allied resolved incoming damage by 33% within six subtiles (four yards), without stacking or a cast window. Dead Sentries do not protect. Guardian sphere state is no longer activated and its overlay binding is empty.
Colossus rigid beam meshes must reset the arrow donor Models.InitialPlacement AND bone Transform/InverseWorldTransform to identity: the donor carries a -90-degree X rotation and translation, which invalidates Y-up weapon origins. Beam range uses two HD world units per subtile. Weapon origins remain from the converted Colossus rig. After 20 frames, five native ground_fire_big visuals burn at the captured impact location for 50 frames; two fire damage pulses accompany the wall. Existing Disruptor, Infestor and Storm behavior is preserved. Offline runtime and asset checks pass; eye alignment still requires in-game confirmation.


### Sentry seal C (2026-11-29)
Guardian Shield overlay now uses solid_sigil.model, generated by solid_build.py: 48 broken perimeter segments, 24 hexagonal outlines and 12 crystal tips with native willowisp glows. Radius 60 HD units = 30 subtiles = 20 yards. Identity donor placements are mandatory. No filled floor or dome. Runtime activates state on living Sentries and clears on death; passive non-stacking reduction remains 33%, range now 30 subtiles. Runtime boundary checks cover 30/31 subtiles. Visual matching is approximate and requires an in-game check. Colossus stays removed from levels spawn slots.


### Native cyan Fanaticism replaces seal (2026-11-29)
Run fanatic_build.py after solid_build.py and before fx_install.py. Reuses goblins/glow_source/aura_fanatic.particles byte-for-byte except equal-length texture path substitution. Private gradient maps luminance to blue/cyan; native timing, geometry, alpha envelope and emitter behavior are preserved. Compact 1.5x native visual is directly attached to Sentry using proven goblin method. Guardian state overlay is empty to prevent duplicate rendering. Twelve Willowisp seal emitters are no longer referenced by the active aura. Mechanical 33% reduction / 30 subtiles (20 yards) unchanged; visual does not indicate the complete range. Simulation and installed asset comparisons pass, in-game appearance pending.
