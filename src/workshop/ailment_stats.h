#pragma once

// Saved ws-tree stat: two additive, unsigned percentage bonuses per layer.
// The low byte must stay below 256 across all gear and the Astral Sigil.
namespace AilmentStats {
inline constexpr int stat=251;
inline constexpr int layers[4]={7,8,11,12};
inline constexpr const char* labels[8]={
    "Chance to Ignite", "Chance to Shock",
    "Chance to inflict Frostbite", "Chance to Destabilize",
    "Chance to inflict Decay", "Chance to Fracture",
    "Ailment Damage", "Reaction Damage"
};
inline constexpr int value(unsigned index,int packed) noexcept {
    return index<8 && packed>0 ? (packed >> (8*(index&1))) & 255 : 0;
}
static_assert(value(0,4+256*7)==4 && value(1,4+256*7)==7);
static_assert(value(6,85+256*25)==85 && value(7,85+256*25)==25);
}
