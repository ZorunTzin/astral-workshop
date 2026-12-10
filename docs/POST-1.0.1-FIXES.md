# Fixes included in hotfix 1.0.2

- Custom inventory sync 0.1.3 filters foreign pages BEFORE FMMP type validation;
  reproduced the 0.1.2 failure with special player charms and checked the fix offline against the actual plugin callback. Mercenary charm bonuses were confirmed working by the user.
- Comet skilldesc now includes scaled cold impact damage, ground cold damage
  per second, mana cost, radius, ground duration and cooldown. No skill or
  missile gameplay values were changed.
- Global Loader monster_hud.enabled was false despite the mod override. Enabled
  it locally while preserving other global settings. Other installations should
  enable Show monster details in Loader Gameplay and restart. Whether this fully
  resolves their report still needs confirmation. Launcher source migrates the
  global setting starting with release 1.0.2; included in launcher 1.0.2.

Local backups: archive/local/post-101-inventory-hud-comet.
User performs gameplay verification. The mercenary correction is confirmed;
Comet display and resistance details on other installations remain unconfirmed.
