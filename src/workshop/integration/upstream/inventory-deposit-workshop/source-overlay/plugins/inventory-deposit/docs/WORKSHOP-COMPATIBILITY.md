# Local Workshop compatibility

Target: D2R 3.4.95032, Loader 1.4.0, Workshop combat SHA256
3d43e809d65d08798b33c0f0fdd4595cc6e508a5c16fa979426fd4b01bcc5427.
Game RVA 0x3351b0 is hooked to Curses::OnCheck at combat RVA 0x559f0.
The 78-byte body changes only state 57 while stacking curses; Deposit asks
only for state 54 (0x36), which is forwarded unchanged to OriginalCheck.
OriginalCheck pointer slot: combat RVA 0x3b65b8, derived from the RIP-relative
load at 0x55a2f. Accept exactly the reviewed module hash/body, an entry jump
directly or through one relay to that body, unchanged bytes after the first
five-byte instruction, and the original five-byte trampoline plus its jump
back to game entry+5. Unknown hooks fail closed. No process memory is modified.

Both deposit_native.cpp and bulk_stash.cpp preflight use this guard. The
bulk code opts in only with WORKSHOP_DEPOSIT_COMPAT. Other plugins retain
stock behavior. Test synthetic accepted/rejected jump chains without game.

Whirlwind potion use remains disabled because it patches 0x1c7360, a separate
profile site not admitted by this change. Button placement remains upstream
gold-relative and is not yet verified in the game.

Local Paragon 0.2.0 candidate (2026-12-11): the only OnCheck body differences are RIP-relative relocations at offsets 12..15 and 66..69. Reviewed 78-byte control flow is unchanged; state 54 still forwards unchanged. Synthetic routing tests use the exact new body and reject altered bytes and targets. Not published.
