#pragma once
#include "../combat/orb_choice.h"

namespace EvolutionLoot {
// Preserve all six monster IDs and the TC layout for existing saves.
enum Boss : unsigned { Zeratul, Kerrigan, Knight, Anub, Lich, King, Thanos };

// Each existing boss TC already has six picks. Make a separate one-item
// roll from its packed TC, like the Council charm, only inside the original
// victory and !paid guard. Absolute record numbers differ across data sets.
// evolution_loot.py verifies these relative offsets in both Excel trees.
inline constexpr unsigned Offsets[] = {11, 11, 11, 11, 11, 6, 1};
inline void Drop(unsigned boss, void* game, void* source, void* killer, unsigned short tc,
                 uintptr_t a, uintptr_t b, uintptr_t c, uintptr_t /*output*/, uintptr_t /*outputCount*/, uintptr_t f,
                 bool councilCleared = false,
                 bool (*claimed)(unsigned) noexcept = OrbChoice::Claimed,
                 void (*victory)(unsigned) noexcept = OrbChoice::Victory) {
    if (boss >= std::size(Offsets) || !tc || !MonsterRuntime::OriginalDrop) return;
    // Track kills individually. Whichever Council member dies last rolls
    // the Knight's TC (ev3), never the two retired per-member Essences.
    const bool council = boss >= Knight && boss <= Lich;
    const unsigned reward = council ? Knight : boss;
    const unsigned delta = boss - reward;
    if (tc <= delta) return;
    const unsigned proof = tc - delta + Offsets[reward];
    if (proof > 0xffffu || claimed(reward)) return;
    victory(boss);
    if (council && !councilCleared) return;
    // A missed pickup must not lock the player out. Only claiming in the
    // tree persists the bit. Mercenary and summon kills keep the native killer.
    // The base roll owns its native output buffers. This is a separate
    // ground drop and must not write through the caller's buffers twice.
    MonsterRuntime::OriginalDrop(game, source, killer, static_cast<unsigned short>(proof),
                                 a, b, c, 0, 0, f);
}
}
