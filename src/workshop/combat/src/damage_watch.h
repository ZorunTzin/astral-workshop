#pragma once
#include <array>
#include <cstdint>
namespace DamageWatch {
struct Observation {bool valid=false;int hp=0;std::uint64_t recorded=0;std::array<std::int64_t,9> weights{};};
inline Observation (*Begin)(void*,void*,void*,bool)=nullptr;
inline void (*End)(void*,void*,const Observation&)=nullptr;
}
