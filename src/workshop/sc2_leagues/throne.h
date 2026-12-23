#pragma once
#include "throne_rules.h"
#include "throne_visuals.h"
#include "throne_tooltip.h"
#include "evolution_loot.h"
namespace Throne {
struct WinterAura {unsigned start,next,ready;};
inline std::unordered_map<unsigned,WinterAura> auras;
inline void reset(void* g,unsigned now){
 if(g!=state.game||now<state.last){
  present();state=Battle{};state.game=g;auras.clear();Arena::SealPortal::ThroneLocked=false;
 }
 state.last=now;
}
inline void crown(void* u,void* packet){
 if(!packet||!Curses::Player(u)||Domain::activeBurn==packet)return;
 int reduction=std::clamp(Ramp::GetUnit(u,ThroneTooltip::RollStat,ThroneTooltip::RollLayer),0,23);
 if(!reduction)return;
 AuraFeatures::ScaleResolvedDamage(packet,100-reduction,100);
 if(Barbarian::ReadDamage(packet,0x134)<Ramp::GetUnit(u,6,0))Domain::clearFatal(packet);
}
inline int cast(void* g,void* u,int level){
 if(!g||level<=0||!Curses::Player(u)||!MonsterRuntime::Living(u))return 0;
 auto now=Ramp::Frame(g);if(g!=state.game||now<state.last)reset(g,now);
 auto& a=auras[Barbarian::Id(u)];
 if(now<a.ready||!Curses::OriginalApply||!Ramp::OriginalList||!Ramp::SetExpiry||!Ramp::Schedule)return 0;
 if(!Barbarian::Buff(g,u,WinterSkill,level,WinterState,250))return 0;
 a={now,now,now+500};
 if(SoulHarvest::Refresh)SoulHarvest::Refresh(u);
 return 1;
}
inline void pulse(void* g,void* u){
 if(!Pulse::OriginalCreate||!Curses::NativeMissileHit||!Curses::Find)return;
 auto eligible=[&](void* v){
  return v&&Barbarian::SameAuraArea(u,v)&&inside(pos(v),pos(u),33)&&GuardianCombat::Hostile(g,v);
 };
 std::vector<unsigned> targets;
 AuraFeatures::Units(g,1,[&](void* v){if(eligible(v))targets.push_back(Barbarian::Id(v));});
 for(auto id:targets){
  auto* v=Curses::Find(g,1,id);
  if(!eligible(v))continue;
  Pulse::Params a{};a.flags=0x8021;a.owner=u;a.origin=v;a.target=v;
  a.missile=WinterMissile;a.skill=WinterSkill;a.level=1;a.range=1;
  a.x=Amazon::X(v)-1;a.y=Amazon::Y(v);a.targetX=a.x+2;a.targetY=a.y;
  if(auto* m=Pulse::OriginalCreate(g,&a))Curses::NativeMissileHit(g,m,v,0);
 }
}
inline void buffs(unsigned now,Scene& scene){
 for(auto it=auras.begin();it!=auras.end();){
  auto& a=it->second;
  if(now>=a.ready){it=auras.erase(it);continue;}
  auto* u=Curses::Find(state.game,0,it->first);
  ++it;
  if(now>=a.start+250||!u||!MonsterRuntime::Living(u)||!Ramp::OriginalList(u,WinterState))continue;
  if(now>=a.next){a.next=now+25;pulse(state.game,u);}
  scene.viewer=pos(u);
  scene.shapes.push_back({Charm,pos(u),{},33,scene.clock-(now-a.start),scene.clock+(a.start+250-now)});
 }
}
// Keep lifecycle evidence for failures that can only be seen in the client.
inline void trace(const char* event){
 if(!Ramp::Log)return;
 auto& s=state;
 char line[180]{};
 std::snprintf(line,sizeof line,"Frozen Throne %s frame=%u tick=%u actor=%u boss=%u phase=%d life=%d",
  event,s.last,s.n,s.introActor.id,s.boss,s.phase==4?5:s.phase,s.hp/256);
 Ramp::Log(line);
}
inline bool isKing(void* u){return SC2League::Same(u,King)&&Barbarian::Id(u)==state.boss;}
inline void* find(unsigned id,int cls){
 auto* u=id?Curses::Find(state.game,1,id):nullptr;
 return SC2League::Same(u,cls)&&Arena::Level(u)==Area?u:nullptr;
}
inline void* alive(unsigned id,int cls){
 auto* u=find(id,cls);return u&&MonsterRuntime::Living(u)?u:nullptr;
}
inline void retire(Actor& a){
 if(!a.id)return;
 // The intro has no kill event. Switch straight to its hidden Dead clip
 // before spawning the next actor. Domain's cleanup clock may lag 4 frames.
 if(introClass(a.cls)&&Barbarian::ModeInfo&&Barbarian::ModeChange){
  if(auto* u=alive(a.id,a.cls)){
   alignas(8) unsigned char info[0x80]{};
   Barbarian::ModeInfo(u,12,info);
   Barbarian::ModeChange(state.game,info,0);
  }
 }
 Domain::f.remnants.push_back({a.id,a.cls,introClass(a.cls)?Domain::f.last:state.last});
 a.id=0;
}
inline void discard(std::vector<Actor>& list){for(auto& a:list)retire(a);list.clear();}
inline void clearScene(){
 auto& s=state;
 retire(s.introActor);discard(s.cages);discard(s.army);discard(s.spirits);discard(s.pillars);
 for(auto& a:s.echoes)retire(a);
 s.hunger=s.fury=s.rupture=s.channels=s.lock=s.idle=s.nextCast=0;s.marks.clear();s.hazards.clear();s.tails.clear();
}
inline void tail(Effect kind,Point from,Point to,float r,unsigned duration,float inner=0){
 if(state.tails.size()<96)state.tails.push_back({kind,from,to,r,state.n,state.n+duration,inner});
}
inline void warn(){if(Domain::warn)Domain::warn();}
// Keep the 7.5 s opening on waveaudio like the other voice lines. The first
// PlaySound warning can already fire 6.76 s after the start of the rise.
struct VoiceChannel {
 MCIDEVICEID device=0;
 unsigned start=0;
 void close(){
  if(device){mciSendCommandW(device,MCI_CLOSE,0,0);device=0;}
 }
};
// A fast phase transition can summon the army before the opening fades.
inline VoiceChannel openingVoice,combatVoice;
inline void stopVoice(){openingVoice.close();combatVoice.close();}
inline bool voice(const wchar_t* name,bool opening=false){
 const bool kingIntro=opening&&wcscmp(name,L"all-life-must-end.wav")==0;
 wchar_t path[1024]{};
 HMODULE module=nullptr;
 // Resolve relative to the actual loaded plugin, including renamed builds.
 GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                    reinterpret_cast<LPCWSTR>(&combatVoice),&module);
 DWORD len=module?GetModuleFileNameW(module,path,1024):0;
 if(!len||len>=1024){trace("voice module unavailable");return false;}
 auto slash=wcsrchr(path,L'\\');
 if(!slash||wcscpy_s(slash+1,1024-(slash+1-path),name)!=0||
    GetFileAttributesW(path)==INVALID_FILE_ATTRIBUTES){trace("voice file missing");return false;}
 auto& channel=opening?openingVoice:combatVoice;
 channel.close();
 auto playFile=[&](){
  Domain::playing=PlaySoundW(path,nullptr,SND_FILENAME|SND_ASYNC|SND_NODEFAULT)!=0;
  return Domain::playing;
 };
 MCI_OPEN_PARMSW args{};args.lpstrDeviceType=L"waveaudio";args.lpstrElementName=path;
 auto error=mciSendCommandW(0,MCI_OPEN,MCI_OPEN_TYPE|MCI_OPEN_ELEMENT,reinterpret_cast<DWORD_PTR>(&args));
 if(!error){
  channel.device=args.wDeviceID;channel.start=state.last;
  MCI_PLAY_PARMS play{};
  error=mciSendCommandW(channel.device,MCI_PLAY,0,reinterpret_cast<DWORD_PTR>(&play));
  if(!error){
   if(kingIntro)trace("Warriors of the Frozen Wastes started (MCI)");
   return true;
  }
  channel.close();
 }
 if(playFile()){
  if(kingIntro)trace("Warriors of the Frozen Wastes started (PlaySound)");
  return true;
 }
 char msg[72]{};
 std::snprintf(msg,sizeof msg,"%s failed, MCI error %u",kingIntro?"Warriors of the Frozen Wastes":"voice",unsigned(error));
 trace(msg);return false;
}
// Keep the existing opening filename for compatibility with the packaged plugin.
inline bool (*startSound)()=[](){return voice(L"all-life-must-end.wav",true);};
inline void openingCue(){
 if(!state.openingPlayed&&startSound)state.openingPlayed=startSound();
}
inline void (*ruptureSound)()=[](){voice(L"light-abandoned.wav");};
inline void (*armySound)()=[](){voice(L"army-of-the-dead.wav");};
inline void (*hungerSound)()=[](){voice(L"frostmourne-hungers.wav");};
inline void telegraph(Effect kind,Point from,Point to,float r,unsigned delay,float inner=0){
 state.marks.push_back({kind,from,to,r,state.n,state.n+delay,inner,true});
 warn();
}
inline void move(void* u,Point dest){
 auto* room=League::RoomAt(SoulHarvest::Room(u),dest.x,dest.y);
 if(room&&League::RoomArea(room)==Area&&inside(dest,center,51))SC2Ground::Relocate(u,dest.x,dest.y);
}
inline Actor spawn(void* player,Point goal,int cls){
 auto& s=state;
 for(int k=0;k<(introClass(cls)?3:8);++k){
  auto at=s.safe(k?polar(goal,float(2+k/2),k*2.4f):goal);
  auto* room=League::RoomAt(SoulHarvest::Room(player),at.x,at.y);
  if(!room||League::RoomArea(room)!=Area)continue;
  auto* u=MonsterRuntime::Spawn(s.game,room,at.x,at.y,cls,1,-1,0);
  if(!u)continue;
  Actor a{Barbarian::Id(u),cls,pos(u),s.n};
  if(Arena::Level(u)!=Area||!inside(a.at,center,52)){retire(a);continue;}
  // The non-colliding seated actor and its scripted descent never
  // participate in encounter balancing, targeting or experience.
  if(introClass(cls)){
   // The seated actor or the player may still occupy the anchor.
   // Correct a displaced spawn before starting the private clip's clock.
   if(squared(a.at,goal)){move(u,goal);a.at=pos(u);}
   if(squared(a.at,goal)){retire(a);continue;}
   return a;
  }
  const bool minion=cls>=Soldier;
  SC2League::Event ev{};ev.area=Area;ev.level=120;
  SC2League::Balance(u,ev,cls==Soldier+2?650:cls==Soldier?90:135,cls==King?235:minion?(cls==Soldier+2?175:95):0);
  Ramp::SetUnit(u,12,120,0);Ramp::SetUnit(u,74,0,0);
  if(!minion){
   int hp=cls==King?fullLife:cls==Cage?110000*256:1000000*256;
   Ramp::SetUnit(u,7,hp,0);Ramp::SetUnit(u,6,cls==King?s.hp:hp,0);
  }
  if(cls==King){
   int diff=std::clamp(int(static_cast<unsigned char*>(s.game)[0x104]),0,2);
   Ramp::SetUnit(u,13,int(std::min<int64_t>(0x7fffffff,84LL*League::LevelCurve[diff][120][2])),0);
   Ramp::SetUnit(u,67,s.moveRate(),0);Ramp::SetUnit(u,68,65,0);
  }else if(minion&&Assassin::SetTarget)Assassin::SetTarget(u,player);
  return a;
 }
 return {};
}
inline bool block(void* g,void* u,void* packet){
 if(!Curses::Monster(u))return false;
 int cls=static_cast<int*>(u)[1];
 // Even a missing encounter or a retired actor must reject native packets.
 if(cls!=King){
  if(!g||g!=state.game)return false;
  if(!introClass(cls)&&!(cls>=Ice&&cls<Soldier))return false;
 }
 if(packet){AuraFeatures::ScaleResolvedDamage(packet,0,1);Domain::clearFatal(packet);}
 return true;
}
inline bool purgeTick(void* g,void* attacker,void* target,int hp){
 auto& s=state;
 if(!g||g!=s.game||!s.boss||!isKing(target)||!Curses::Player(attacker)||
    !Arena::Level||Arena::Level(attacker)!=Area||Arena::Level(target)!=Area||
    !MonsterRuntime::Living(attacker)||!MonsterRuntime::Living(target))return false;
 int loss=s.purge(hp);
 if(!loss)return false;
 if(!s.lethal){
  Domain::syncLife(target,fullLife,s.hp);
  if(SoulHarvest::Refresh)SoulHarvest::Refresh(target);
  return true;
 }
 // Commit victory before the engine can synchronously call loot/death in
 // either order. The final burn uses the native kill path with a real killer.
 Domain::syncLife(target,fullLife,loss);
 if(Curses::OriginalDamage){
  alignas(8) unsigned char packet[0x180]{};packet[4]=3;
  std::memcpy(packet+0x20,&loss,4);
  std::memcpy(packet+0x134,&loss,4);
  auto* previous=Domain::activeBurn;
  Domain::activeBurn=packet;
  ++Curses::ProcDepth;Curses::OriginalDamage(g,attacker,target,packet);--Curses::ProcDepth;
  Domain::activeBurn=previous;
 }
 // finish() retries a refused native death mode without reopening the fight.
 return true;
}
inline void incoming(void* g,void* a,void* v,void* packet){
 auto& s=state;
 if(!packet||block(g,v,packet)||g!=s.game)return;
 // The echoes use a native attack mode to play their cast gesture.
 // Only the telegraphed spell, resolved through the King, deals damage.
 if(Curses::Monster(a)&&(introClass(static_cast<int*>(a)[1])||
    (static_cast<int*>(a)[1]>=Shade&&static_cast<int*>(a)[1]<Soldier))){
  AuraFeatures::ScaleResolvedDamage(packet,0,1);Domain::clearFatal(packet);return;
 }
 if(SC2League::Same(a,King)&&!Domain::strike){
  if(!isKing(a)||!s.active||s.lethal||s.busy()){
   AuraFeatures::ScaleResolvedDamage(packet,0,1);Domain::clearFatal(packet);return;
  }
  AuraFeatures::ScaleResolvedDamage(packet,100+s.souls,100);
  if(MonsterRuntime::Opponent(v)&&Arena::Level(v)==Area){
   auto* bytes=static_cast<unsigned char*>(packet);
   int total=Barbarian::ReadDamage(packet,0x134);
   if(total>0&&(bytes[4]&1)&&!(bytes[4]&32)){
    int hp=Ramp::GetUnit(v,6,0);
    total=int(std::min<int64_t>(hp,int64_t(total)+Ramp::GetUnit(v,7,0)/20));
    std::memcpy(bytes+0x134,&total,4);if(total>=hp)bytes[4]|=2;
    if(Curses::Player(v))s.gain(1);
    tail(Slash,pos(a),pos(v),5,12);s.idle=s.n+12;
   }
  }
 }
}
inline void death(void* g,unsigned id,int cls){
 auto& s=state;
 if(g!=s.game||!id)return;
 // A native death outside Purge is actor loss, never a victory.
 if(cls==King&&id==s.boss&&s.lethal)s.dead=true;
 if(cls==Cage)for(auto& a:s.cages)if(a.id==id){
  a.id=0;s.gain(-7);tail(SoulFlight,a.at,{},3,28);
 }
 if(cls>=Soldier&&cls<Soldier+4)for(auto& a:s.army)if(a.id==id)a.id=0;
}
inline bool loot(void* g,void* u,void* killer,unsigned short tc,uintptr_t a,uintptr_t b,uintptr_t c,uintptr_t d,uintptr_t e,uintptr_t f){
 if(!u||g!=state.game||!Curses::Monster(u))return false;
 int cls=static_cast<int*>(u)[1];
 if(introClass(cls))return true;
 if(cls<King||cls>=Soldier+4)return false;
 if(!isKing(u))return true;
 if(state.lethal&&!state.paid&&state.phase==4&&!state.finalEntry&&!state.failed&&MonsterRuntime::OriginalDrop){
  state.paid=true;trace("reward");
  MonsterRuntime::OriginalDrop(g,u,killer,tc,a,b,c,d,e,f);
  EvolutionLoot::Drop(EvolutionLoot::King,g,u,killer,tc,a,b,c,d,e,f);
 }
 return true;
}
#include "throne_combat.h"
}
