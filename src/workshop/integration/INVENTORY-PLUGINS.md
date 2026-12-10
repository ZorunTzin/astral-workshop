# Inventory plugins: Loader 1.4.0 compatibility

Inventory Deposit 1.4.0+rev.0 and Charm Inventory 1.1.0 are retained unchanged
under upstream/inventory-plugins, with input hashes in PROVENANCE.json.
The generation pipeline installs the same inputs and preserves active settings.
The installed loader remains 1.4.0-beta. Deposit's existing log confirms its
native profile, artwork, stash feedback and gold anchoring were admitted.

The original CharmInv MPQ contains a header-only charminvstart.txt. The user's
12:42:36 crash on 2026-12-10 names this table (Excel.cpp:180, exception at
D2RLoader.exe+0xA13881). Loader 1.4.1 release notes explicitly fix header-only
custom tables. Updating the loader would separately require qualifying the
Core-bound Deposit and MapSense builds; no hash checks are bypassed here.

For 1.4.0 the mod provides one compiler row: class ama, EMPTY item code, empty
uniqueOrSet, and zeros in all numeric columns. This is intentionally rejected
by CharmInv's starting-item validator and grants no items to any character.
Do not replace it with a real item and count=0: 1.1.0 normalizes zero count to one.
A single expected "code needs an item code" skipped-row log is harmless.

Pinned CharmInv DLL SHA256:
33b21315f9c28ad42058a331ff78def8a6bbb15e91350f0f384a7e13d14b0081
Disassembly evidence (RVAs): 0x582c tests code[0]; 0x5831 branches to 0x5b74
when empty. 0x5b8b selects the invalid-code message; 0x5be5 logs the skipped
row and 0x5c43 jumps to the next row at 0x570a. The successful-record append
at 0x56e3 is not reached. Original DLL and MPQ remain byte-for-byte unchanged.

Default configuration is a 10x4 charm page, normal-inventory charm effects off,
and the stock inventory button on. Mercenary inventory remains independent.
Deposit keeps its upstream configuration including rejuvenation potion deposit.

Validation: pinned-input hashes, schema/row shape, native rejection branch,
repeat installation, custom-config preservation and custom-table protection.
No game start or gameplay test is performed by the assistant. User verification
still needed: startup, page open/close, charm bonuses, save/reload and deposits.
The workaround targets this startup error; it is not a backport of every 1.4.1 fix.

## 2026-12-10: coexistence findings

The 13:22 user run loaded CharmInv but FMMP registerPlayerPage returned
Inventory::Result::Conflict (4). Both mod and global configuration leave
save_format.mode unset, so the retail default allows only one custom page.
Loader 1.4.0 supports multiple pages in extended mode; no binary upgrade
is required for this registration issue.

Do not enable multiple pages over legacy page-6 items blindly: their save
format lacks the plugin owner. Empty saved custom pages into normal inventory
or stash and save with their original provider, or migrate with ONLY that
original provider active. The user performs game loads/saves. Preserve backups
and stable logical/plugin IDs. FMMP and the Workshop unique bridge assume
physical page 6: explicitly load fmmp-mercenary-charms first for both pages.

Inventory Deposit admitted its native profile at startup but later rejected
RVA 0x1C7360. Celestial potions_while_whirlwinding patches that same function.
Disabled ONLY that option in source, project and live TOML. Other Whirlwind
settings and Deposit safety checks are unchanged. No binaries modified.
Parsed TOML equality verified that every other setting is preserved.
No gameplay tests performed; the user checks the button and actual deposits.

## Installed after user emptied the CharmInv page

User confirmed items moved out, saved and game closed. All 119 files in the
ReimaginedWorkshop-v2 profile were copied and hash-verified in backup
archive/local/backups/dec10-inventory-coexistence/143120/saves.
Project and live save_format.mode now extended; load_order starts with
fmmp-mercenary-charms. No character files edited or loaded by assistant.
Other characters with old custom-page items may still need individual migration.

The 14:12 user log exposed another Deposit rejection, RVA 0x3351b0.
Installed the reproducible local build under upstream/inventory-deposit-workshop.
Its narrowly pinned hook/trampoline validation preserves the Workshop curse
feature. Both availability and batch preflight share validation. Sixteen tests
passed; live visibility and transfers remain user tests. Whirlwind potion-use
option stays off for its separate 0x1c7360 conflict.


## 2026-12-10: character CharmInv client page synchronization

User confirms Deposit and mercenary charms work. Observer found Queen's Call
on server page 7 but client page 6. Added a narrowly hash-pinned client header
compatibility plugin; see [charm-page-sync/README.md](charm-page-sync/README.md)
for evidence, native path, guards, build and rollback. Installer preserves this
plugin and validates its source/binary manifest. No save edits or loader update.
Offline build/parser verification passed; gameplay remains pending user test.
