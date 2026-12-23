#define main ExistingAuraTests
#include "../combat/aura_test.cpp"
#undef main

static unsigned claimedBits = 0, expectedBoss = 0, expectedReward = 0;
static std::vector<unsigned> calls;
static Unit boss;
static unsigned victories=0;
static void Victory(unsigned index) noexcept {
    assert(index==expectedBoss);
    ++victories;
}
static bool Claimed(unsigned index) noexcept {
    assert(index == expectedReward);
    return (claimedBits & (1u << index)) != 0;
}

int main() {
    ExistingAuraTests();
    MonsterRuntime::OriginalDrop = [](void* g, void* u, void* k, unsigned short tc,
                                      uintptr_t a, uintptr_t b, uintptr_t c, uintptr_t d,
                                      uintptr_t e, uintptr_t f) -> uintptr_t {
        assert(g == game && u == &boss && k == &mercenary);
        assert(a == 1 && b == 2 && c == 3 && d == 0 && e == 0 && f == 6);
        calls.push_back(tc);
        return 1;
    };
    auto drop = [](unsigned i, unsigned short tc, bool last = false) {
        EvolutionLoot::Drop(i, game, &boss, &mercenary, tc, 1, 2, 3, 4, 5, 6, last, Claimed, Victory);
    };
    // Both Excel variants and packed game tables can have different absolute
    // row numbers. Only offsets from this monster's native TC are stable.
    for (unsigned base : {1020u, 2431u}) {
        for (unsigned i = 0; i < 6; ++i) {
            expectedBoss = i;
            const bool council = i >= 2 && i <= 4;
            expectedReward = council ? 2 : i;
            claimedBits = 0;
            const auto tc = static_cast<unsigned short>(base + (i == 5 ? 10 : i));
            const unsigned proof = base + 11 + expectedReward;
            calls.clear();
            if (council) {
                drop(i, tc); // credit partial kills, no payout
                assert(calls.empty());
            }
            drop(i, tc, council);
            drop(i, tc, council); // a separate kill after a missed pickup
            claimedBits |= 1u << expectedReward;
            drop(i, tc, council);
            assert(calls.size() == 2 && calls[0] == proof && calls[1] == proof);
        }
    }
    calls.clear();
    expectedBoss = expectedReward = 6;
    claimedBits = 0;
    drop(6, 1020);
    claimedBits = 64;
    drop(6, 1020);
    assert(calls.size()==1 && calls.front()==1021);
    calls.clear();
    drop(7, 1020);
    drop(0, 0);
    drop(2, 65535);
    drop(4, 2, true);
    assert(calls.empty()&&victories==31);
    std::puts("PASS: seven bosses, five Essences, shared Council claim, missed pickup retry, native killer and arguments, invalid TC rejection.");
    return 0;
}
