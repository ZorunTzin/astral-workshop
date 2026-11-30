# Astral tooltips and Trapcraft

- Added saved Sigil stat251 layer descriptions: cooldown recovery, trap damage, bleed damage/duration, melee splash damage/radius. Allocation masks stay hidden; hovered item values are used, not character totals.
- Skilldesc cooldown lines now share the actual reduced local/global delay formula, with native frame-to-second divisor25. Omnislash no longer displays a hardcoded10; Stomp uses the same125-frame recovery formula as runtime.
- Trapcraft final rank grants16% trap damage and1 maximum trap instead of5% recovery. Existing Sigils need Apply to receive changed properties.
- Native isolated stat-list test passed all8 layers (including allocation masks), verifying setter and parent aggregate. It does not replace a live character combat test.
- Atlas regression, tooltip text assertions, maximum-trap payload assertion, combat expansion regression and startup property audit passed. No character was loaded or savefile modified. Deployment manifest hashes verified.
