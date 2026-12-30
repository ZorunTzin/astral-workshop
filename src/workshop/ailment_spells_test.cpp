#include "combat/ailment_rules.h"
#include "combat/ailment_spells.h"
#include <cassert>

using namespace Ailments;

int main() {
    // Validate the generated binary lookup against every public and private ID.
    unsigned seen[Count]{};
    int last = -1;
    for (const auto& s : Spells) {
        assert(last < s.id && spell(s.id) == &s);
        assert(s.kind >= Fire && s.kind < Count && s.chance > 0 && s.chance <= 50);
        ++seen[s.kind];
        last = s.id;
    }
    for (unsigned count : seen) assert(count > 0);
    for (int id = -1; id < 2048; ++id) {
        auto s = spell(id);
        assert(!s || s->id == id);
        auto mid = missileSkill(id);
        assert(mid == -1 || spell(mid));
        for (auto s : Spells) {
            const bool direct = (id == 260 && s.id == 64) ||
                                (id == 453 && s.id == 229) ||
                                (id == 385 && s.id == 251);
            assert(directRoot(s.id, id) == direct);
            if (direct) assert(mid == s.id);
        }
    }
    assert(!directRoot(-1, -1) && !directRoot(49, 1048));
    assert(spell(47)->kind == Fire && spell(47)->chance == 20);
    assert(spell(56)->kind == Fire && spell(56)->chance == 50);
    // Validate every effective base rate independently of the generator.
    constexpr int volleys[][2]={{38,4},{59,4},{64,2},{67,4},{121,8},{130,6},{225,4},
        {234,4},{240,8},{244,4},{253,4},{399,4},{475,4},{481,10}};
    constexpr int boosted[][2]={{41,24},{42,12},{45,20},{47,20},{48,16},{51,6},{53,12},
        {55,16},{56,50},{74,24},{83,12},{84,16},{92,16},{93,24},{101,16},{112,12},
        {154,16},{229,20},{230,12},{245,10},{251,16},{380,24},{384,12},{394,14},
        {395,16},{398,16},{401,24},{402,12},{476,40},{482,6},{483,50}};
    static_assert(std::size(volleys)+std::size(boosted)==std::size(Spells));
    for(auto& row:volleys)assert(spell(row[0])&&spell(row[0])->chance==row[1]);
    for(auto& row:boosted)assert(spell(row[0])&&spell(row[0])->chance==row[1]);
    assert(spell(84)->kind == Magic && spell(234)->kind == Fire);
    assert(spell(83)->kind == Poison && spell(53)->kind == Lightning);
    assert(spell(230)->kind == Cold && spell(240)->kind == Physical);
    assert(spell(475)->kind == Magic && spell(476)->kind == Cold);
    for (int id : {7, 27, 31, 44, 49, 57, 62, 66, 73, 82, 103, 137, 140,
                   249, 250, 256, 261, 264, 271, 390, 416, 493, 507, 731})
        assert(!spell(id));
    for (int bolt : {260, 261, 262}) assert(missileSkill(bolt) == 64);
    for (int ice = 158; ice <= 162; ++ice) assert(missileSkill(ice) == 59);
    for (int crack = 461; crack <= 463; ++crack) assert(missileSkill(crack) == 234);
    assert(missileSkill(62) == 47 && missileSkill(192) == 84);
    assert(missileSkill(786) == 83 && missileSkill(1038) == 41);
    assert(missileSkill(235) == 154 && missileSkill(754) == 154);
    assert(missileSkill(709) == 402 && missileSkill(715) == 402);
    // Shared fire patches, Meteoric Arrow, Coming Storm, the guardian's
    // Nova and dummy impact carriers must never imply an eligible skill.
    for (int id : {20, 21, 42, 240, 889, 891, 1025, 1047, 1048, 1088})
        assert(missileSkill(id) == -1);
}
