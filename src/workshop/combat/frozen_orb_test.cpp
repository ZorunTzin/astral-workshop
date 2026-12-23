#define main OriginalAuraTest
#include "aura_test.cpp"
#undef main
#include <set>

namespace {
struct Shot { unsigned frame; Pulse::Params p; };
std::vector<Shot> shots;
std::map<unsigned, Unit> missiles;
unsigned extraCallbacks = 0, nextId = 200, selected = 0, publications = 0, deletions = 0;
short used = 64;
void* row = &used;
void* skillList[4] = {nullptr, nullptr, nullptr, &row};

unsigned ReadChoice(void*) noexcept { return selected; }
void Created(void* g, void* p, void* m) noexcept {
    const auto cls=static_cast<Pulse::Params*>(p)->missile;
    if(cls==FrozenOrb::Bolt||cls==FrozenOrb::Core)++extraCallbacks;
    FrozenOrb::Created(g, p, m, ReadChoice);
}
void SetCaster(Unit& unit) {
    unit.type = 0; unit.cls = 1; unit.mode = 10;
    unit.stats[6] = 100 * 256;
    void* list = skillList;
    std::memcpy(reinterpret_cast<unsigned char*>(&unit) + 0x100, &list, 8);
}
Unit* Missile(unsigned cls, int x, int y) {
    const unsigned id = nextId++;
    Unit& m = missiles[id];
    m.type = 3; m.cls = cls; m.id = id;
    m.x = x; m.y = y;
    return &m;
}
Unit* Cast(unsigned choice, Unit& u = player, int skill = 64) {
    selected = choice;
    auto* orb = Missile(FrozenOrb::Orb, u.x, u.y);
    Pulse::Params p{};
    p.owner = p.origin = &u; p.skill = skill; p.level = 27; p.missile = FrozenOrb::Orb;
    p.targetX = 999; p.targetY = 888; // cursor never determines the explosion
    assert(Curses::FilterFire(game, &p));
    Curses::TagFire(game, &p, orb);
    return orb;
}
void Explode(Unit* orb, int x, int y) {
    Pulse::Params p{};
    p.origin = orb; p.missile = FrozenOrb::Nova;
    for (int i = 0; i < 16; ++i) Curses::TagFire(game, &p, Missile(FrozenOrb::Nova, x, y));
}
void At(unsigned frame) { Frame(frame); FrozenOrb::Frame(game); }
}

int main() {
    OriginalAuraTest();
    SetCaster(player);
    Curses::X = [](void* u) { return static_cast<Unit*>(u)->x; };
    Curses::Y = [](void* u) { return static_cast<Unit*>(u)->y; };
    Curses::Find = [](void*, int type, unsigned id) -> void* {
        if (type == 0 && id == player.id) return &player;
        if (type == 3 && missiles.count(id)) return &missiles.at(id);
        return nullptr;
    };
    Barbarian::AuraArea = [](const void* u) noexcept { return static_cast<const Unit*>(u)->room; };
    SoulHarvest::Room = [](void* u) -> void* { return u; };
    Barbarian::RoomDelete = [](void*, unsigned type, unsigned id) {
        assert(type == 3 && missiles.at(id).cls == FrozenOrb::Core);
    };
    Barbarian::DeleteUnit = [](void*, void* m) {
        assert(FrozenOrb::Is(m, FrozenOrb::Core));
        missiles.erase(Barbarian::Id(m)); ++deletions;
    };
    Curses::AdditionalMissileCreated = Created;
    Pulse::FilterCreate = Curses::FilterFire;
    Pulse::AfterCreate = Curses::TagFire;
    Pulse::OriginalCreate = [](void* g, void* raw) -> void* {
        auto& p = *static_cast<Pulse::Params*>(raw);
        assert(p.flags == 0x21 && p.owner == &player && p.origin == p.owner);
        assert(!p.target && p.skill == 64 && p.level == 27);
        shots.push_back({Ramp::Frame(g), p});
        return Missile(p.missile, p.x, p.y);
    };
    Amazon::PublishMissiles = [](void* u, void** m, unsigned char n, void* src, void* target, unsigned short token) {
        assert(n == 1 && u == *m && src == u && FrozenOrb::Is(u, FrozenOrb::Bolt));
        assert(!target && !token); ++publications;
    };

    // Vanilla, other skills, monsters, normal attacks with item procs and
    // scripted casts do not register an evolution.
    At(100);
    Explode(Cast(0), 26, 22);
    Explode(Cast(1, player, 77), 26, 22);
    Explode(Cast(1, mercenary), 26, 22);
    used = 0; player.mode = 7; Explode(Cast(1), 26, 22);
    used = 64; player.mode = 10;
    ++Curses::ProcDepth; Explode(Cast(1), 26, 22); --Curses::ProcDepth;
    AuraBuffs::ItemCall=true;Explode(Cast(1),26,22);AuraBuffs::ItemCall=false;
    ++PoeMythicals::CastDepth;Explode(Cast(1),26,22);--PoeMythicals::CastDepth;
    Amazon::CurrentHitMissile=Missile(25,26,22);Explode(Cast(1),26,22);Amazon::CurrentHitMissile=nullptr;
    Pulse::Params foreign{};foreign.owner=&player;foreign.origin=&mercenary;
    foreign.skill=64;foreign.level=27;foreign.missile=FrozenOrb::Orb;
    auto* secondary=Missile(FrozenOrb::Orb,26,22);Created(game,&foreign,secondary);
    assert(!FrozenOrb::Tracked(secondary));
    At(101);
    assert(shots.empty());

    // One nova of 16 children -> exactly one stationary core. Choice is
    // captured at cast time, even if changed while the orb is in flight.
    auto* first = Cast(1);
    selected = 0;
    At(105);
    Explode(first, 31, 24);
    At(106);
    assert(shots.size() == 9 && shots.front().p.missile == FrozenOrb::Core);
    std::set<std::pair<int, int>> directions;
    for (unsigned frame = 107; frame <= 215; ++frame) { At(frame); At(frame); }
    assert(shots.size() == 65 && publications == 64);
    for (unsigned i = 0; i < shots.size(); ++i) {
        const auto& s = shots[i];
        assert(s.p.x == 31 && s.p.y == 24);
        if (i == 0) continue;
        const unsigned wave = (i - 1) / 8;
        assert(s.frame == 106 + (25 * wave + 1) / 2 && s.p.missile == FrozenOrb::Bolt);
        directions.emplace(s.p.targetX, s.p.targetY);
    }
    assert(directions.size() == 64 && !deletions);

    // Wall hit without a sub-missile callback. Native movement can bypass
    // generic ticks. Fall back to the last observed position after removal.
    shots.clear();
    used = 0;
    auto* second = Cast(1);
    used = 64;
    second->x = 26; second->y = 23; At(216);
    const unsigned originalId = second->id;
    missiles.erase(originalId);
    At(217);
    assert(shots.size() == 9 && publications == 72 && shots.front().p.missile == FrozenOrb::Core);
    for (const auto& s : shots) assert(s.p.x == 26 && s.p.y == 23);
    auto* third = Cast(1);
    Explode(Missile(FrozenOrb::Orb, 42, 42), 42, 42); // unrelated nova
    At(218);
    assert(shots.size() == 9);

    // The hit hook can supply the parent when the native nova uses the
    // caster as its origin. Recast replaces just the previous visual.
    Amazon::CurrentHitMissile = third;
    Explode(&player, 32, 24);
    Amazon::CurrentHitMissile = nullptr;
    At(219);
    // A rapid recast still gets the first wave at impact.
    assert(deletions == 1 && shots.size() == 18 && shots.back().p.x == 32);
    Explode(Cast(1), 35, 29);
    At(220);
    assert(deletions == 2 && shots.size() == 27 && shots.back().p.x == 35);
    At(232);
    assert(shots.size() == 27);
    At(233);
    assert(shots.size() == 35 && shots.back().p.x == 35);
    player.room = 2;
    At(234);
    assert(deletions == 3);
    Explode(Cast(1), 31, 25);
    At(235);
    player.stats[6] = 0;
    At(236);
    assert(deletions == 4);
    player.stats[6] = 200;
    Explode(Cast(1), 31, 25);
    At(1); // new session, recycled game pointer
    At(150);
    assert(shots.size() == 44);
    // No Cancel/DeleteUnit or stale emissions when the UI sees a new
    // session between ticks but both the address and player ID are reused.
    Explode(Cast(1), 31, 25);
    At(151);
    const auto previous=shots.size(),deleted=std::size_t(deletions);
    assert(previous>44);
    using Kind=D2RL::Lifecycle::GameplayEventKind;
    for(auto k:{Kind::GameLeft,Kind::GameJoined,Kind::LocalPlayerReady}){
        D2RL::Lifecycle::GameplayEvent e{};e.kind=k;e.playerId=player.id;
        WorkshopPlayer::Event(nullptr,&e,nullptr);
    }
    At(170);
    assert(shots.size()==previous&&deletions==deleted);
    for(const auto& p:FrozenOrb::Pools)assert(p.owner==FrozenOrb::Invalid);
    assert(extraCallbacks==0); // Galaxy must not feed item multi-shot hooks.
    std::puts("PASS: direct Frozen Orb only, no duplicate Nimis volleys, native nova and wall endpoints, 8x8 rotating bolts, recast, area, death and session cleanup.");
    return 0;
}
