#pragma once
#include <mmsystem.h>
#include "boss_fx.h"
#include "evolution_loot.h"
#pragma comment(lib,"winmm.lib")
namespace Domain {
// The supplied waveform remains alive throughout asynchronous playback.
inline bool playing=false;
inline void stopSound(){if(playing){PlaySoundA(nullptr,nullptr,0);playing=false;}}
inline void chime(){
 static const unsigned char wave[]={
 #include "domain_audio.inc"
 };
 playing=PlaySoundA(reinterpret_cast<const char*>(wave),nullptr,SND_MEMORY|SND_ASYNC|SND_NODEFAULT);
}
inline void (*warn)()=nullptr;
constexpr int Boss=1852,Crystal=1853,Shade=1854,Step=727;
constexpr int cx=14225,cy=10150;
using Id=MonsterModifiers::Id;
constexpr unsigned openingTicks=3u*25u;
constexpr int bossLife=4000000*256;
inline void syncLife(void* u,int maximum,int life){
 if(Ramp::GetUnit(u,7,0)!=maximum)Ramp::SetUnit(u,7,maximum,0);
 if(Ramp::GetUnit(u,6,0)!=life)Ramp::SetUnit(u,6,life,0);
}

// Only the player triggers casts. Each impact also checks the units that
// can be targeted in this encounter, at their own positions. Damage may
// remove pets or whole groups, so never hit while walking the unit list.
template<class F> inline void forTargets(void* g,void* p,int area,F fn){
 if(!g||g!=MonsterRuntime::Game||!Arena::Level)return;
 std::vector<Id> followers;
 AuraFeatures::Units(g,1,[&](void* v){
  if(Arena::Level(v)==area&&MonsterRuntime::Opponent(v))
   followers.push_back(MonsterRuntime::Key(v));
 });
 if(Curses::Player(p)&&Arena::Level(p)==area&&MonsterRuntime::Living(p))fn(p);
 for(auto key:followers){
  auto* v=MonsterRuntime::Find(key);
  if(v&&Arena::Level(v)==area&&MonsterRuntime::Opponent(v))fn(v);
 }
}
struct Point{int x,y;};
inline Point pos(void* u){return {Amazon::X(u),Amazon::Y(u)};}
inline bool inside(Point a,Point b,float r){int x=a.x-b.x,y=a.y-b.y;return x*x+y*y<=r*r;}
inline bool boss(void* u){return Curses::Monster(u)&&static_cast<int*>(u)[1]==Boss;}
enum Kind {Burn,Wave,Blade,Plasma,Storm,Physical};
constexpr unsigned prisonDelay=75,plasmaDelay=50;
constexpr float waveRadius=16.f*1.33f;
constexpr float plasmaRadius=7.8f;
constexpr unsigned lead(Kind k,bool meteor){return meteor?prisonDelay:k==Plasma?plasmaDelay:25u;}
struct Mark{
 Point at;unsigned due;float radius;float pct;int flat;bool rift=false,meteor=false;
 Kind kind=Burn;Point direction{};
 bool contains(Point q)const{
  if(!inside(q,at,radius))return false;
  if(kind!=Wave)return true;
  int x=q.x-at.x,y=q.y-at.y;
  // Half-angle 60 degrees. Exclude the mirrored sector behind the caster.
  int64_t dot=x*direction.x+y*direction.y,cross=x*direction.y-y*direction.x;
  return dot>=0&&cross*cross<=3*dot*dot;
 }
};
struct Stone{unsigned id;Point at;int hp;unsigned missing=0;bool dead=false;};
struct Remnant{unsigned id;int cls;unsigned when;unsigned attempts=0;bool settled=false;};
inline void* activeBurn=nullptr;
struct Fight{
 void* game=nullptr;unsigned last=0,id=0;unsigned paused=0;bool won=false,hidden=false;
 unsigned next[10]{},lastSound=0,openingUntil=0;
 int life=0;bool lethal=false,paid=false,confirmed=false;
 unsigned finish=0;bool requested=false;
 unsigned missing=0,seed=1,waveAt=0,pending=0,rotation=0,melee=0;
 bool prepared=false;std::vector<Stone> stones;std::vector<Remnant> remnants;
 struct Rift{
  Point at;unsigned next,born;
  float radius(unsigned now)const{return 2.5f+1.25f*std::min(now-born,250u)/250.f;}
 };
 std::vector<Mark> marks;std::vector<Rift> rifts;
 unsigned appear=0,storm=0,reveal=0,grace=0,viewer=0;
 int bolts=0,stage=1;
 std::vector<unsigned> walls;
 unsigned meteor=0;
 Point prison{};
 bool falling=false,haste=false,escaped=false,crystalDue=false,rainDue=false;
 Point escapeSite{};
 unsigned escapeTries=0,hasteId=0;
 int fastAttack=0,fastMove=0;
} f;
inline bool shield(){if(f.crystalDue)return true;for(auto& c:f.stones)if(!c.dead)return true;return false;}
#include "domain_visuals.h"
inline void reset(void* g,unsigned now){
 if(g!=f.game||now<f.last){stopSound();clearScene();f=Fight{};f.game=g;f.seed=(unsigned(GetTickCount())^now)|1u;}
 f.last=now;
}
inline void* find(unsigned id,int cls){
 if(!id)return nullptr;auto* u=Curses::Find(f.game,1,id);return SC2League::Same(u,cls)?u:nullptr;
}
inline void death(void* g,unsigned id,int cls,unsigned now){
 if(g!=f.game||f.won)return;
 if(cls==Boss&&id==f.id){
  if(f.lethal)f.confirmed=true;
  return;
 }
 if(cls==Crystal)for(auto& c:f.stones)if(c.id==id)c.dead=true;
}
// Use the monster's real drop invocation, including its room and killer context.
inline int groundCharms(void* game){
 if(!LeagueStorage::Code)return -1;
 int count=0;
 for(unsigned i=0;i<128;++i){
  void* u=nullptr;std::memcpy(&u,static_cast<unsigned char*>(game)+0x2e30+i*8,8);
  for(unsigned j=0;u&&j<4096;++j){
   auto* raw=static_cast<unsigned*>(u);
   if(raw[0]==4&&(raw[3]==3||raw[3]==5)&&LeagueStorage::Code(u)==D2RL::Items::MakeItemCode("cm2"))++count;
   void* next=nullptr;std::memcpy(&next,static_cast<unsigned char*>(u)+0x158,8);u=next;
  }
 }
 return count;
}
inline bool opening(){return (f.paused?f.paused:f.last)<f.openingUntil;}
inline void markLethal(){
 f.life=0;f.lethal=true;f.finish=Ramp::Frame(f.game);clearScene();
}
inline bool loot(void* g,void* u,void* killer,unsigned short tc,uintptr_t a,uintptr_t b,uintptr_t c,uintptr_t d,uintptr_t e,uintptr_t h){
 if(!u)return false;
 bool primary=boss(u);
 if(primary&&f.game==g&&f.id&&f.id==Barbarian::Id(u)&&!f.paid&&MonsterRuntime::OriginalDrop){
  // The native drop precedes MonsterDeath. Only a dead actor past the
  // mandatory crystal can finish the encounter without a tracked hit.
  if(!f.lethal){
   if(f.won||f.paused||!f.escaped||opening()||shield()||MonsterRuntime::Living(u))return true;
   markLethal();
  }
  // monstats selects Ws Regent Reward. File row numbers are not runtime TC IDs.
  int before=groundCharms(g);
  f.paid=true;
  MonsterRuntime::OriginalDrop(g,u,killer,tc,a,b,c,d,e,h);
  EvolutionLoot::Drop(EvolutionLoot::Zeratul,g,u,killer,tc,a,b,c,d,e,h);
  if(Ramp::Log){
   char msg[140];std::snprintf(msg,sizeof msg,"Domain: reward native TC=%u ground cm2=%d->%d",unsigned(tc),before,groundCharms(g));Ramp::Log(msg);
  }
 }
 return primary||SC2League::Loot(g,u,killer,tc,a,b,c,d,e,h);
}
inline bool immune(void* game,void* u){
 return boss(u)&&(game!=f.game||f.lethal||Barbarian::Id(u)!=f.id||opening()||shield());
}
inline void clearFatal(void* packet){
 if(packet)static_cast<unsigned char*>(packet)[4]&=0xfd;
}
inline bool block(void* g,void* u,void* packet){
 if(!immune(g,u))return false;
 if(g==f.game&&Barbarian::Id(u)==f.id&&opening()&&!f.lethal){
  f.life=bossLife;
  syncLife(u,bossLife,bossLife);
 }
 if(packet){AuraFeatures::ScaleResolvedDamage(packet,0,1);clearFatal(packet);}
 return true;
}
inline void limit(void* g,void* u,void* p){
 if(!boss(u)||!p)return;
 auto* bytes=static_cast<unsigned char*>(p);int total=0;
 std::memcpy(&total,bytes+0x134,4);if(total<=0)return;
 if(block(g,u,p))return;
 // Reduce the resolved hit once, before checking thresholds and death.
 int allowed=std::min(total/4,f.life);
 // A burst cannot skip the last crystal by killing the boss in the same frame.
 constexpr int threshold=1320000*256;
 if(!f.escaped&&f.life>threshold&&f.life-allowed<=threshold){
  allowed=f.life-threshold;
  f.crystalDue=true;f.escapeSite=pos(u);
 }
 if(f.life-allowed<=2640000*256)f.haste=true;
 Ramp::SetUnit(u,6,f.life,0);
 f.life-=allowed;
 if(f.life<=0){markLethal();bytes[4]|=2;}
 else clearFatal(p);
 if(allowed<total)AuraFeatures::ScaleResolvedDamage(p,allowed,total);
}
inline int phase(int hp,int mx){return 1+(hp<=mx*7LL/10)+(hp<=mx*4LL/10)+(hp<=mx/10);}
inline int heal(int hp,int mx,int kills){return int(std::min<int64_t>(mx,int64_t(hp)+int64_t(mx/10)*kills));}
inline AuraBuffs::SkillFn teleport=nullptr;
inline void stepDamage(void* g,void* u,int level){
 if(!Pulse::OriginalCreate||!Curses::NativeMissileHit||!Curses::Find)return;
 const auto landing=pos(u);
 auto eligible=[&](void* v){
  return v&&Barbarian::SameAuraArea(u,v)&&inside(pos(v),landing,15)&&GuardianCombat::Hostile(g,v);
 };
 std::vector<unsigned> targets;
 AuraFeatures::Units(g,1,[&](void* v){if(eligible(v))targets.push_back(Barbarian::Id(v));});
 for(auto id:targets){
  auto* v=Curses::Find(g,1,id);
  if(!eligible(v))continue;
  Pulse::Params a{};a.flags=0x8021;a.owner=u;a.origin=v;a.target=v;
  a.missile=1175;a.skill=Step;a.level=level;a.range=1;
  a.x=Amazon::X(v)-1;a.y=Amazon::Y(v);a.targetX=a.x+2;a.targetY=a.y;
  if(auto* m=Pulse::OriginalCreate(g,&a)){
   // SrcDamage 128 supplies one native weapon snapshot. Preserve effect lengths.
   for(int k:Amazon::DamageStats)if(k!=56&&k!=59)
    Ramp::SetUnit(m,k,int(std::clamp<int64_t>(2LL*Ramp::GetUnit(m,k,0),0,0x3fffffff)),0);
   Curses::NativeMissileHit(g,m,v,0);
  }
 }
}
inline int step(void* g,void* u,int level){
 if(!teleport||!Curses::Player(u)||!MonsterRuntime::Living(u))return 0;
 int ok=teleport(g,u,Step,level);
 if(ok)for(int stat:{6,8}){
  int value=Ramp::GetUnit(u,stat,0),mx=Ramp::GetUnit(u,stat+1,0);
  if(value<mx)Ramp::SetUnit(u,stat,int(std::min<int64_t>(mx,int64_t(value)+mx/5)),0);
 }
 if(ok)stepDamage(g,u,level);
 if(ok&&g==MonsterRuntime::Game&&Pulse::OriginalCreate)
  SC2Ground::Visual(u,FX::shield,Amazon::X(u),Amazon::Y(u),12);
 return ok;
}
inline void* spawn(void* player,Point a,int cls){
 auto* room=League::RoomAt(SoulHarvest::Room(player),a.x,a.y);
 if(!room||League::RoomArea(room)!=171)return nullptr;
 auto* u=MonsterRuntime::Spawn(f.game,room,a.x,a.y,cls,1,-1,0);
 if(!u)return nullptr;
 SC2League::Event ev{};ev.area=171;ev.level=120;
 SC2League::Balance(u,ev,cls==Boss?12000:cls==Crystal?650:400,cls==Boss?230:0);
 Ramp::SetUnit(u,12,120,0);
 if(cls==Boss){
  if(!f.life)f.life=bossLife;
  syncLife(u,bossLife,f.life);
 }
 Ramp::SetUnit(u,74,0,0);
 return u;
}
constexpr int stoneLife=BossEvent::life(500000*256),wallLife=1000000*256;
inline unsigned roll(unsigned n){return SC2League::Random(f.seed)%n;}
inline Point randomSite(int r){return {cx+int(roll(2*r+1))-r,cy+int(roll(2*r+1))-r};}
inline void* crystal(void* p,Point a,int hp){
 auto* u=spawn(p,a,Crystal);
 if(u){Ramp::SetUnit(u,7,stoneLife,0);Ramp::SetUnit(u,6,hp,0);}
 return u;
}
inline void reap(){
 if(League::Game!=f.game||!Barbarian::RoomDelete)return;
 for(auto& r:f.remnants)if(f.last>=r.when){
  auto* u=find(r.id,r.cls);
  if(!u)continue;
  // Never free a live target out from under pending unit commands.
  unsigned mode=static_cast<unsigned*>(u)[3];
  if(mode!=12){
   r.when=f.last+5;
   if(mode!=0&&r.attempts<3&&Barbarian::ModeInfo&&Barbarian::ModeChange){
    ++r.attempts;
    alignas(8) unsigned char deathMode[0x80]{};
    Barbarian::ModeInfo(u,0,deathMode);
    if(Barbarian::ModeChange(f.game,deathMode,0))r.attempts=3;
    else{
     r.when=f.last+25;
     if(Ramp::Log)Ramp::Log("Domain: native cleanup mode refused");
    }
   }
   if(mode!=0&&r.attempts==3)r.when=f.last+25;
   continue;
  }
  if(!r.settled){r.settled=true;r.when=f.last+75;continue;}
  // Let the game release native corpses and their owner/target links.
  // Remove their client representation only after death has finished.
  if(auto* room=SoulHarvest::Room(u))Barbarian::RoomDelete(room,1,r.id);
 }
 f.remnants.erase(std::remove_if(f.remnants.begin(),f.remnants.end(),[](auto& r){return f.last>=r.when;}),f.remnants.end());
}
inline bool prepare(void* p){
 if(f.lethal)return true;
 if(!f.prepared){f.pending=1;f.prepared=true;}
 for(auto& c:f.stones){
  if(c.dead)continue;
  if(auto* u=find(c.id,Crystal)){
   c.missing=0;c.hp=Ramp::GetUnit(u,6,0);
   if(c.hp<=0||static_cast<unsigned*>(u)[3]==12)c.dead=true;
  }else if(inside(pos(p),c.at,45)){
   if(!c.missing)c.missing=f.last;
   if(f.last-c.missing>=50)if(auto* replacement=crystal(p,c.at,c.hp)){
    c.id=Barbarian::Id(replacement);c.missing=0;
   }
  }else c.missing=0;
 }
 for(auto& c:f.stones)if(c.dead)f.remnants.push_back({c.id,Crystal,f.last+15});
 f.stones.erase(std::remove_if(f.stones.begin(),f.stones.end(),[](auto& c){return c.dead;}),f.stones.end());
 for(int tries=0;tries<32&&f.pending;++tries){
  Point a=randomSite(42);
  if(inside(a,{cx,cy},6)||inside(a,pos(p),6)||(a.x<cx-29&&abs(a.y-cy)<10))continue;
  if(std::any_of(f.stones.begin(),f.stones.end(),[&](auto& c){return inside(c.at,a,7);}))continue;
  if(auto* u=crystal(p,a,stoneLife)){f.stones.push_back({Barbarian::Id(u),pos(u),stoneLife});--f.pending;}
 }
 return !f.pending;
}
inline void* core(void* p){
 // Rebind after an unloaded room comes back. Only the authoritative unit acts.
 auto* current=find(f.id,Boss);
 if(current&&(static_cast<unsigned*>(current)[3]==0||static_cast<unsigned*>(current)[3]==12))current=nullptr;
 AuraFeatures::Units(f.game,1,[&](void* u){
  if(!boss(u)||!MonsterRuntime::Living(u)||Arena::Level(u)!=171)return;
  auto id=Barbarian::Id(u);
  if(std::any_of(f.remnants.begin(),f.remnants.end(),[&](auto& r){return r.cls==Boss&&r.id==id;}))return;
  if(!current){current=u;f.id=id;f.hidden=false;}
  else if(id!=f.id)f.remnants.push_back({id,Boss,f.last});
 });
 if(current){f.missing=0;return current;}
 if(f.id){
  if(!f.missing)f.missing=f.last;
  if(f.last-f.missing<125)return nullptr;
 }
 auto* u=spawn(p,{cx,cy},Boss);
 if(u){f.id=Barbarian::Id(u);f.hidden=false;f.missing=0;}
 return u;
}
inline void visual(void* b,int id,Point q,int duration){
 if(!Pulse::OriginalCreate)return;
 Pulse::Params v{};v.flags=0x8021;v.owner=b;v.origin=b;v.missile=id;v.level=1;
 v.x=q.x;v.y=q.y;v.targetX=q.x+1;v.targetY=q.y;v.range=duration;
 // The overlay handles visibility. Let the engine distribute ClientSend effects.
 Pulse::OriginalCreate(f.game,&v);
}
inline void mark(void* b,Point at,float r,float pct,int flat,bool rift=false,bool meteor=false,Kind kind=Burn,Point dir={}){
 at.x=std::clamp(at.x,cx-49,cx+49);at.y=std::clamp(at.y,cy-49,cy+49);
 f.marks.push_back({at,f.last+lead(kind,meteor),r,pct,flat,rift,meteor,kind,dir});
 if(kind!=Wave&&kind!=Plasma)visual(b,1164+int(r),at,25);
 if((kind==Wave||kind==Plasma||meteor)&&(!f.lastSound||f.last>=f.lastSound+15)){if(warn)warn();f.lastSound=f.last;}
}
// A native hit supplies the mitigated element. Apply max-life loss once, after mitigation.
struct Strike{void* source;void* target;int extra;bool lethal,burn,used;int cold=0,base=0;bool hireling=false,council=false;};
inline thread_local Strike* strike=nullptr;
inline void resolve(void* game,void* source,void* target,void* packet){
 auto* s=strike;
 if(!s||s->used||s->hireling||game!=f.game||s->source!=source||s->target!=target||!packet)return;
 auto* bytes=static_cast<unsigned char*>(packet);
 int hp=Ramp::GetUnit(target,6,0),total=0;
 std::memcpy(&total,bytes+0x134,4);
 s->base=total;
 std::memcpy(&s->cold,bytes+0x2c,4);
 total=s->lethal?hp:int(std::min<int64_t>(hp,int64_t(std::max(0,total))+s->extra));
 std::memcpy(bytes+0x134,&total,4);
 bytes[4]|=total>=hp?3:1;
 if(s->burn)activeBurn=packet;
 s->used=true;
}
inline void hurt(void* b,Id key,const Mark& hit,bool hive=false,int councilArea=0,int stunFrames=0){
 auto* v=MonsterRuntime::Find(key);
 if(!b||!v||!MonsterRuntime::Opponent(v))return;
 if(councilArea){
  if(Arena::Level(v)!=councilArea)return;
 }else if(hive ? Arena::Level(v)!=172 : (f.lethal||Arena::Level(v)!=171||pos(v).x<14170))return;
 int before=Ramp::GetUnit(v,6,0),mx=Ramp::GetUnit(v,7,0);
 if(before<=0)return;
 int extra=int(double(mx)*hit.pct/100.0);
 int elemental=hit.flat*256+(hit.rift?128:0);
 int stat=hit.kind==Physical?21:hit.kind==Blade?52:(hit.kind==Plasma||hit.kind==Storm)?50:hit.kind==Wave?54:48;
 Strike state{b,v,extra,hit.meteor,stat==48,false};
 // The native elemental hit on a hireling is already halved by Resolved.
 // Keep percentage damage separate so the fallback cannot add the saved HP back
 // to the loss. A lethal mark replaces the carrier with half the current life.
 state.council=councilArea!=0;
 state.hireling=MercenaryDefense::Hireling(f.game,v);
 // Pure Council burn uses only the exact fixed-point percentage below.
 if((!councilArea||elemental||stunFrames)&&!(state.hireling&&hit.meteor)&&Pulse::OriginalCreate&&Curses::NativeMissileHit){
  Pulse::Params a{};a.flags=0x8021;a.owner=b;a.origin=b;a.target=v;a.missile=stat==54?1174: ::Hit;a.level=1;
  a.x=Amazon::X(v)-1;a.y=Amazon::Y(v);a.targetX=a.x+2;a.targetY=a.y;a.range=1;
  if(auto* missile=Pulse::OriginalCreate(f.game,&a)){
   for(int k:Amazon::DamageStats)Ramp::SetUnit(missile,k,0,0);
   for(int k:{stat,stat+1})Ramp::SetUnit(missile,k,std::max(256,elemental),0);
   if(stat==54)Ramp::SetUnit(missile,56,50,0);
   if(stunFrames)Ramp::SetUnit(missile,66,stunFrames,0);
   strike=&state;++MonsterRuntime::Depth;
   Curses::NativeMissileHit(f.game,missile,v,0);
   --MonsterRuntime::Depth;strike=nullptr;activeBurn=nullptr;
  }
 }
 auto* after=MonsterRuntime::Find(key);
 // A blocked/missing carrier cannot erase the unavoidable percentage component.
 if(after==v&&MonsterRuntime::Living(after)){
  int hp=Ramp::GetUnit(v,6,0);
  int resist=std::clamp(Ramp::GetUnit(v,stat==21?36:stat==50?41:stat==52?37:stat==54?43:39,0),-100,100);
  int flat=hp==before?elemental*(100-resist)/100:0;
  int owed;
  if(state.hireling)owed=hit.meteor?before/2:int((int64_t(extra)+flat)/2);
  else owed=hit.meteor?hp:state.used?std::max(0,extra+flat-(before-hp)):extra+flat;
  if(owed>0&&owed<hp){
   auto obs=councilArea&&state.burn&&DamageWatch::Begin?DamageWatch::Begin(f.game,v,nullptr,false):DamageWatch::Observation{};
   if(obs.valid)obs.weights[6]=1;
   Ramp::SetUnit(v,6,hp-owed,0);
   if(obs.valid&&DamageWatch::End)DamageWatch::End(f.game,v,obs);
   if(SoulHarvest::Refresh)SoulHarvest::Refresh(v);
  }else if(owed>=hp&&hp>0&&Curses::OriginalDamage){
   alignas(8) unsigned char packet[0x180]{};packet[4]=3;
   std::memcpy(packet+(stat==21?0x18:stat==52?0x30:stat==50?0x24:stat==54?0x2c:0x20),&hp,4);
   std::memcpy(packet+0x134,&hp,4);
   if(stat==48)activeBurn=packet;
   auto obs=DamageWatch::Begin?DamageWatch::Begin(f.game,v,packet,false):DamageWatch::Observation{};
   ++Curses::ProcDepth;Curses::OriginalDamage(f.game,b,v,packet);--Curses::ProcDepth;
   activeBurn=nullptr;
   after=MonsterRuntime::Find(key);
   if(after==v&&DamageWatch::End)DamageWatch::End(f.game,v,obs);
  }
 }
 if(!hive&&!councilArea&&(!after||!MonsterRuntime::Living(after))){
  f.life=heal(f.life,4000000*256,1);
  if(auto* source=find(f.id,Boss))Ramp::SetUnit(source,6,f.life,0);
 }
 if(!councilArea&&Ramp::Log&&after&&Curses::Player(after)){
  char msg[160];std::snprintf(msg,sizeof msg,"Domain: kind=%d fatal=%d native=%d hp256=%d->%d base256=%d cold256=%d extra256=%d cbf=%d",int(hit.kind),int(hit.meteor),int(state.used),before,Ramp::GetUnit(after,6,0),state.base,state.cold,extra,Ramp::GetUnit(after,153,0));Ramp::Log(msg);
 }
}
inline void impacts(void* player,const std::vector<Mark>& hits){
 if(hits.empty())return;
 std::vector<std::pair<Id,Mark>> pending;
 forTargets(f.game,player,171,[&](void* v){
  auto at=pos(v);
  for(auto& hit:hits)if(hit.contains(at))pending.push_back({MonsterRuntime::Key(v),hit});
 });
 for(auto& entry:pending)hurt(find(f.id,Boss),entry.first,entry.second);
}
inline void clearPrison(){
 for(auto id:f.walls)f.remnants.push_back({id,340,f.last});
 f.walls.clear();f.meteor=0;f.falling=false;
}
inline void prison(void* b,void* p,Point at){
 f.meteor=f.last+prisonDelay;f.prison=at;
 for(int x=-3;x<=3;x++)for(int y=-3;y<=3;y++){
  if(std::max(abs(x),abs(y))!=3)continue;
  Point a{at.x+x,at.y+y};
  if(abs(a.x-cx)>49||abs(a.y-cy)>49)continue;
  if(auto* wall=spawn(p,a,340)){
   Ramp::SetUnit(wall,7,wallLife,0);Ramp::SetUnit(wall,6,wallLife,0);
   f.walls.push_back(Barbarian::Id(wall));
  }
 }
 mark(b,at,4,0,0,false,true);
}
inline void restoreSchedule(unsigned n){
 if(!f.paused)return;
 unsigned gap=n-f.paused;
 if(f.paused<f.openingUntil)f.openingUntil+=gap;
 for(auto& t:f.next)t+=gap;
 f.waveAt+=gap;f.melee+=gap;f.reveal+=gap;
 for(auto& r:f.rifts)r.next=n+50;
 f.appear=0;f.paused=0;f.grace=n+40;
}
inline void pause(){
 if(f.id&&!f.paused)stopSound();
 if(f.id&&!f.paused)f.paused=f.last;
 f.marks.clear();f.bolts=0;
 clearPrison();clearScene();
}
inline void blink(void* b,Point at){
 auto old=pos(b);
 int x=std::clamp(at.x+(at.x>cx?-2:2),cx-47,cx+47);
 int y=std::clamp(at.y+(at.y>cy?-1:1),cy-47,cy+47);
 if(!League::RoomAt(SoulHarvest::Room(b),x,y))return;
 flash(old,3,3);SC2Ground::Relocate(b,x,y);flash(pos(b),4,3);
}
inline void plasma(void* b,Point){
 // Bounded sampling keeps the game thread moving even at triple radius.
 Point sites[20]{};
 int count=0;
 for(int pass=0;pass<4&&count<20;++pass){
  count=0;
  for(int tries=0;tries<1024&&count<20;++tries){
   auto a=randomSite(47);
   if(abs(a.x-(cx-44))<=12&&abs(a.y-cy)<=12)continue;
   if(std::any_of(sites,sites+count,[&](Point q){return inside(q,a,2*plasmaRadius);}))continue;
   sites[count++]=a;
  }
 }
 if(count<20){
  // Random subset of 34 jittered sites with guaranteed two-radius clearance.
  Point pool[36];int size=0;
  for(int i=-45;i<=45;i+=18)for(int j=-45;j<=45;j+=18){
   if(i==-45&&abs(j)==9)continue;
   pool[size++]={cx+i+int(roll(3))-1,cy+j+int(roll(3))-1};
  }
  for(int i=0;i<20;++i){int k=roll(size);sites[i]=pool[k];pool[k]=pool[--size];}
 }
 for(auto a:sites)mark(b,a,plasmaRadius,75,10000,false,false,Plasma);
}
inline void lastStand(void* b,void* p,Point t){
 // Never leave an invisible shield if a room or spawn cell stays unavailable.
 if(++f.escapeTries>10){
  f.escaped=f.rainDue=true;f.crystalDue=false;++f.pending;
  if(Ramp::Log)Ramp::Log("Domain: blocked phase crystal deferred to normal placement");
  return;
 }
 if(!f.escaped){
  if(!f.crystalDue)f.escapeSite=pos(b);
  f.crystalDue=true;
  // Vacate the exact spawn point first, then place the crystal in that cell.
  Point dest{cx,cy};int score=-1;
  for(int i=0;i<32;++i){
   auto a=randomSite(36);
   if(!League::RoomAt(SoulHarvest::Room(p),a.x,a.y))continue;
   auto dist=[&](Point q){int x=a.x-q.x,y=a.y-q.y;return x*x+y*y;};
   int value=std::min(dist(t),dist(f.escapeSite));
   if(value>score){score=value;dest=a;}
  }
  if(score<100)return;
  flash(pos(b),3,3);SC2Ground::Relocate(b,dest.x,dest.y);flash(pos(b),4,3);
  if(inside(pos(b),f.escapeSite,3))return;
  f.escaped=true;f.rainDue=true;
 }
 constexpr Point offsets[]={{0,0},{2,0},{-2,0},{0,2},{0,-2},{3,3},{-3,-3},{3,-3},{-3,3}};
 for(auto offset:offsets){
  if(!f.crystalDue)break;
  Point a{f.escapeSite.x+offset.x,f.escapeSite.y+offset.y};
  if(abs(a.x-cx)>49||abs(a.y-cy)>49)continue;
  if(auto* u=crystal(p,a,stoneLife)){
   f.stones.push_back({Barbarian::Id(u),pos(u),stoneLife});f.crystalDue=false;
  }
 }
}
inline void pursue(void* b,void* p,Point t,unsigned n){
 auto a=pos(b);
 if(!f.walls.empty()){
  // Cross our own ring without opening a path for the player.
  auto side=[](Point q){return std::max(abs(q.x-f.prison.x),abs(q.y-f.prison.y));};
  int dot=(a.x-f.prison.x)*(t.x-f.prison.x)+(a.y-f.prison.y)*(t.y-f.prison.y);
  if((side(a)<=3||(side(a)<=6&&dot<=0))&&side(t)>=4){
   int dx=t.x-f.prison.x,dy=t.y-f.prison.y;
   Point exit{f.prison.x+dx*6/side(t),f.prison.y+dy*6/side(t)};
   exit.x=std::clamp(exit.x,cx-49,cx+49);exit.y=std::clamp(exit.y,cy-49,cy+49);
   if(League::RoomAt(SoulHarvest::Room(b),exit.x,exit.y))SC2Ground::Relocate(b,exit.x,exit.y);
  }else if(side(a)>=3&&side(t)<=2)blink(b,f.prison);
 }
 if(Assassin::SetTarget)Assassin::SetTarget(b,p);
 if(n>=f.next[2]&&!inside(pos(b),t,5)&&static_cast<unsigned*>(b)[3]==1){
  Goblins::Move(f.game,b,2,t.x,t.y);f.next[2]=n+15;
 }
}
inline void attack(void* b,void* p,Point t,unsigned n){
 if(f.crystalDue)return;
 pursue(b,p,t,n);
 if(f.meteor){
  if(!f.falling&&n+25>=f.meteor){f.falling=true;}
  return;
 }
 if(f.bolts){
  if(n>=f.storm){
   --f.bolts;f.storm=n+15;mark(b,t,6.5f,50,300,false,false,Storm);
   visual(b,FX::storm_cloud,t,25);
  }
  return;
 }
 if(f.rainDue){
  if(std::any_of(f.marks.begin(),f.marks.end(),[](auto& m){return !m.rift;}))return;
  plasma(b,t);f.rainDue=false;f.next[1]=n+plasmaDelay+85;f.melee=std::max(f.melee,n+plasmaDelay+10);
  return;
 }
 if(n>=f.next[1]){
  unsigned turn=f.rotation++%4;
  bool atRange=!inside(pos(b),t,waveRadius);
  unsigned duration=25;
  if(turn==2){plasma(b,t);duration=plasmaDelay;}
  else if(turn==3&&abs(t.x-cx)<=46&&abs(t.y-cy)<=46&&t.x>cx-34){
   blink(b,t);prison(b,p,t);duration=prisonDelay;
  }else if(turn==1||(atRange&&turn==0&&f.rotation>1&&roll(2))){
   f.bolts=f.stage>=3?2:1;f.storm=n+15;duration+=15*f.bolts;
   mark(b,t,6.5f,50,300,false,false,Storm);visual(b,FX::storm_cloud,t,25);
  }else{
   blink(b,t);Point a=pos(b),dir{t.x-a.x,t.y-a.y};
   if(!dir.x&&!dir.y)dir.x=1;
   mark(b,a,waveRadius,100,600,false,false,Wave,dir);
  }
  f.next[1]=n+duration+85;f.melee=std::max(f.melee,n+duration+10);
  return;
 }
 if(std::any_of(f.marks.begin(),f.marks.end(),[](auto& m){return !m.rift;}))return;
 if(!inside(pos(b),t,24))blink(b,t);
 if(n>=f.melee&&n+25<f.next[1]&&inside(pos(b),t,4)){
  mark(b,pos(b),4,37.5f,850,false,false,Blade);f.melee=n+180;
 }
}
inline void finish(){
 stopSound();
 clearScene();clearPrison();f.rifts.clear();f.marks.clear();f.pending=f.bolts=0;
 for(auto& c:f.stones)f.remnants.push_back({c.id,Crystal,f.last});
 f.stones.clear();
 reap();
}
inline void tick(void* p){
 unsigned n=f.last;
 if(f.won)return;
 restoreSchedule(n);
 if(f.lethal){
  auto* b=find(f.id,Boss);
  if(!b||static_cast<unsigned*>(b)[3]==12){
   f.won=true;
   if(!f.paid&&Ramp::Log)Ramp::Log("Domain: death without native reward callback");
   return;
  }
  if(!f.requested&&n-f.finish>=10&&static_cast<unsigned*>(b)[3]!=0&&Barbarian::ModeInfo&&Barbarian::ModeChange){
   alignas(8) unsigned char mode[0x80]{};
   Barbarian::ModeInfo(b,0,mode);std::memcpy(mode+0x10,&p,8);
   f.requested=true;Barbarian::ModeChange(f.game,mode,0);
  }
  return;
 }
 if(f.id&&n>=f.waveAt){f.pending+=1+roll(3);f.waveAt=n+300;}
 if(!prepare(p)&&!f.id)return;
 bool fresh=!f.id;
 auto* b=core(p);
 if(!b){pause();return;}
 if(fresh){
  f.openingUntil=n+openingTicks;
  f.next[0]=n+65;f.next[1]=n+25;f.next[4]=n+140;f.waveAt=n+300;
 }
 // A streamed-in boss can be adopted by core() without ever passing through spawn().
 // Establish both life values before threshold checks, including on that path.
 constexpr int mx=bossLife;
 if(opening())f.life=mx;
 syncLife(b,mx,f.life);
 int hp=f.life;
 int ph=phase(hp,mx);
 if(ph>f.stage)f.stage=ph;
 ph=f.stage; // Healing cannot restart phase timers.
 if(int64_t(hp)*100<=int64_t(mx)*66)f.haste=true;
 if(f.crystalDue||(!f.escaped&&int64_t(hp)*100<=int64_t(mx)*33))lastStand(b,p,pos(p));
 bool protectedNow=shield();
 for(int stat:{36,37,39,41,43,45}){
  int value=(protectedNow||opening())?1000:0;
  if(Ramp::GetUnit(b,stat,0)!=value)Ramp::SetUnit(b,stat,value,0);
 }
 auto target=pos(p);
 if(n<f.grace){publish(target,n);return;}
 if(n>=f.reveal&&protectedNow&&n>=f.next[0]&&!f.meteor){
  f.appear=n+50;f.next[0]=n+125;
 }
 bool hide=n<f.appear&&protectedNow&&n>=f.reveal;
 if(f.hidden!=hide){flash(pos(b),3,3);SC2Ground::State(b,CloakState,hide);SC2Ground::State(b,146,hide);f.hidden=hide;}
 // Base velocity 12 replaces 6. Multiply the previous 175% by 1.5 once.
 int speed=Ramp::GetUnit(b,67,0);
 if(f.haste&&f.hasteId!=f.id){
  f.hasteId=f.id;
  int rate=Ramp::GetUnit(b,68,0);
  f.fastAttack=rate+(std::max(100,rate)+1)/2;
  f.fastMove=speed>=100?speed+(speed+1)/2:163;
 }
 int desired=f.haste?f.fastMove:75;
 if(speed<desired)Ramp::SetUnit(b,67,desired,0);
 if(f.haste&&Ramp::GetUnit(b,68,0)<f.fastAttack)Ramp::SetUnit(b,68,f.fastAttack,0);
 // Arena hazards have their own clock. Moving away from the boss never stops them.
 if(n>=f.next[4]){
  Point r=target;r.x=std::max(cx-25,r.x);
  for(int tries=0;tries<12&&std::any_of(f.rifts.begin(),f.rifts.end(),[&](auto& a){return inside(r,a.at,9);});++tries)
   r=randomSite(32);
  mark(b,r,2.5f,25,52,true);f.next[4]=n+200;
 }
 attack(b,p,target,n);
 std::vector<Mark> hits;
 for(auto& r:f.rifts)if(n>=r.next){
  r.next=n+25;
  hits.push_back({r.at,n,r.radius(n),25,52,true});
 }
 bool cast=false;
 for(auto& m:f.marks)if(n>=m.due){
  if(!m.rift)cast=true;
  impact(m);
  if(m.kind!=Plasma&&m.kind!=Wave)visual(b,m.rift?FX::firewall:1164,m.at,12);
  hits.push_back(m);
  if(m.rift)f.rifts.push_back({m.at,n+25,n});
  if(m.meteor)clearPrison();
 }
 if(cast){
  f.reveal=n+38;f.appear=0;
  if(f.hidden){SC2Ground::State(b,CloakState,false);SC2Ground::State(b,146,false);f.hidden=false;}
  SC2Ground::Animate(b,nullptr);
 }
 f.marks.erase(std::remove_if(f.marks.begin(),f.marks.end(),[&](auto& m){return n>=m.due;}),f.marks.end());
 publish(target,n);
 impacts(p,hits);
}
}
