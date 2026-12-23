#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <atomic>
#include "../local_player.h"

// The Atlas owns character selection. Keep the game-thread lookup free of
// UI handles, disk access, and dependencies on the Atlas binary at link time.
namespace OrbChoice {
using Getter = unsigned(__cdecl*)(unsigned,unsigned) noexcept;
inline unsigned Query(unsigned player,unsigned id) noexcept {
    static std::atomic<Getter> cached{};
    auto query=cached.load();
    if(!query){
        HMODULE module{};
        if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_PIN,L"d2rl-astral-workshop.dll",&module))return 0;
        query=reinterpret_cast<Getter>(GetProcAddress(module,"WorkshopEvolutionV1"));
        if(!query)return 0;
        cached.store(query);
    }
    return query(player,id);
}
inline bool Claimed(unsigned bossIndex) noexcept {
    return bossIndex<6 && (Query(~0u,~0u)&(1u<<bossIndex));
}
// Only the guarded reward path emits this event. This uses the local player
// even when a mercenary or pet got the last hit.
inline void Victory(unsigned bossIndex) noexcept {
    const unsigned player=WorkshopPlayer::Id.load();
    if(player==~0u||bossIndex>=6)return;
    using Notify=void(__cdecl*)(unsigned,unsigned) noexcept;
    HMODULE module{};
    if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_PIN,L"d2rl-astral-workshop.dll",&module))return;
    if(auto notify=reinterpret_cast<Notify>(GetProcAddress(module,"WorkshopEvolutionVictoryV1")))
        notify(player,bossIndex);
}
inline bool Active(void* player,unsigned skill) noexcept {
    auto* unit=static_cast<unsigned*>(player);
    return unit && unit[0]==0 && unit[2]!=~0u && skill<65536 && Query(unit[2],skill)==1;
}
inline unsigned Read(void* player) noexcept {return Active(player,64)?1u:0u;}
}
