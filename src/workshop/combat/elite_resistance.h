#pragma once
#include "elite_boss_classes.h"
namespace EliteResistance {
// Event bosses only. Ordinary bosses, adds and the King's echoes retain their own rules.
inline bool Uberboss(int cls){
 return cls==Titan::Boss||cls==Titan::Echo||cls==Domain::Boss||cls==Swarm::Queen||cls==Council::Knight||cls==Council::Crypt||
        cls==Council::Lich||cls==Throne::King||Throne::introClass(cls);
}
inline int Reduction(void* u){
 if(!Curses::Monster(u))return 0;
 int cls=static_cast<int*>(u)[1];
 if(Uberboss(cls))return 100;
 if(std::find(std::begin(BossClasses),std::end(BossClasses),cls)!=std::end(BossClasses))return 75;
 unsigned rank=MonsterModifiersNative::Rank(u);
 if(rank&4)return 25;
 return (rank&(2|8))?50:0;
}
inline int Scale(void* u,int amount){return int(std::int64_t(std::max(0,amount))*(100-Reduction(u))/100);}
}
extern "C" {
 inline void* WorkshopCrushingResistanceResume=nullptr;
 void WorkshopCrushingResistanceHook();
 int WorkshopCrushingResistanceScale(void* u,int amount) noexcept {
  const int loss=EliteResistance::Scale(u,amount);
  // Crushing Blow subtracts HP separately. Bleed and Open Wounds already pass
  // through either a resolved hit or a regeneration event.
  return MercenaryDefense::Hireling(nullptr,u)?loss/2:loss;
 }
}
namespace EliteResistance {
inline bool Install(const D2RL::PluginContext* c){
 // Native CB has already handled proc chance, ranged attacks, player count,
 // boss divisor and physical resistance. Scale only that resulting HP loss once.
 const unsigned char expected[]={0x44,0x2b,0xe7,0x33,0xdb,0x45,0x85,0xe4,0x48,0x8b,0xce,0x41,0x0f,0x4f,0xdc};
 auto hook=D2RL::MakeInlineHook(0x581e38,expected,sizeof(expected),reinterpret_cast<void*>(WorkshopCrushingResistanceHook),&WorkshopCrushingResistanceResume);
 if(!c->api->installInlineHook(c,&hook))return false;
 Curses::AilmentImmune=Uberboss;Barbarian::ScaleBleed=Scale;Curses::ScaleOpenWounds=Scale;
 c->LogInfo("Elite ailments: champions -25%, uniques/superuniques -50%, ordinary bosses -75%; Uberbosses immune to Crushing Blow, Bleed, Open Wounds and Impale; native CB modifiers retained, one additional reduction.");return true;
}
}
