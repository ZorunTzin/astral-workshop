#pragma once
#include <algorithm>
#include <cstdint>

// The outdoor boss events share classes with League encounters, Trials
// and player summons. Match area AND class, never the canonical model alone.
namespace BossEvent {
constexpr bool member(int area,int cls){
 switch(area){
 case 171: // Stronghold defenders, Colossus, static defenses and Void Crystals
  return (cls>=1818&&cls<=1826)||cls==1799||(cls>=1803&&cls<=1805)||cls==1851||cls==1853;
 case 172: // Swarm, including a Host's native Locusts, Nydus, Tumor and Chamber
  return (cls>=1807&&cls<=1817)||cls==1790||cls==1806||cls==1856||cls==1857;
 case 173: // Road troops, raised skeletons/mages, factories, towers and pact ghouls
  return (cls>=1828&&cls<=1833)||(cls>=1859&&cls<=1861)||cls==1865;
 case 174: // Army of the Dead, plus native necromancer summons
  return (cls>=1874&&cls<=1877)||cls==1832||cls==1833;
 default:return false;
 }
}
inline bool enemy(void* game,void* unit){
 if(!game||!Arena::Level||!Curses::Monster(unit))return false;
 int cls=static_cast<int*>(unit)[1];
 if(cls<1790||cls>1877||!member(Arena::Level(unit),cls))return false;
 // Death nova can still hit after its source has died.
 return Ramp::GetUnit(unit,172,0)==0&&!Curses::Player(Curses::SkeletonOwner(game,unit));
}
constexpr int life(int hp){return int(std::min<int64_t>(0x7fffff00,2LL*hp));}
constexpr int damageFactor=3;
constexpr unsigned interval(unsigned frames){return (2*frames+1)/3;}
// AI and buildings are often polled every five frames. Carry a short
// polling delay forward instead of paying that delay on every cast.
// After time out of range, resume from now without catching up missed casts.
inline unsigned deadline(unsigned now,unsigned due,unsigned delay){
 return ((due&&now-due<5)?due:now)+delay;
}
struct Cadence {
 unsigned remainder=1;
 unsigned next(unsigned now,unsigned due,unsigned baseFrames){
  if(!due||now-due>=5)remainder=1;
  unsigned thirds=2*baseFrames+remainder;
  remainder=thirds%3;
  return deadline(now,due,thirds/3);
 }
};
constexpr int faster(int rate){return (3*rate+1)/2;}
inline void haste(void* u){
 // Velocity and FCR are additive percentages. Attack rate is absolute
 // for initialized actors, but may be unset for stationary objects.
 for(int stat:{67,68,105}){
  int value=Ramp::GetUnit(u,stat,0);
  int base=stat==68&&value>0?0:100;
  Ramp::SetUnit(u,stat,faster(base+value)-base,0);
 }
}
inline void lesserSummon(void* u,bool inheritedLife){
 if(!inheritedLife){
  int hp=life(Ramp::GetUnit(u,7,0));
  Ramp::SetUnit(u,7,hp,0);Ramp::SetUnit(u,6,hp,0);
 }
 Ramp::SetUnit(u,13,Ramp::GetUnit(u,13,0)/2,0);
 haste(u);
}
}
