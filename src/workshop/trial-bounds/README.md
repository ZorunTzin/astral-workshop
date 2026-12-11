# Workshop Native Bounds Guard 0.1.0 — Workshop 1.1.0

This is a mitigation for the supplied 2026-12-11 Trials crash, not a confirmed
fix for its upstream cause. No in-game reproduction or validation was performed.

The report records `dynamic_array.h:166`, index 516 and size 516, then an access
violation at D2RLoader.exe RVA 0x10367C0 with final index 534. The instruction
dereferences a pointer fetched beyond the checked array. Both adjacent bounds
checks otherwise continue into the read after a nonfatal assertion.

The plugin replaces only the failure entries of those checks:

| Check | Failure patch | Existing next-entry continuation |
| --- | --- | --- |
| 0x1036780 | 0x103678E, five-byte relative jump | 0x10372C1 |
| 0x1036802 | 0x1036810, five-byte relative jump | 0x10372C1 |

Valid unsigned `index < size` branches remain untouched. The continuation is
already used by the native routine to skip an entry: it increments the outer
index and checks its bound. Skipping may omit affected entries; it does not
repair the mismatch between the outer collection and this array.

Admission requires the exact Loader/Core SHA256 and original bytes for both
48-byte checks and the 30-byte continuation. MutationService stages both jumps
in one transaction; Loader owns patch rollback and unload cleanup. A mismatch
refuses this plugin instead of patching an unknown build.

- Loader SHA256: ebca4731f2a9e0115b50efe397b0c4028c40d1f0da9f4d75905c0350ce2d12a5
- Core SHA256: ee2ad5b74b4c2bd2bb76b7dbcf3a6c24e7bb5bad005987995655ccd8e4517d2a
- Audited build: 95032 / Loader 1.4.0-beta.

`bounds_test.cpp` executes both original x64 comparison/branch sequences with
the proposed patches. It verifies valid entries, empty arrays, index equal to
size, the reported overflow and unsigned negative values. The test substitutes
return stubs for the game continuations; it does not execute the game loop.

## Test installation / rollback

Close the game. Extract the test ZIP into `Mods/ReimaginedWorkshop`, so its DLL
lands at `d2rloader/plugins/d2rl-workshop-trial-bounds.dll`. Keep one active copy.
It changes no configuration or saves and has no Paragon/Combat dependency.
Start through the usual loader and allow the updated mod plugin when prompted.
Check `d2rloader/logs/d2rloader.log` for `Native list bounds guard active` or a
refusal. Test the same Trials fight; report another crash with its new log.
Remove this DLL with the game closed to roll back. Included as a targeted mitigation in Workshop 1.1.0.

Build with VS2019 x64 tools and the Workshop SDK using `build.cmd`; set
`WORKSHOP_ROOT` if the source is outside the Workshop tree.
