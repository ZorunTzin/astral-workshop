#define main ExistingAuraTests
#include "../combat/aura_test.cpp"
#undef main

static unsigned claimedBits = 0, expectedBoss = 0;
static std::vector<unsigned> calls;
static Unit boss;
static unsigned victories=0;
static void Victory(unsigned index) noexcept {
    assert(index==expectedBoss);
    ++victories;
}
static bool Claimed(unsigned index) noexcept {
    assert(index == expectedBoss);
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
    auto drop = [](unsigned i, unsigned short tc) {
        EvolutionLoot::Drop(i, game, &boss, &mercenary, tc, 1, 2, 3, 4, 5, 6, Claimed, Victory);
    };
    // Both Excel variants and packed game tables can have different absolute
    // row numbers. Only offsets from this monster's native TC are stable.
    for (unsigned base : {1020u, 2431u}) {
        claimedBits = 0;
        for (unsigned i = 0; i < 6; ++i) {
            expectedBoss = i;
            const auto tc = static_cast<unsigned short>(base + (i == 5 ? 10 : i));
            const unsigned proof = base + 11 + i;
            calls.clear();
            drop(i, tc);
            drop(i, tc); // a separate kill after a missed pickup
            claimedBits |= 1u << i;
            drop(i, tc);
            assert(calls.size() == 2 && calls[0] == proof && calls[1] == proof);
        }
    }
    calls.clear();
    drop(6, 1020);
    drop(0, 0);
    drop(2, 65535);
    assert(calls.empty()&&victories==24);
    std::puts("PASS: six proof offsets, independent claim bits, missed pickup retry, native killer and arguments, invalid TC rejection.");
    return 0;
}
