# Astral Workshop 1.1.0 — Paragon

Released December 11, 2026.

## Paragon progression
- New per-character Paragon progression unlocks at character level 70. Normal character XP and leveling remain independent. This release supports solo play; Paragon pauses in games with multiple players.
- Open the Paragon menu with Ctrl+F12. Eight categories contain 32 stats. Each Paragon level grants one point, rotating through the categories. Non-attribute stats accept up to 50 points; later points from completed categories go to Attributes.
- Click to spend one point, Ctrl+click to spend up to five, or Shift+click to spend all available category points up to the stat cap. The minus buttons support the same shortcuts. Reset all points for free in town.
- The first point costs 200,000,000 XP. Each following point costs 20,000,000 XP more: 220,000,000 for the second, 240,000,000 for the third. These costs are 2,000 times the original test curve. Kill XP rewards are unchanged.
- Existing 32-stat test saves retain earned Paragon levels, allocations and fractional progress when converted to the new XP curve. Older 16-stat test saves retain their earned levels and refund allocations into the new categories.
- Melee splash damage and radius bonuses affect melee splash only. Other area skills and aura novas receive no splash bonus. Summon damage and life apply when summoning; resummon existing pets to refresh them. Summon resistance grants the four elemental resistances.
- A dedicated Paragon section in the compendium lists every stat, bonus per point, controls and XP costs.

## Trials stability
- Added a build-checked guard for the out-of-range native list access recorded in a reported mid-combat Trials crash. Invalid entries use the existing skip path. This mitigates that access; the underlying list mismatch and in-game crash resolution remain unconfirmed.

## Updating and saves
- Use launcher 1.0.2 and D2RLoader 1.4.0-beta with game build 3.4.95032. Run Check and repair for this mod update. The included launcher downloads remain version 1.0.2.
- Back up both character saves and Mods/ReimaginedWorkshop/d2rloader/paragon. Paragon progress is saved per character separately from the character file. The updater does not ship or replace personal Paragon saves.
- If a custom-inventory-page conflict is still shown, first move charms out of existing custom pages into ordinary inventory or stash, save every affected character, and close the game before updating. Both inventories require extended saves and fmmp-mercenary-charms first in the mod plugin load order. Already working extended-save installations need no further conversion.
- Includes the matching Inventory Deposit compatibility build. No change to ordinary character XP or the level cap.
