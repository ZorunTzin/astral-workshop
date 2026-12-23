#pragma once
#include "orb_choice.h"

// Extend the real player cast after its native detonation. The original orb,
// its trail, its nova and the skill's mana/cooldown are never replaced.
namespace FrozenOrb {
constexpr unsigned Invalid = 0xffffffffu;
constexpr int Skill = 64, Orb = 260, Bolt = 261, Nova = 262;
constexpr int Core = 1186;
constexpr unsigned Galaxy = 1, Duration = 100;
constexpr double Tau = 6.283185307179586;

struct Flight {
    unsigned id = Invalid, owner = Invalid, start = 0;
    int level = 0, area = 0, x = 0, y = 0;
    bool landed = false;
};
struct Pool {
    unsigned owner = Invalid, core = Invalid, start = 0, waves = 0;
    int level = 0, area = 0, x = 0, y = 0;
};
inline std::array<Flight, 64> Flights{};
inline std::array<Pool, 16> Pools{};
inline void* Session = nullptr;
inline unsigned LastFrame = 0, CastLogs = 0, ImpactLogs = 0, SessionKey = 0;

inline bool Reset(void* game) noexcept {
    const auto key=WorkshopPlayer::SessionKey.load();
    if (SessionKey!=key || !WorkshopPlayer::Current(key)) {
        Flights={};Pools={};Session=nullptr;SessionKey=key;
        if (!WorkshopPlayer::Current(key)) return false;
    }
    const unsigned now = Ramp::Frame(game);
    if (game != Session || now < LastFrame) {
        Flights = {};
        Pools = {};
        Session = game;
        CastLogs = ImpactLogs = 0;
    }
    LastFrame = now;
    return true;
}
inline bool Is(void* unit, unsigned cls) noexcept {
    const auto* u = static_cast<unsigned*>(unit);
    return u && u[0] == 3 && u[1] == cls;
}
inline void Position(Flight& f, void* missile) noexcept {
    const int x = Amazon::X(missile), y = Amazon::Y(missile);
    if (x > 0 && y > 0) { f.x = x; f.y = y; }
}
inline Flight* Tracked(void* missile) noexcept {
    if (Is(missile, Orb)) {
        const unsigned id = Barbarian::Id(missile);
        for (auto& f : Flights) if (f.id == id && !f.landed) return &f;
    }
    return nullptr;
}
inline void BeforeTick(void* game, void* missile) noexcept {
    if (game == Session && WorkshopPlayer::Current(SessionKey)) if (auto* f = Tracked(missile)) Position(*f, missile);
}
inline void Created(void* game, void* raw, void* missile,
                    unsigned (*readChoice)(void*) noexcept = &OrbChoice::Read) noexcept {
    if (!raw || !missile || !game) return;
    const auto& p = *static_cast<Pulse::Params*>(raw);
    if (p.missile == Nova) {
        // All of the native nova's missiles describe the same explosion.
        if (game != Session || !WorkshopPlayer::Current(SessionKey)) return;
        auto* f = Tracked(p.origin);
        if (!f) f = Tracked(Amazon::CurrentHitMissile);
        if (f) { Position(*f, missile); f->landed = true; }
        return;
    }
    if (p.missile != Orb || !Is(missile, Orb) || !Curses::Player(p.owner)) return;
    const unsigned choice = readChoice(p.owner);
    if (choice != Galaxy) return;
    if(!Reset(game))return;
    const int used = Barbarian::UsedSkill(p.owner);
    const unsigned mode = static_cast<unsigned*>(p.owner)[3];
    if (Ramp::Log && CastLogs++ < 10) {
        char text[180]{};
        std::snprintf(text, sizeof(text),
            "Frozen Orb: skill=%d level=%d active=%d mode=%u choice=%u proc=%d",
            p.skill, p.level, used, mode, choice, int(Curses::ProcDepth));
        Ramp::Log(text);
    }
    // Exclude weapon procs (Rift / Voice of Reason). A cast animation can
    // still be active when the engine has already cleared the used-skill slot.
    const bool direct = used == Skill || (used == 0 && mode == 10 && p.skill == Skill);
    if (!direct || (p.skill > 0 && p.skill != Skill) || p.level < 1 ||
        (p.origin && p.origin != p.owner) || Curses::ProcDepth || AuraBuffs::ItemCall ||
        Amazon::CurrentHitMissile || PoeMythicals::CastDepth || PoeMythicals::ExtraSpawn ||
        PoeMythicals::ReturnSpawn) return;
    const unsigned id = Barbarian::Id(missile);
    for (const auto& f : Flights) if (f.id == id) return;
    for (auto& f : Flights) if (f.id == Invalid) {
        f = {id, Barbarian::Id(p.owner), Ramp::Frame(game), p.level,
             Barbarian::AuraArea ? Barbarian::AuraArea(p.owner) : 0};
        Position(f, missile);
        return;
    }
}

inline void* Spawn(void* game, void* owner, int cls, int level, int x, int y, double angle) {
    if(!WorkshopPlayer::Current(SessionKey))return nullptr;
    Pulse::Params p{};
    p.flags = 0x21;
    p.owner = p.origin = owner;
    p.missile = cls;
    p.skill = Skill;
    p.level = level;
    p.x = x; p.y = y;
    p.targetX = x + int(std::lround(100 * std::cos(angle)));
    p.targetY = y + int(std::lround(100 * std::sin(angle)));
    // Only the original Orb, its trail and its own nova participate in
    // item projectile hooks. Do not copy the 64 extra bolts again via Nimis.
    auto* m = Pulse::OriginalCreate(game, &p);
    // Only the stationary core uses ClientSend. Publish each native
    // frozenorbbolt at its actual position without replaying the skill.
    if (m && cls == Bolt && Amazon::PublishMissiles && WorkshopPlayer::Current(SessionKey)) {
        void* shots[] = {m};
        Amazon::PublishMissiles(m, shots, 1, m, nullptr, 0);
    }
    return m;
}
inline void Cancel(void* game, Pool& pool) {
    const unsigned core = pool.core;
    pool = {};
    if (!WorkshopPlayer::Current(SessionKey) || core == Invalid || !Barbarian::DeleteUnit || !Barbarian::RoomDelete || !SoulHarvest::Room) return;
    auto* m = Curses::Find(game, 3, core);
    if (!Is(m, Core)) return;
    if (auto* room = SoulHarvest::Room(m)) Barbarian::RoomDelete(room, 3, core);
    Barbarian::DeleteUnit(game, m);
}
inline void Land(void* game, void* owner, const Flight& f, unsigned now) {
    if (f.x <= 0 || f.y <= 0) return;
    if (Ramp::Log && ImpactLogs++ < 10) {
        char text[160]{};
        std::snprintf(text, sizeof(text), "Frozen Galaxy: impact=(%d,%d) age=%u nova=%d",
                      f.x, f.y, now - f.start, int(f.landed));
        Ramp::Log(text);
    }
    for (auto& pool : Pools) if (pool.owner == f.owner) Cancel(game, pool);
    for (auto& pool : Pools) if (pool.owner == Invalid) {
        auto* core = Spawn(game, owner, Core, f.level, f.x, f.y, 0.0);
        if (Is(core, Core)) pool = {f.owner, Barbarian::Id(core), now, 0, f.level, f.area, f.x, f.y};
        return;
    }
}
inline void* Caster(void* game, unsigned id, int area) {
    if(!WorkshopPlayer::Current(SessionKey))return nullptr;
    auto* owner = Curses::Find(game, 0, id);
    if (!Curses::Player(owner) || AuraBuffs::Dead(owner)) return nullptr;
    if (area && Barbarian::AuraArea && Barbarian::AuraArea(owner) != area) return nullptr;
    return owner;
}
inline void Frame(void* game) {
    if (!game || !Curses::Find || !Pulse::OriginalCreate) return;
    if(!Reset(game))return;
    const unsigned now = Ramp::Frame(game);
    for (auto& f : Flights) {
        if (f.id == Invalid) continue;
        auto* owner = Caster(game, f.owner, f.area);
        if (!owner || now - f.start > 75) { f = {}; continue; }
        // Frozen Orb has a special movement handler. Poll as well as sampling
        // native ticks, so even a wall hit without a nova uses the last valid
        // position. Never retain or dereference a removed missile pointer.
        if (!f.landed) {
            auto* m = Curses::Find(game, 3, f.id);
            if (Is(m, Orb)) { Position(f, m); continue; }
            if (now == f.start) continue;
        }
        const Flight impact = f;
        f = {};
        Land(game, owner, impact, now);
    }
    for (auto& pool : Pools) {
        if (pool.owner == Invalid) continue;
        auto* owner = Caster(game, pool.owner, pool.area);
        if (!owner) { Cancel(game, pool); continue; }
        const unsigned age = now - pool.start;
        // Exactly 8 half-second waves over 100 frames. Compare twice the
        // elapsed frames to avoid accumulating half-frame rounding error.
        // Fire at impact as well: cooldown reduction can put the next
        // detonation less than half a second after this one.
        if (age < Duration && pool.waves < 8 && 2 * age >= 25 * pool.waves) {
            const double phase = pool.waves++ * Tau / 64;
            for (int i = 0; i < 8; ++i)
                Spawn(game, owner, Bolt, pool.level, pool.x, pool.y, phase + i * Tau / 8);
        }
        if (age >= Duration) pool = {}; // Native core has Range=100.
    }
}
} // namespace FrozenOrb
