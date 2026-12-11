# Workshop Paragon 0.2.3 — included in Workshop 1.1.0

Independent per-character progression starts at level 70 for testing. Normal
character XP/level progression remains independent, including level 120.
Ctrl+F12 opens one Astral-style menu with eight categories and 32 stats.
Click allocates/refunds 1, Ctrl+click up to 5, Shift+click all available category
points up to the stat cap. Shift takes precedence. Reset all is free in town.

One point per Paragon level rotates through the eight categories in table order.
Each non-attribute stat caps at 50 allocated points. When a category's entire
capacity has been earned, its subsequent awards go to Attributes. Attributes
have no balance cap (only the one-million-level arithmetic/storage bound).

| Category | Bonus per allocated point |
| --- | --- |
| Attributes | Strength +5; Dexterity +5; Vitality **+3**; Energy +5 |
| Life & Mana | Maximum life +1%; maximum mana +1%; flat life +25; flat mana +25; mana regeneration +5% |
| Attack & Spells | IAS +2%; FCR +2%; minimum physical damage +3; physical damage +3%; elemental skill damage +1% |
| Impale & Bleed | Impale damage +1%; impale chance +1 percentage point; bleed damage +1%; bleed chance +1 percentage point |
| Splash & Auras | Melee splash damage +1%; melee splash radius +2%; aura effect +1%; reservation efficiency +1% |
| Summons | Damage +1%; life +1%; elemental resistances +1 percentage point |
| Defense & Recovery | All elemental resistances +1 percentage point; magic resistance +1 percentage point; physical reduction +1 percentage point; regeneration +10 HP/second |
| Movement & Loot | Movement speed +1%; magic find +2%; gold find +10% |

## Migration and native mechanics

WPAR1 (16 stats) is checksum/budget-validated and migrated to WPAR4 (32 stats, 2000x XP curve).
Earned levels are retained; WPAR1 allocations are refunded to the new category budgets.
The original is retained as .bak on atomic replacement. Invalid files are not reset.

Reservation efficiency reuses native Workshop stat 496, exactly the existing
Paladin/aura cost calculation. Aura effect uses 497. Bleed/impale chance uses
256/257. Summon damage/life use the existing 466/465 skill-formula stats; resummon
existing pets to refresh creation-time snapshots. Summon resistance rules refresh
owned summoned monsters, not hireling classes 271/338/359/560/561 or enemy units.
They use session-local IDs/classes, never saved native pointers.

Maximum life/mana apply the percentage to the native fixed-point maximum and add
the flat allocation. Regeneration stat 74 uses 1/256 HP at 25 frames/sec: total
HP/sec is converted and rounded once (maximum error below 0.05 HP/sec).
Existing speed breakpoints, chance/resistance caps and damage rules still apply.

Combat's optional WorkshopParagonBonusV1 bridge reads primitive player ID/stat
index and returns zero for unavailable/inactive/foreign players. Impale changes
its stored snapshot; bleed joins its existing damage modifier. No double hit boost.
Area damage/radius apply ONLY to melee weapon splash (TreeEffects); they do not
boost other skills, Strafe, Pounce, Quake, spells, zones or aura novas. Native
radii have integer granularity. Summon resistances mean the four elemental
resistances, not physical or magic resistance.

The combat DLL and Inventory Deposit DLL are an audited matching pair. Changing
combat requires regenerating Deposit's exact SHA256/body/RVA guards; never relax
those checks. See integration/upstream/inventory-deposit-workshop and the local
compatibility receipt. Native OnCheck control flow is unchanged; only relocations
changed. No additional unguarded game hooks were introduced by Paragon.

## Test XP and persistence

XP curve: first level 200,000,000 XP, each next level costs 20,000,000 XP more.
All thresholds are multiplied by 2000; kill rewards are unchanged.
WPAR1/WPAR2 XP converts once by multiplying by 2000; WPAR3 by 10, preserving earned levels
and fractional progress. WPAR2 allocations remain unchanged. WPAR4 records the
new curve, preventing repeated conversion; the original save is backed up.
Rewards use the defeated monster's XP stat, credited to the player or their
mercenary/minions, without reducing or redirecting normal character XP. No
retroactive XP, death penalty, or normal XP modifiers/level penalties are applied.
This balance curve is provisional. The implementation is currently solo-only;
it disables Paragon in games containing multiple players.

Files: `<modSupportDirectory>/paragon/<character-name>-<class>.wpar` (fallback:
mod directory). Atomic save every five seconds and on leaving, with previous
version `.bak`. Invalid files are preserved and earning/spending pauses. Back up
this directory with character saves. Test identity is name plus class: recreating
an identically named/classed character reuses its sidecar; remove/archive that
sidecar explicitly when starting such a replacement character. Crashes can lose
the last five seconds of Paragon progress. Keep one item equipped/in inventory
so the plugin can resolve the native server context through the SDK.

## Build and verification

VS2019 Build Tools x64, Python, sibling Workshop SDK and native headers required.
Run `build.cmd`; optionally set `WORKSHOP_ROOT` to the Workshop source directory.
Tests cover progression, budgets/caps/refunds, overflow, the actual stat callback,
normal XP/level isolation, player/merc isolation, death callback credit/deduplication,
corruption rejection, independent files and atomic save/backup.

Loader/Core hashes are pinned to the audited 1.4.0 build; native entry points are
byte-guarded. The supplied Paragon1.0 ZIP DLL is not used or installed.

In-game validation is still required: opening/clicking the menu, XP gain from
real kills, bonuses, saving/reloading, changing characters, and compatibility
with both charm inventories. Included in Workshop 1.1.0.


## 0.2.3 validation

Engine/runtime tests cover 32-stat rates, asymmetric eight-category budgets,
Ctrl/Shift including stat 31, migration refunds/checksums, native bonus rules,
owned-summon/hireling separation, stale identity removal, XP isolation and saves.
Combat tests exercise real bleed/impale snapshots and AoE bridges, including
fractional first-point splash scaling. Existing affected combat tests and the
16 Deposit tests pass. No gameplay was automated; local in-game validation remains.

The broader combat build also invokes unrelated arena tests. Its existing
endgame/engine_test.cpp:17 LeagueWave tier assertion fails (pure arena code is
unchanged). Deposit docs check reports three pre-existing missing links in
unrelated companion/day-night docs. These are not reported as passing checks.

Published as part of Workshop 1.1.0; Paragon remains solo-only.

0.2.3 preserves WPAR2 allocations and earned levels via the versioned XP
conversion above. New points require 10 times version 0.2.2 experience (2000 times the original curve).
