# Local Workshop compatibility

Target: D2R 3.4.95032, Loader 1.4.0, Workshop combat SHA256
ed1ce90e2295be35e54136ff6e6fbabe675a7fd4ee980fd7fc2662d840c109cb.
Game RVA 0x3351b0 is hooked to Curses::OnCheck at combat RVA 0x50980.
The 78-byte body changes only state 57 while stacking curses; Deposit asks
only for state 54 (0x36), which is forwarded unchanged to OriginalCheck.
OriginalCheck pointer slot: combat RVA 0x30a3d8, derived from the RIP-relative
load at 0x509bf. Accept exactly the reviewed module hash/body, an entry jump
directly or through one relay to that body, unchanged bytes after the first
five-byte instruction, and the original five-byte trampoline plus its jump
back to game entry+5. Unknown hooks fail closed. No process memory is modified.

Both deposit_native.cpp and bulk_stash.cpp preflight use this guard. The
bulk code opts in only with WORKSHOP_DEPOSIT_COMPAT. Other plugins retain
stock behavior. Test synthetic accepted/rejected jump chains without game.

Whirlwind potion use remains disabled because it patches 0x1c7360, a separate
profile site not admitted by this change. Button placement remains upstream
gold-relative and is not yet verified in the game.
