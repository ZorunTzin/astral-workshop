# Astral recovery and trap damage runtime correction

The previous recovery expression used a conditional operator that the deployed D2R formula compiler/evaluator accepted as a zero-valued expression. The native probe reproduced zero at every recovery value. Replaced with max(1,base*100/(100+recovery)); native evaluation now verifies 0/25/40/100/200% recovery against the C++ frame calculation.

Trap damage now uses a private skill formula bridge (guarded evaluator hook, saved stat251 layer1, no new saved stat). Six elemental sentry skills apply this multiplier after their synergy term; their native missiles and UI use those same skills. Player-owned sentries resolve their AI owner. Unowned monsters receive no bonus. ATMG uses calc4 for both character-sheet percentage and native projectile scaling. Removed the late incoming-packet multiplier so the bonus cannot apply twice and is present before target/dummy damage processing.

Validation: native recursive formula probe passes both recovery and trap layer access at five values; native stat aggregation probe passes eight layers; tests verify ATMG physical and elemental projectile damage, sentry owner resolution, no repeat packet multiplication, existing splash/duration isolation; installer idempotence and all six trap mappings verified. Startup property audit passes. Deployed file hashes verified. No character or savefile modified, and no actual in-game dummy fight performed.

Existing Sigils retain their saved bonuses. Restart required; reimprinting is not required for these runtime fixes.
