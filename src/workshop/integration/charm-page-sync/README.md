# Workshop custom inventory page sync (2026-12-10)

## Observed defect

User confirms Inventory Deposit and mercenary charms work. Character CharmInv
accepts Queen's Call but the icon/tooltip and bonus display are missing.
Read-only observer, user run 16:38:59–16:40:39:
- UI item 241, cm3, unique 1389, custom container 9, page 6, x9/y0.
- GAME same runtime item, custom container 9, page 7, x9/y0.
- Both sides expose all ten expected item stat entries.
- CharmInv grid visible, rectangle (91,1035,980,392).

The saved extended-v6 owner hash is
4de1439f42147475145cfe69436aa34ec602b167a1174de514a3447329fc54b9,
SHA256(charm-inv + NUL + charm-inv). The item has not lost its owner identity.
Serialized page 7 is the canonical custom marker (runtime 6 plus one), not an
unambiguous runtime page ID. Mercenary inventory owns runtime 6; CharmInv owns 7.

## Audited path and correction

Existing loader14-menu-io-9380.dmp contains unpacked game code; no new game run
was needed. All addresses below are RVAs for Loader 1.4.0 / game 3.4.95032.

- Native 0x374ff0 is a five-argument wrapper around Core ReadItemHeader,
  adding version 105 as argument six. Its call goes through game thunk
  0x3e2c0b8 and slot 0x3e2b408 to Core export ordinal 1212, RVA 0xa271e0.
- Native reader 0x375010 writes mode to header+8, x/y to +4/+6, flags to +0xc,
  page to +0x10, bodyloc to +0x11, socket count to +0x14 (24-byte header).
- Core ReadItemHeader consumes extended owner metadata but does not resolve
  the header's canonical page. Core DecodeItem DOES resolve full item data.
- Client existing-item handler 0x1c3c0e reads header page at rsp+0x58 (header
  starts rsp+0x48), then 0x1c3c32 calls native 0x36de20. That function writes
  the received page into itemData+0x55 at 0x36de90. Similar paths exist at
  0x1c38b1/0x1c38ce and 0x1c2f65/0x1c2f85.
- Core lookup 0x50eb70 takes ownerHash32 and out-page-byte, locks the page
  registry, matches the full identity and returns the registered physical page.

This client-only compatibility plugin hooks ONLY native wrapper 0x374ff0 via
the SDK's guarded inline-hook API. It calls Core's original reader first and
then resolves owner metadata for successful NETWORK reads of stored custom
items. Only header.page is changed, and only from canonical 6 to a registered
page in 6..252. It never assumes CharmInv must always be page 7.

Save reads (checkHeader != 0), other containers/modes, non-extended items,
truncated envelopes, failed reads, unknown identities and invalid pages pass
through unchanged. No save writer, item/server state, grid registry, Core code
or TLS is modified. Original Mercenary, CharmInv, Deposit, combat and loader
binaries/configurations are unchanged. No new custom page is registered.

Full on-disk SHA256 guards pin Core and Loader; export RVA and native prologue
are checked. Unrecognized builds fail plugin loading instead of applying an
offset to another version. Private Core lookup is read-only and hash-pinned.
Client-only role avoids adding a server-plugin save dependency.

## Validation and pending user test

Build: VS2019 x64, C++latest, /O2 /W4 /WX /EHsc /MD, SDK ABI5. Build and
verification scripts are included. Standalone bounded-parser verification used
38 bytes from the backed-up Queen item (offset 0x169d) and checked exact owner,
every truncation, changed identities, valid/invalid registered page bounds,
save/cursor/failure guards and that no header field except page changes.

This is offline code validation, not gameplay confirmation. The assistant did
not start the game. Next user test: load Ama, open CHARACTER Charm Inventory;
check Queen's Call icon/tooltip, move it out/in and compare maximum life (+55),
all skills (+1) and resistances (+13). Verify save/reload if the initial checks
work. Keep the read-only observer until UI and GAME pages match in its log.

Log: d2rloader/logs/workshop-charm-page-sync.log, at most 16 successful remap
messages per process. Observer log remains workshop-charm-observer.log.
Removing this one DLL rolls back the compatibility fix. No save conversion.
The existing extended-mode configuration and mercenary-first load order remain.


## 0.1.1: fix missing NativeHooks declaration

User run at 17:27:57 rejected 0.1.0 before installation: "plugin must opt in
to Native Hooks before installing hooks". Therefore that test did NOT exercise
the correction. Added NativeHooks and ModScopedOnly to the existing Client role,
plus compile-time assertions. Version 0.1.1 built without warnings (/WX).
Queried the actual DLL GetPluginInfo export offline: ABI5, version0.1.1, flags7.
No LoadPlugin call or game start. Functional hook/parser code is unchanged.
Client/server item-page mismatch is still present in the rejected run.
User reports a current/max-life discrepancy; its cause is not yet established
and no saved stat values have been changed. Runtime confirmation is pending.
