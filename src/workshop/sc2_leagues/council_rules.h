#pragma once
#include <array>
#include <algorithm>
#include <vector>
#include <cmath>
#include <cstdint>

namespace Council {
using Domain::Point;
using Domain::pos;
using Domain::inside;
constexpr int Area=173,X=3250*5,Y=2000*5;
constexpr Point entry{X+757,Y+152},gate{X+1327,Y+152},back{X+1322,Y+152};
constexpr Point center{X+1392,Y+152},exitPad{X+1362,Y+152},landing{X+1367,Y+152};
constexpr int Necropolis=1859,Tower=1860,Slaughter=1861,Knight=1862,Crypt=1863,Lich=1864,Guard=1865;
constexpr Point seats[]={{center.x-12,center.y-12},{center.x+17,center.y-5},{center.x-5,center.y+17}};
constexpr int maxHP[]={2000000*256,2500000*256,1500000*256};
// Frost Armor still removes 20% of the remaining damage on the two allies.
constexpr int mitigation=75;
constexpr int spellDamage=6250;
constexpr unsigned second=25;
constexpr float turn=6.28318530718f;
constexpr uint64_t walk[]={
#include "council_walk.inc"
};
inline bool floorAt(Point p){
 int col=(p.x-X)/5-148,row=(p.y-Y)/5;
 return col>=0&&col<int(std::size(walk))&&row>0&&row<60&&((walk[col]>>row)&1);
}
inline bool clear(Point p){
 for(int i:{-1,1})for(int j:{-1,1})if(!floorAt({p.x+i,p.y+j}))return false;
 return true;
}
inline bool arena(Point p){return p.x>=X+1350;}
inline int squared(Point a,Point b){int x=a.x-b.x,y=a.y-b.y;return x*x+y*y;}
inline Point safe(Point p,bool room){
 if(clear(p)&&arena(p)==room)return p;
 int best=INT32_MAX;Point found=room?center:entry;
 for(int col=room?271:148;col<(room?300:268);++col)for(int row=2;row<=57;++row){
  Point q{X+5*col+2,Y+5*row+2};
  if(clear(q)&&squared(q,p)<best){found=q;best=squared(q,p);}
 }
 return found;
}
inline Point polar(Point p,float range,float angle){
 return {p.x+int(std::round(range*std::cos(angle))),p.y+int(std::round(range*std::sin(angle)))};
}
inline Point towards(Point p,Point q,float dist){
 float d=std::max(1.f,float(std::sqrt(squared(p,q))));
 return {p.x+int(std::round((q.x-p.x)*dist/d)),p.y+int(std::round((q.y-p.y)*dist/d))};
}
inline bool lineHit(Point p,Point q,Point v,float radius){
 float along=float((v.x-p.x)*(q.x-p.x)+(v.y-p.y)*(q.y-p.y))/std::max(1,squared(p,q));
 float t=std::clamp(along,0.f,1.f);
 return std::hypot(v.x-p.x-(q.x-p.x)*t,v.y-p.y-(q.y-p.y)*t)<=radius;
}
struct Member {
 unsigned id=0,killFrame=0,missing=0;
 int hp=0;
 bool lethal=false,dead=false,paid=false;
 bool alive()const{return hp>0&&!lethal&&!dead;}
};
struct Site {Point at;int cls;unsigned id=0,next=0;bool spent=false;std::vector<std::pair<unsigned,int>> reinforcements;BossEvent::Cadence cadence{};};
struct Minion {unsigned id;int cls;bool sacrificed=false;};
enum Effect {Spike,Emergence,Barrage,Ice,Nova,Coil,Bolt,Plague,Swarm,Pact,Burrow,LastLord,Shard,Blast,Feast,Spawn,Decay,IceWave,IceBurst,Eruption,Comet,Reinforcement,Offering};
struct Shape {
 Effect kind;Point from,to;float r;unsigned start,end;
 // Subtile remainder of a travelling visual, never used by hit tests.
 float dx=0,dy=0;
};
struct IceFlight {unsigned id,born;Point origin;bool active;};
struct Shot {unsigned id;int cls;Point start,at,aim;unsigned born;};
struct Insect {float x,y;int hits;bool returning;unsigned next;Point goal{};};
struct Scene {
 Point viewer{};unsigned clock=0;bool hud=false;
 std::array<int,3> hp{};int bond=0;
 std::vector<Shape> shapes;
};
struct Battle {
 void* game=nullptr;unsigned last=0,n=0,seed=1,portals[2]{},cooldown=0;
 unsigned openingUntil=0;
 bool entered=false,active=false,ready=false,awarded=false;
 std::array<Member,3> bosses{};
 std::vector<Site> sites;
 std::vector<Minion> adds;
 std::vector<Shape> danger,tails;
 std::vector<Shot> shots;
 std::vector<Insect> flies;
 std::array<IceFlight,16> iceFlights{};
 unsigned nextRaise=0,nextCoil=0,nextPact=0,pact=0;
 unsigned nextSwarm=0,swarm=0,nextDig=0,dig=0;
 unsigned nextSpike=0,nextLane=0;int lanes=0;
 unsigned nextBarrage=0,nextNova=0,pulse=0,heal=0,command=0;
 Point tunnel{},locked{};
 Battle(){for(int i=0;i<3;++i)bosses[i].hp=maxHP[i];}
 int lost()const{return int(std::count_if(bosses.begin(),bosses.end(),[](auto& m){return !m.alive();}));}
 int bonus()const{return lost()==1?20:lost()==2?50:0;}
 // Shorten recasts only. Keep the final survivor's additional cooldown
 // reduction, attack telegraphs, channel durations and aura ticks independent.
 unsigned delay(unsigned frames)const{
  return lost()==2?(9*frames+8)/16:(3*frames+2)/4;
 }
 int scaled(int flat)const{return flat*(100+bonus())/100;}
 int taken(int i,int amount)const{
  int armor=i!=2&&bosses[2].alive()?80:100;
  return int(int64_t(amount)*(100-mitigation)*armor/10000);
 }
 void restore(int i,int permille){
  auto& m=bosses[i];
  if(m.alive())m.hp=std::min(maxHP[i],m.hp+int(int64_t(maxHP[i])*permille/1000));
 }
};
inline Battle state;
inline unsigned roll(unsigned n){state.seed=state.seed*1664525u+1013904223u;return (state.seed>>8)%n;}
inline void layout(){
 auto& sites=state.sites;
 auto add=[&](int x,int y,int cls){
  auto at=safe({X+5*x+2,Y+5*y+2},false);
  if(!inside(at,entry,18)&&!inside(at,gate,11))sites.push_back({at,cls});
 };
 for(int x:{162,182,204,224,246}){
  bool fork=x>=196&&x<=232;
  int row=fork?16:26;
  add(x,row,Necropolis);add(x+2,60-row,Slaughter);
  for(int z:{row-1,61-row})add(x+5,z,Tower);
 }
 auto pack=[&](int x,int y,int region){
  constexpr int types[][6]={
   {WC3::Ghoul,WC3::Ghoul,WC3::Ghoul,WC3::Abomination,WC3::Abomination,WC3::CryptFiend},
   {WC3::Necromancer,WC3::Ghoul,WC3::Ghoul,WC3::Abomination,WC3::Necromancer,WC3::CryptFiend},
   {WC3::CryptFiend,WC3::CryptFiend,WC3::CryptFiend,WC3::Ghoul,WC3::Ghoul,WC3::Abomination}
  };
  for(int i=0;i<6;++i){
   Point p=polar({X+5*x+2,Y+5*y+2},5+float(roll(6)),i*turn/6);
   if(!clear(p)||inside(p,entry,22)||inside(p,gate,9))continue;
   if(std::none_of(sites.begin(),sites.end(),[&](auto& b){return inside(p,b.at,b.cls>=Necropolis?6.f:2.f);}))
    sites.push_back({p,types[region][i]});
  }
 };
 for(int x=157;x<=254;x+=5){
  if(x>=192&&x<=237){pack(x,15,1);pack(x,19,1);pack(x,41,2);pack(x,45,2);}
  else for(int y:{25,30,35})pack(x,y,x>=239?int(roll(3)):0);
 }
}
}
