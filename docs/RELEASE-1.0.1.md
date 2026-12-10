# Astral Workshop 1.0.1

Released December 10, 2026.

## Inventory and charms
- Added a separate 10 by 4 Charm Inventory for the character. Charms grant their bonuses there; charms in the normal inventory are inactive by default.
- Character and mercenary charm inventories now work together. Fixed invisible character charms and incorrect inventory-page synchronization.
- Added Inventory Deposit: use the deposit button with the stash open to transfer matching items according to the plugin settings.
- Fixed the deposit button's placement and click handling in the expanded inventory.
- Preserved mercenary charm bonuses and Workshop curse compatibility.

## Fixes and adjustments
- Fixed overlapping text in the Astral Trials modifier selection panel.
- Fixed mercenary unique-charm stat handling.
- Improved reserved-buff handling and the placement of the buff display.
- Corrected set-reforge output levels and replaced unusable reserved-buff charges on newly generated items.
- Added Rogue mercenary crossbow compatibility.
- Corrected blanket resistances on affected Labyrinth enemies and removed unintended beetle death novas.

## Compatibility and updating
- Install launcher 1.0.1 using AstralWorkshopSetup.exe, then run Check and repair. This migrates the inventory settings while preserving unrelated preferences.
- This patch uses D2RLoader 1.4.0-beta with game build 3.4.95032. The loader is not included; do not replace it with an unqualified newer build.
- Back up characters and shared stash before updating. This version enables the extended save format for separate custom inventories; keep those saves on the compatible loader and mod version.
- Mercenary charms load before the character Charm Inventory. If you previously used an experimental character Charm Inventory build, empty that page into the normal inventory or stash and save before updating.
- Potion use during Whirlwind is disabled to avoid an Inventory Deposit conflict. Other Whirlwind features remain enabled.
- Character charm visibility and bonuses, mercenary charms and Inventory Deposit were confirmed working in game by the tester.
