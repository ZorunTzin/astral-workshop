# Warcraft encounter prototype â€” 2026-12-04

Local prototype for Astral Workshop / D2RLoader 1.4. Not published as a release.

## Encounters

- Blood Moor: Ghoul, Crypt Fiend, Abomination, Necromancer, Death Knight, Kel'Thuzad, Anub'Arak, Arthas - The Lich King.
- Cold Plains: Mal'ganis, Varimathras, Tichondrius, Lord Archimonde, Mannoroth, Doom Guard, Felguard, Felhound, Succubus.
- Summon only: Skeleton Warrior and Skeletal Mage from Necromancer corpses (15 seconds, combined cap six); Carrion Beetles from Anub'Arak (six, 15 seconds); Infernals from dreadlords/Archimonde (three per owner, 30 seconds). Archimonde also summons two Doom Guards for 30 seconds.
- Kerrigan and Zeratul: original import size restored; excluded from every natural spawn pool. Morph skills remain future work.
- Summons expire when their owner dies, cannot drop loot, and do not provide recyclable Necromancer corpses.

## Ability implementation

The native ThornHulk animation/AI adapter remains the movement/melee foundation. The WC3 combat module supplies timed casts, auras and summons. This is a gameplay prototype, not a byte-for-byte reproduction of Warcraft combat.

- Ghoul: fast movement and +75 attack rate, reduced HP/damage.
- Crypt Fiend: native Ice Bolt projectile and a three-second movement/attack slow on damaging hits.
- Abomination: slow movement, five times the base HP multiplier, 50% resistances, close poison pulses.
- Necromancer: consumes an eligible nearby corpse through native Redemption and alternates warriors/mages. Failed corpse consumption cannot summon; full summon caps do not consume corpses.
- Skeletal Mage: rotates level-one Charged Bolt, Fire Ball and legacy Ice Bolt.
- Anub'Arak: six beetles, physical Impale with brief impairment, Spiked Carapace (armor/thorns), and a moving damage/healing field approximating Locust Swarm.
- Kel'Thuzad/Arthas: target-centered Frost Nova with slow, Frost Armor for nearby undead (slows melee attackers), and timed Death and Decay fields. Death Knight: Death Coil heals a wounded undead ally or damages an enemy; Unholy Aura heals nearby undead and increases their movement speed.
- Dreadlords: physical Carrion Swarm cone, short Sleep-like impairment that ends on damage, Vampiric Aura healing allied melee attackers, and three Infernals; HP, defense and attack values are exactly twice Baal's corresponding table values at Baal's levels. Mal'ganis is fire immune, Varimathras cold immune, Tichondrius lightning immune.
- Infernal: native green/yellow fire emitters, native monster Holy Fire (skill 368, level 4) without requiring an attack target, fire melee damage, fire immunity, large HP multiplier. Dead Infernals are removed after 125 frames so their 4.87-second death animation can finish.
- Archimonde: blocks direct damage and all regeneration damage except the native Burning state (115). The native regeneration handler retains kill attribution; unrelated poison/wounds contributions are temporarily excluded and the original base regeneration is restored. Fire resistance is 1000 in every difficulty. A verified native missile-impact hook temporarily exposes zero fire resistance only during the synchronous Burn missile impact, then restores it; ordinary fire damage remains blocked. Casts Burn and summons Infernals/Doom Guards.
- Mannoroth: physical wave and Firestorm.
- Doom Guard: Firestorm/Volcano and a magic-damage chaos approximation. D2R has no separate Warcraft chaos damage channel.
- Felguard/Felhound: strong melee versus faster, tougher, lower-damage melee.
- Succubus: simultaneously applies timed Decrepify and Lower Resist equivalents using two independent state lists (Curse Mastery prototype). Native curse overlays and independent stacking states are retained. Movement/attack/cast speed and damage -35%, physical resistance -30%, elemental/poison resistances -40% for eight seconds.

## Models and attribution

Twenty classic models originate from the installed Warcraft III classic assets, plus Kerrigan/Zeratul from installed SC2. Human Kerrigan is excluded. Varimathras intentionally shares Tichondrius's classic model, following installed unitskin.txt. Infernal and Abomination retain 66% of the initial test size; the other WC3 imports use 50%.

**The Lich King model by Kwaliti**, source: https://www.hiveworkshop.com/threads/the-lich-king.154837/ . Credit Kwaliti when using this model. Original downloaded readme is preserved in `credits/lich-king-readme.html`. The custom model is not covered by the converter's MIT license. Blizzard game assets remain Blizzard's assets.

Conversion uses Darithos/W3ModelViewer MdxProbe (MIT), Blender 3.6, m3studio and hdkit. The converter modifications are preserved as `mdxprobe.patch`.

## Rebuild and install

1. Build MdxProbe with the included patch; set WC3_MDX_PROBE and optionally WC3_INSTALL. Run extract_classic.py.
2. Run extract_lichking.py --zip <downloaded The Lich King.zip> with WC3_MDX_PROBE set. SC2 heroes use the existing extraction workflow with heroes-config.json.
3. Run build_test.py. It restores Infernal fire assets after conversion and isolates Blender's Python environment.
4. Validate with ground_validate.py and SC2_IMPORT_CONFIG pointing to test-config.json.
5. Prepare a staging MPQ root with current model registries, monstats/levels/states (including base copies) and localization tables. Run install_blood_moor.py --root <stage> --install, then prepare_runtime.py --root <stage> and prepare_fx.py --root <stage>. The latter generates safe visual missiles and fx_bindings.h.
6. Build combat/build.cmd with WORKSHOP_MOD_ROOT pointing to the stage's parent layout as appropriate; compile/run wc3/runtime_test.cpp and verify_prototype.py --root <stage>.
7. Deploy only the changed data files and rebuilt combat DLL with a backup. Restart the loader and start a new game to regenerate the two areas.

## Verification / limits

All 23 models passed skeleton, animation-pose, finite geometry and texture/mipmap validation; the seven new/special models were rendered for visual inspection. WC3 runtime tests pass for summon caps, exact 15/30-second lifetimes, owner death, corpse consumption/reuse prevention, level-one mage rotation, simultaneous curses, Burn-only native regeneration and session reset. Existing regen, curse, aura, guardian, Barbarian, Sorceress, Druid, death recap, SC2 runtime and monster runtime checks pass.

The broader suite stops at the pre-existing Assassin test's obsolete flat 75-mana reservation expectation; current generated bindings use different tiers. No Assassin balance changes were made.

In-game validation with the new DLL still requires the user's loader Allow action. Actual visual effects, native spell dispatch and encounter balancing remain to be confirmed in a running game. No live gameplay success is claimed by the automated tests.

## Follow-up fixes and verification

Generic ranged/cast animation dispatch is now skipped for Ghoul, Abomination, Infernal, Skeleton Warrior, Carrion Beetle, Felguard and Felhound. Their native melee AI remains responsible for attacks; passive auras do not issue attack animations.

Additional runtime checks cover melee dispatch, target-independent Holy Fire cadence, strict native curse requests and stacking, fire-immunity restoration around Burn impacts, hero healing/armor/summon/field mechanics, melee-only Vampiric Aura, and delayed Infernal corpse removal. Data validation checks all seven private states, curse overlays, safe visual missiles and Archimonde's fire immunity. Relevant combat, curse, regen, Druid, death recap, SC2 and monster runtime regressions pass.

Sleep and Locust Swarm are D2R gameplay approximations: brief speed impairment with a stun overlay and wake-on-damage, and a moving damage/healing field respectively. They do not reproduce WC3's exact control lock or flying locust units. Native effects and combat behavior still need an in-game check after restarting and allowing the rebuilt plugin.

Ability references: Blizzard's classic Warcraft III unit pages for [Death Knight](https://classic.battle.net/war3/undead/units/deathknight.shtml), [Lich](https://classic.battle.net/war3/undead/units/lich.shtml), and [Crypt Lord](https://classic.battle.net/war3/undead/units/cryptlord.shtml).

### Missile-hook initialization regression

The first follow-up build tried to install another hook at 0x4639A0 after Amazon had already patched it. The live log confirmed a safety-check failure there, aborting combat-plugin initialization. WC3 now chains the already validated Amazon continuation without a second native patch. Regression coverage verifies a missing prerequisite fails, an existing continuation chains successfully without a loader API, repeated initialization is idempotent, and Burn resistance is restored. In-game verification remains pending.

## Latest player-feedback iteration

- Explicit DefinitionPreloadComponent and JSON dependencies added to every WC3 actor for custom missile effects; the old WC3 actors lacked the preloads present on SC2 actors.
- Dreadlords gain the native Aura Enchanted modifier (30), selected by the native initializer, once per monster. Carrion Swarm visuals now have explicit preloads.
- Succubus uses Decrepify only. Lich retains Frost Nova/Frost Armor; Death and Decay removed. Crypt Lord retains Impale/beetles; Spiked Carapace removed.
- Crypt Lord has six autonomous insect flight effects that acquire enemies, hit, return and heal the owner; four return cycles or ten seconds maximum, owner-death cleanup. This is raven-like custom targeting, not the player Raven AI. The existing SC2 locust model is a temporary distinct insect appearance.
- Death Knight Revive recreates the consumed allied corpse's species (Ghoul, Crypt Fiend, Abomination or Necromancer), up to three, for sixty seconds. Bosses and tracked summons cannot be recycled. This prototype does not restore the dead unit's original affixes/equipment.
- Abomination poison aura gains a preloaded poison effect and a six-subtile radius; native poison damage dispatch retained.
- The reported R-key crash log contains integer division by zero at 0x351707 in the native speed diminishing calculation. Sleep's -100 speed values were removed; all WC3 speed debuffs now cap their combined contribution at -60 while retaining other sources. This addresses a plausible trigger, not a confirmed reproduction of the crash.

Automated checks cover preloads, safe missiles, Revive eligibility/consumption, locust limits/return healing/death cleanup, one-time native aura initialization, speed-debuff stacking and removed abilities. Visual appearance, native aura choice and the R-key crash require fresh in-game verification.

## Native projectile iteration (2026-12-05)

This iteration supersedes the earlier instant target-area attacks and forced Aura Enchanted notes. Dreadlords no longer receive a forced aura; normally rolled monster modifiers remain available. No random aura is guaranteed.

Death Coil and Impale use private native missile skills (srv 8/client 17); their visible projectiles carry the damage and collide during flight. Impale currently uses the native Bone Spear appearance. Kel'Thuzad/Arthas use the classic expanding Frost Nova missile through native nova dispatch (srv 22/client 25), centered on the caster. Abomination has no living poison aura and instead dispatches Poison Nova once upon death. Artificial A2 animations were removed from WC3 casts so they no longer interrupt the mounted Death Knight's movement. Private skills do not modify the player's replacement Sorceress skills.

Death Recap now observes native missile impact HP changes directly and samples player HP every server frame for losses missed by the old callback. Already-observed damage is subtracted to avoid double counting; unclassified loss is reported under Other rather than assigned a fabricated element. Within-frame healing can still mask an unobserved loss. Regression tests cover lethal sampling, respawn, nested observations, no forced aura, native hero dispatch and one-shot death nova. New native effects and dodge behavior remain unverified in-game.

## Native skill research and follow-up (2026-12-05)

This section supersedes the earlier no-guaranteed-aura and Bone Spear Impale appearance notes. Dreadlords now receive native modifier 30 (Aura Enchanted) once. Initialize native modifier 1 first to populate the unique name seed: the native aura selection uses that seed, so ordinary prototype monsters with an uninitialized name seed can all pick the same aura. Preserve existing modifier slots and mark the monster unique. Holy Fire remains a legitimate random outcome; distinct monsters are not guaranteed distinct auras.

Death Knight summons up to six ghouls for 375 frames (15 seconds), with a 400-frame refresh interval, instead of calling Revive. Impale keeps its colliding traveling missile but maps back to sc2_spines, restoring the previous spike asset.

Native Nova server function 22 builds a 64-direction missile ring. Its target coordinates are relative direction vectors; do not rewrite those as absolute victim coordinates. Frost Nova and death Poison Nova now call the existing native server-function table directly, and captured missiles are published to the client through the established publisher. Private skills/missiles retain classic frost_nova / poison_nova HD mappings and actor preloads; player skill replacements are unaffected. A proc dispatcher returning 1 was insufficient evidence of missile creation. Diagnostic lines now include actual captured serverMissiles and publisher availability. For the next live test, verify a nonzero (normally 64) count, visible expansion, collision damage and dodge behavior separately. Mock tests prove routing and publication logic, not the real engine's rendering.

References used for engine semantics (legacy reconstructed source, not a guarantee of matching D2R binary layouts):
- https://github.com/ThePhrozenKeep/D2MOO/blob/master/source/D2Game/src/MONSTER/MonsterUnique.cpp (UMod1_RandomName, UMod30_AuraEnchanted)
- https://github.com/ThePhrozenKeep/D2MOO/blob/master/source/D2Game/src/SKILLS/SkillSor.cpp (SKILLS_SrvDo022_NovaAttack)
- https://github.com/ThePhrozenKeep/D2MOO/blob/master/source/D2Game/src/SKILLS/Skills.cpp (SKILLS_CreateMissileRing)

Workflow learned: start from a functioning native donor; keep server skill/missile damage, client publication and HD visual/preload registration separate; preserve native coordinate semantics; count actual creations instead of trusting a dispatcher return code; use isolated regression tests followed by an explicit in-game visual check. Current build and regression checks passed; this follow-up has not been verified in-game.

## Local undead spell update (2026-12-14)

This supersedes the older function 22, Bone Spear and target-centered descriptions.
Kel'Thuzad and Arthas emit one 64-ray Frost Nova from their own position.
The Abomination emits one Poison Nova on death without selecting a target.
A failed launch can retry twice if zero missiles were created. Each successful
ray carries the native skill damage and is published individually. The combat
log records created and published counts under "WC3 nova". These counts measure
the publisher calls. A live visual check is still needed.

Impale uses one physical projectile. Stationary, harmless sc2_spines meshes follow
the projectile until it disappears. The client cast, trail and hit effects inherited
from Bone Spear are cleared. Player skills and Death Coil are unchanged.

Run prepare_native.py <staged MPQ root> after prepare_fx.py. The optional header
argument to the Python prepare(root, header) function isolates generated bindings.
The two WC3 ring definitions reuse the installed Winters Pulse and Blightburst
particle files with their own matching names and dependencies. Keep both generated
JSON files with the HD registry and the actor preloads. Rebuild the combat DLL
and its compatible Inventory Deposit DLL together.

Run verify_native.py --root <MPQ root> for the shared assets and tables. Add
--blood-moor only for the local undead test. It keeps Cold Plains and the existing
density intact. The original verify_prototype.py still requires a separate
two-area fixture with both factions enabled. In a new game, check outward rings,
one death trigger, damage and avoidance, and a continuous spike trail ending at walls.
