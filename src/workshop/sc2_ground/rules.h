#pragma once
#include <algorithm>
#include <cstdint>
#include <cmath>
namespace SC2Ground {
enum class Kind { Queen,Ravager,Lurker,Infestor,SwarmHost,Locust,Zealot,Adept,Stalker,Sentry,HighTemplar,DarkTemplar,Archon,Immortal,Colossus,Disruptor,Unknown,Ultralisk };
inline bool Protoss(Kind k){return k>=Kind::Zealot&&k<=Kind::Disruptor;}
inline unsigned Cooldown(Kind k){switch(k){case Kind::Queen:return 125;case Kind::Ravager:return 150;case Kind::Lurker:return 50;case Kind::Infestor:return 200;case Kind::SwarmHost:return 200;case Kind::Zealot:return 125;case Kind::Adept:return 175;case Kind::Stalker:return 150;case Kind::Sentry:return 175;case Kind::HighTemplar:return 200;case Kind::DarkTemplar:return 100;case Kind::Archon:return 60;case Kind::Immortal:return 250;case Kind::Colossus:return 75;case Kind::Disruptor:return 225;default:return 100;}}
inline unsigned AttackInterval(Kind k){return Protoss(k)?Cooldown(k)*4/5:Cooldown(k);}
inline unsigned ScaledCooldown(unsigned frames,int fcr){return unsigned(std::max<int64_t>(1,(int64_t(frames)*100+std::max(0,fcr)+99)/(100+int64_t(std::max(0,fcr)))));}
inline int SpellDamage(int level){return std::clamp(8+std::clamp(level,1,200)*2,10,408);}
constexpr unsigned LocustLifetime=300,LocustCap=4,StormDuration=100;
// Vel=8, native server speed=6 path units/frame; 16 path units per tile.
inline unsigned EchoFrames(int dx,int dy){return unsigned(std::clamp(int(std::ceil(std::hypot(double(dx),double(dy))*16.0/6.0)),1,100));}
struct Burrow {enum Phase {Surface,Digging,Buried,Rising};Phase phase=Surface;unsigned until=0;int step(unsigned now,bool target){
 if(phase==Surface&&target){phase=Digging;until=now+35;return 1;}
 if(phase==Digging&&now>=until){phase=Buried;return 2;}
 if(phase==Buried&&!target){phase=Rising;until=now+30;return 3;}
 if(phase==Rising&&now>=until){phase=Surface;return 4;}return 0;}
 bool attacks()const{return phase==Buried;}
 bool rooted()const{return phase!=Surface;}
};
struct Shield {int value=0,maximum=0;unsigned hit=0,nextRegen=0;
 void init(int hp){maximum=std::max(0,hp/4);value=maximum;}
 int absorb(int damage,unsigned now){if(damage<=0)return damage;hit=now;int used=std::min(value,damage);value-=used;return damage-used;}
 void regen(unsigned now){if(now-hit<175||now<nextRegen)return;value=std::min(maximum,value+std::max(1,maximum/20));nextRegen=now+25;}
};
inline unsigned SpawnBudget(unsigned living){return living>=LocustCap?0:std::min(2u,LocustCap-living);}
inline bool ExpireChild(unsigned now,unsigned until,bool ownerAlive){return now>=until||!ownerAlive;}
}
