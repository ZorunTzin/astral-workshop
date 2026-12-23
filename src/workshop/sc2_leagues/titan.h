#pragma once
#include "titan_visuals.h"
#include "evolution_loot.h"
#include "../combat/elite_boss_classes.h"
#include "titan_normals.h"

// One encounter per offline game. Only native IDs cross ticks. The four
// seconds after Time Reversal commits cannot themselves be interrupted.
namespace Titan {
using Council::squared;
using Council::towards;
constexpr int Area=175, Boss=1880, Echo=1881, Skill=416;
constexpr float turn=6.28318530718f;
constexpr unsigned intro=3*second;
struct Mirror {unsigned id=0,expires=0;};
struct Battle {
 void* game=nullptr;
 unsigned last=0,player=0,boss=0,start=0,absent=0,missing=0;
 int phase=0,hp=fullLife,saved=0;
 bool victory=false,paid=false,dead=false,failed=false;
 unsigned killedAt=0,freeAt=0,stepAt=0,targetAt=0,meleeAt=0,rewind=0,drain=0,drainEnd=0;
 unsigned next[std::size(spells)]{};
 Point place=center,anchor{};
 Mirror echoes[2]{};
 Shape cast{};
 std::vector<Shape> pending,tails;
 bool vulnerable(unsigned now)const{
  return phase&&boss&&!failed&&!victory&&now>=start&&now-start<duration;
 }
};
inline Battle state;
inline bool actor(void* u){return SC2League::Same(u,Boss)||SC2League::Same(u,Echo);}
inline void* find(unsigned id,int cls){
 auto* u=id&&Curses::Find?Curses::Find(state.game,1,id):nullptr;
 return SC2League::Same(u,cls)&&Arena::Level(u)==Area?u:nullptr;
}
inline void retire(unsigned id,int cls){
 if(id)Domain::f.remnants.push_back({id,cls,state.last});
}
inline void retireMirrors(){
 for(auto& q:state.echoes){retire(q.id,Echo);q={};}
}
inline void stop(){
 auto& s=state;
 retireMirrors();
 s.cast={};s.pending.clear();s.tails.clear();s.rewind=s.drain=0;
 Arena::SealPortal::TitanLocked=false;
}
inline void tail(Effect k,Point a,Point b,float radius,unsigned ticks){
 auto& s=state;
 if(s.tails.size()<40)s.tails.push_back({k,a,b,radius,s.last,s.last+ticks});
}
inline void extra(Effect k,Point at,float r,unsigned lead){
 auto& s=state;
 s.pending.push_back({k,at,at,r,s.last,s.last+lead,0,true});
 Throne::warn();
}
inline void (*cue)(unsigned phase)=[](unsigned n){
 // The final line also plays for an early player death. Use the other
 // waveaudio device for the glove so casting the charm cannot cut off speech.
 if(n==1||n==6)Throne::stopVoice();
 switch(n){
  case 1:Throne::voice(L"titan-opening.wav");break;
  case 2:Throne::voice(L"titan-space.wav");break;
  case 3:Throne::voice(L"titan-reality.wav");break;
  case 4:case 5:case 7:Throne::voice(L"titan-gauntlet.wav",true);break;
  case 6:Throne::voice(L"titan-defeat.wav");break;
 }
};
inline void stone(int phase){
 auto& s=state;
 s.phase=phase;
 auto pylon=polar(center,60,turn*((phase-1)/6.f-.375f));
 tail(Ascend,pylon,s.place,4,30);
 if(cue)cue(phase);
}
inline Point safe(Point pt,float r=48){
 return inside(pt,center,r)?pt:towards(center,pt,r);
}
inline bool move(void* u,Point pt){
 if(!u||!Amazon::Relocate||!inside(pt,center,51))return false;
 auto* room=League::RoomAt(SoulHarvest::Room(u),pt.x,pt.y);
 if(!room||League::RoomArea(room)!=Area)return false;
 Amazon::Relocate(state.game,u,nullptr,pt.x,pt.y,0,0);
 return inside(pos(u),pt,2);
}
inline void* spawn(void* player,int cls,Point goal){
 auto& s=state;
 for(int k=0;k<8;++k){
  auto at=safe(k?polar(goal,float(3+k/2),k*2.4f):goal);
  auto* room=League::RoomAt(SoulHarvest::Room(player),at.x,at.y);
  if(!room||League::RoomArea(room)!=Area)continue;
  auto* u=MonsterRuntime::Spawn(s.game,room,at.x,at.y,cls,1,-1,0);
  if(!u)continue;
  if(Arena::Level(u)!=Area||!inside(pos(u),center,52)){retire(Barbarian::Id(u),cls);continue;}
  Ramp::SetUnit(u,12,120,0);Ramp::SetUnit(u,74,0,0);
  Ramp::SetUnit(u,67,cls==Boss?55:82,0);Ramp::SetUnit(u,68,75,0);
  if(cls==Echo)Ramp::SetUnit(u,13,0,0);
  Domain::syncLife(u,fullLife,s.hp);
  return u;
 }
 return nullptr;
}
inline bool block(void* u,void* packet){
 if(!actor(u))return false;
 if(packet){AuraFeatures::ScaleResolvedDamage(packet,0,1);Domain::clearFatal(packet);}
 return true;
}
inline void incoming(void* a,void* v,void* packet){
 if(!packet||block(v,packet))return;
 // A1/A2 are gestures. Only our single, telegraphed impact should hurt.
 if(actor(a)&&!Domain::strike&&Domain::activeBurn!=packet){AuraFeatures::ScaleResolvedDamage(packet,0,1);Domain::clearFatal(packet);}
}
inline void amplify(void* a,void* v,void* packet){
 if(!packet||!Curses::Player(a)||!Curses::Monster(v)||Domain::activeBurn==packet||actor(v))return;
 int bonus=std::clamp(Ramp::GetUnit(a,251,13),0,20);
 if(!bonus)return;
 AuraFeatures::ScaleResolvedDamage(packet,100+bonus,100);
 if(Barbarian::ReadDamage(packet,0x134)>=Ramp::GetUnit(v,6,0))
  static_cast<unsigned char*>(packet)[4]|=2;
}
inline void fatal(void* g,void* killer,void* v,int loss){
 if(!Curses::OriginalDamage||loss<=0)return;
 alignas(8) unsigned char packet[0x180]{};packet[4]=3;
 std::memcpy(packet+0x20,&loss,4);std::memcpy(packet+0x134,&loss,4);
 auto* prev=Domain::activeBurn;Domain::activeBurn=packet;
 ++Curses::ProcDepth;Curses::OriginalDamage(g,killer,v,packet);--Curses::ProcDepth;
 Domain::activeBurn=prev;
}
// A Purge collision can interrupt once. Subsequent burn ticks never
// suppress another spell. A mirror consumes the bolt, but does not burn.
inline bool impact(void* g,unsigned player,void* u){
 auto& s=state;
 unsigned now=Ramp::Frame(g);
 if(g!=s.game||s.player!=player||!s.vulnerable(now)||Arena::Level(u)!=Area)return false;
 if(SC2League::Same(u,Echo)){
  for(auto& m:s.echoes)if(m.id&&m.id==Barbarian::Id(u)){
   if(now<m.expires)extra(Shatter,pos(u),shatterHit.radius,shatterHit.lead);
   retire(m.id,Echo);m={};break;
  }
  return false;
 }
 if(!SC2League::Same(u,Boss)||Barbarian::Id(u)!=s.boss)return false;
 if(s.cast.warning&&now<s.cast.end){
  s.cast={};s.freeAt=now+14;
  tail(Disrupt,pos(u),pos(u),6,17);
 }
 return true;
}
inline bool purgeTick(void* g,void* p,void* u,int damage){
 auto& s=state;
 if(g!=s.game||damage<=0||!s.vulnerable(Ramp::Frame(g))||!SC2League::Same(u,Boss)||
    Barbarian::Id(u)!=s.boss||!Curses::Player(p)||Barbarian::Id(p)!=s.player||
    Arena::Level(p)!=Area||Arena::Level(u)!=Area||!MonsterRuntime::Living(p)||!MonsterRuntime::Living(u))return false;
 int loss=std::min(s.hp,damage*256);
 s.hp-=loss;
 if(s.hp){
  Domain::syncLife(u,fullLife,s.hp);
  if(SoulHarvest::Refresh)SoulHarvest::Refresh(u);
 }else{
  s.victory=true;s.killedAt=s.last;stop();
  Domain::syncLife(u,fullLife,loss);
  fatal(g,p,u,loss);
 }
 return true;
}
inline void death(void* g,unsigned id,int cls){
 if(g==state.game&&cls==Boss&&id==state.boss&&state.victory)state.dead=true;
}
inline bool loot(void* g,void* u,void* k,unsigned short tc,uintptr_t a,uintptr_t b,uintptr_t c,uintptr_t d,uintptr_t e,uintptr_t f){
 if(!actor(u))return false;
 auto& s=state;
 if(g==s.game&&SC2League::Same(u,Boss)&&s.boss==Barbarian::Id(u)&&s.victory&&!s.failed&&!s.paid&&tc&&MonsterRuntime::OriginalDrop){
  s.paid=true;
  MonsterRuntime::OriginalDrop(g,u,k,tc,a,b,c,d,e,f);
  EvolutionLoot::Drop(EvolutionLoot::Thanos,g,u,k,tc,a,b,c,d,e,f);
 }
 return true;
}
inline void finish(void* p){
 auto& s=state;
 if(s.dead||s.last-s.killedAt<12||!Barbarian::ModeInfo||!Barbarian::ModeChange)return;
 auto* b=find(s.boss,Boss);if(!b)return;
 auto mode=static_cast<unsigned*>(b)[3];
 if(!mode||mode==12)return;
 alignas(8) unsigned char info[0x80]{};
 Barbarian::ModeInfo(b,0,info);std::memcpy(info+0x10,&p,8);s.killedAt=s.last;
 Barbarian::ModeChange(s.game,info,0);
}
#include "titan_combat.h"
#include "titan_snap.h"
} // Titan
