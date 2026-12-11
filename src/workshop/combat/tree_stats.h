#pragma once
#include "paragon_bridge.h"
#include <algorithm>
#include <cstdint>
namespace TreeStats {
constexpr int Stat=251;
enum Channel {Cooldown=0,Trap=1,Bleed=2,BleedDuration=3,Splash=5,SplashRadius=6};
inline int Value(void* unit,int channel){return (unit&&Ramp::GetUnit?std::max(0,Ramp::GetUnit(unit,Stat,channel)):0)+(channel==Bleed?ParagonBridge::Bonus(unit,16):0);}
inline int Recover(int frames,int rate){return frames>0?std::max(1,int(std::int64_t(frames)*100/(100+std::int64_t(std::max(0,rate))))):0;}
inline int Duration(void* unit,int frames){return Recover(frames,Value(unit,Cooldown));}
inline int Increase(int value,int percent){return int(std::clamp<std::int64_t>(std::int64_t(value)*(100+std::int64_t(percent))/100,0,0x1fffffff));}
}
