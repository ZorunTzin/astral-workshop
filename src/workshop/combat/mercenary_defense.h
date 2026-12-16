#pragma once
#include "mercenary_classes.h"

namespace MercenaryDefense {
inline bool Hireling(void* game,void* unit) noexcept {
 if(!Curses::Monster(unit)||!MercenaryClass(static_cast<unsigned*>(unit)[1]))return false;
 if(!game&&Curses::Game)game=Curses::Game(unit);
 if(game&&Curses::Owner&&Curses::Find)return Curses::Player(Curses::SkeletonOwner(game,unit));
 return Curses::MinionOwner&&Curses::Player(Curses::MinionOwner(unit));
}

// The resolved-hit callback sees the packet used for HP subtraction. The
// earlier hit-reaction callback can see a copy. Do not apply this in both.
inline void Resolved(void* game,void* defender,void* packet) noexcept {
 if(!packet||!Hireling(game,defender))return;
 auto* bytes=static_cast<unsigned char*>(packet);
 int total=Barbarian::ReadDamage(packet,0x134);
 if(total<=0)return;
 // Direct components and the authoritative sum. Burn/poison rates, timers and
 // leech metadata stay intact. Periodic life loss is handled at regeneration.
 for(unsigned off:{0x18u,0x20u,0x2cu,0x30u,0x34u,0x134u}){
  int value=Barbarian::ReadDamage(packet,off);
  if(value>0){value/=2;std::memcpy(bytes+off,&value,4);}
 }
 if(total/2<Ramp::GetUnit(defender,6,0))bytes[4]&=0xfd;
}

// Life drain uses the regeneration event instead of the resolved-hit callback.
// Offset half the negative rate for this event only, leaving healing untouched.
inline bool Regen(void* game,void* unit,int a,int b) noexcept {
 if(!game||!Hireling(game,unit)||!Ramp::OriginalRegen||!Ramp::OriginalList||
    !Ramp::Get||!Curses::BaseGet||!Curses::Find)return false;
 const int base=Curses::BaseGet(unit,74,0);
 int64_t drain=std::max<int64_t>(0,-int64_t(base));
 for(int state:{2,9,19,62,115}){
  if(void* list=Ramp::OriginalList(unit,state))
   drain+=std::max<int64_t>(0,-int64_t(Ramp::Get(Ramp::Version(game),list,74,0)));
 }
 // Include unlabelled negative regeneration without counting a listed rate twice.
 drain=std::max(drain,-int64_t(Ramp::GetUnit(unit,74,0)));
 if(!drain)return false;
 const auto id=Barbarian::Id(unit);
 const int adjusted=int(std::min<int64_t>(0x7fffffff,int64_t(base)+(drain+1)/2));
 Ramp::SetUnit(unit,74,adjusted,0);
 Ramp::OriginalRegen(game,unit,a,b);
 if(Curses::Find(game,1,id)==unit)Ramp::SetUnit(unit,74,base,0);
 return true; // Native regen already scheduled its successor.
}
}
