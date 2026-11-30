# Astral Workshop 0.28.0

- Protoss bases and Zerg Nydus encounters: independent 12% area rolls, open-space placement, mixed waves for 30 seconds and a 60-second deadline. Trial encounter cards are included. Nexus and Nydus buildings provide the rewards; protected Protoss buildings also block periodic burn damage.
- Eight new League Orbs with weapon, armor/shield and jewelry effects. Cube five identical orbs into one next-tier orb (tiers 1-3).
- Four new Mythicals: Psionic Blade, Shield of Aiur, The Overmind and Kerrigan's Claw. Trial Nexus and Nydus drops use 5% and 1% base chances multiplied by Trial loot. Claw kills persist per weapon, including both equipped claws.
- Six Astral branches with three specialization categories each, final-rank bonuses, 543 active nodes and 33 Keystones. Existing allocation identities are preserved.
- Trap damage now participates in the sentry/ATMG damage formulas. Cooldown recovery divides cooldown by 1 + recovery/100 and is reflected in skill descriptions. Trapcraft's final rank grants one maximum trap.
- Advanced Stats gains current character totals for cooldown recovery, trap damage, bleed damage/duration and melee splash damage/radius.
- Omnislash's outer cast no longer inherits Dragon Flight's targeting, warp, kick or finisher flags. Shadow hits retain their charge-release behavior. Its corrected cooldown is unchanged.
- Burst of Speed and Fade use the reservation system. Gravity Trap, elite effect resistance, encounter sound cues, tutorial hint and death-recap implementation are included. Death-recap visibility still needs in-game confirmation.
- Forced Blood Moor/Cold Plains encounters and guaranteed Corpsefire Mythicals are removed. Corpsefire again provides the Splash Charm test drop. Trial Orbs are removed from Akara.

Validation: combat, Assassin, SC2 Mythical and Astral regression tests passed. The UI installer is idempotent; exact cooldown preservation and private finisher flags are checked. Native startup completes and compiles all 190 tables. Direct-target Omnislash and the new Advanced Stats layout still require in-game confirmation.

The existing launcher 0.3.0 installs this mod update through Play or Check and repair. No launcher code change is needed. Restart the game after updating. The save profile remains ReimaginedWorkshop-v2; saves are not modified by installation.
