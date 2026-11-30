# Astral Tree expansion — 2026-11-30

Installed six new branches: Resonance, Expose Weakness, Skewer, Shockwave, Exorcist, Tempo. Each has three clusters, each cluster an attribute entry followed by four ranks and a final-rank bonus. The new regions are Concord and Ascendance. Existing Exorcist cluster is now labelled Undead Bane to avoid confusing it with the new Keystone; its effect and allocation ID are unchanged.

The radial layout contains 543 active nodes, 33 Keystone stems and 510 connections. Automated geometry checks reject overlapping buttons, connections crossing other nodes, and intersecting connections. The larger Legion stems occupy the wide left side. Region labels are separated around the central hub.

Old UI IDs 0–451 are retained. New roots use 452–475, ranks 476–547. Legacy ALP3/ALP4 receipts are read into ALP5; migration does not modify saves. Budget remains 120 and maximum Keystones remain three, unlocking at levels 30/60/90.

New effects use independently layered, previously unused stat 251. Cooldown recovery occupies layer zero. Native cooldown formulas opt in only when that bonus is present, retaining the original expression otherwise. Ground Stomp, Omnislash and Summon Zerglings use the same recovery divisor. Splash routing selects private helper skills only when the player has the new radius bonus; native damage and ailment-duration channels are separated. Bleed bonus and duration are applied when the bleed is created. Trap damage affects Sentries and ATMG.

Validation passed:
- All 33 Keystones and 408 active specialization ranks, exact payloads, Apply, readback, old save migration, and 548 UI addresses.
- Full expansion build (93 points with Resonance/Shockwave/Tempo), exact aggregate effects, within the item property limit.
- Layer isolation; recovery at 0/50/100/200%; splash routing and damage without cold/poison duration changes; trap-only scaling.
- Existing aura, Assassin engine, SC2 Mythical and death-recap regression suites.
- Installer idempotence and comparison against the prior installed skill tables: only 30 conditional cooldown expressions per table and 20 private splash helpers added.
- Native startup completed; 190 TXT tables compiled, combat plugin loaded, native stat ABI probe and compiled property audit passed. No player character was loaded for the smoke test.

Live combat behavior with allocated new nodes still needs an in-game play test. Backup: archive/local/backups/sc2-items-20261130-151508. Deployment hashes: build/workshop-clusters/workshop/mythicals/sc2-deployment.json.

The generator now resolves property IDs by actual compiled row order, skipping Expansion separators, rather than relying on late importers' *Id annotations. This fixed the runtime audit discrepancy before completion.
