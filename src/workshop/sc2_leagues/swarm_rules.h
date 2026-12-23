#pragma once
#include <algorithm>
#include <array>
#include <unordered_map>
#include <vector>
#include <cmath>
#include <cstdint>
namespace Swarm {
using Point=Domain::Point;
using Domain::inside;
using Domain::pos;
constexpr int Area=172,Queen=1855,Tumor=1856,Pod=1857,Nydus=1806,Ultra=1807,Ling=1808;
constexpr int PrivateLing=729,Ascension=728,AscState=390,CreepState=391,CocoonState=392;
constexpr int X=2900*5,Y=2000*5;
constexpr Point center{X+1427,Y+152},entry{X+757,Y+152},gate{X+1327,Y+152},exitPad{X+1362,Y+152};
constexpr uint64_t mask[]={
#include "swarm_walk.inc"
};
inline bool floorAt(Point p){
 int col=(p.x-X)/5-148,z=(p.y-Y)/5;
 return col>=0&&col<int(std::size(mask))&&z>0&&z<60&&((mask[col]>>z)&1);
}
inline bool clear(Point p){
 for(int i:{-1,1})for(int j:{-1,1})if(!floorAt({p.x+i,p.y+j}))return false;
 return true;
}
inline bool inArena(Point p){return p.x>=X+1350;}
inline int dist(Point p,Point q){
 int x=p.x-q.x,y=p.y-q.y;return x*x+y*y;
}
inline Point safe(Point p,bool arena){
 if(inArena(p)==arena&&clear(p))return p;
 Point best=arena?center:entry;
 int64_t closest=INT64_MAX;
 for(int x=arena?271:149;x<(arena?300:268);++x)for(int z=5;z<=55;++z){
  Point q{X+5*x+2,Y+5*z+2};
  if(!floorAt(q))continue;
  q.x=std::clamp(p.x,q.x-2,q.x+2);q.y=std::clamp(p.y,q.y-2,q.y+2);
  if(!clear(q))q={X+5*x+2,Y+5*z+2};
  auto d=int64_t(p.x-q.x)*(p.x-q.x)+int64_t(p.y-q.y)*(p.y-q.y);
  if(d<closest){best=q;closest=d;}
 }
 return best;
}
constexpr double tau=6.283185307179586;
inline Point offset(Point q,int r,double a){return {q.x+int(std::lround(r*std::cos(a))),q.y+int(std::lround(r*std::sin(a)))};}
constexpr int base=4000000*256,nativeMax=8000000*256;
constexpr float novaRadius=27.f; // 18 yards, 1.5 subtiles per yard
constexpr unsigned wavePeriod=500;
struct Evolution{
 int points=0,life=base,failed=0;
 // Keep native fixed-point HP representable. Beyond eight million the same
 // percentage bar represents a larger pool and incoming hits scale accordingly.
 int64_t effective()const{return int64_t(base/100)*(100LL+points);}
 int maximum()const{return int(std::min<int64_t>(effective(),nativeMax));}
 double carry=0;
 int resolved(int hit){
  double raw=double(hit)*maximum()/effective()+carry;
  int units=int(raw);carry=raw-units;return units;
 }
 int mutations()const{return std::min(3,failed+(points>=33)+(points>=66)+(points>=100));}
 void gain(int delta){
  if(life<=0)return;
  int old=maximum();points=std::max(0,points+delta);
  life=std::max(256,int(int64_t(life)*maximum()/old));
  if(delta>0)life=int(std::min<int64_t>(maximum(),life+int64_t(maximum())*delta/1000));
 }
 void heal(int pct,int ceiling=100){
  if(life<=0)return;
  int64_t mx=maximum();
  life=std::max(life,int(std::min(mx*ceiling/100,life+mx*pct/100)));
 }
 int threshold(int percent)const{return int(int64_t(maximum())*percent/100);}
};
enum Type {Nova,Spike,Charge,Barrage,Storm,Blood,Infection,Apocalypse,Cleanse,SafeZone,Absorb,Blast};
struct Shape{
 Type kind;Point from,to;float radius;unsigned start,end;int series=0;
 bool hit(Point q)const{
  if(kind!=Charge&&kind!=Barrage)return inside(q,from,radius);
  double dx=to.x-from.x,dy=to.y-from.y;
  double t=std::clamp(((q.x-from.x)*dx+(q.y-from.y)*dy)/std::max(1.,dx*dx+dy*dy),0.,1.);
  return std::hypot(q.x-from.x-t*dx,q.y-from.y-t*dy)<=radius;
 }
};
struct Anchor{
 Point at;int cls;unsigned id=0,next=0;bool dead=false,paid=false;
 int hp=0;unsigned missing=0;int waves=0;BossEvent::Cadence cadence{};
};
struct UnitRef{unsigned id;int cls;bool permanent=false;bool arena=false;};
struct Scene{
 Point viewer{};unsigned clock=0;int evo=-1,mutations=0,adds=0,chambers=0;
 unsigned infection=0,consume=0,incubate=0,apocalypse=0;std::vector<Shape> shapes,impacts;
 std::array<Point,3> shelters{};
};
struct Hive {
 void* game=nullptr;unsigned last=0,n=0,seed=1,boss=0,portals[2]={},cooldown=0,missing=0;
 bool entered=false,arena=false,done=false,paid=false,paused=true,lethal=false;
 bool incubating=false,final=false,pendingFinal=false,apocUsed=false;
 Evolution evo;unsigned incubate=0,apoc=0,rest=0,exposed=0;
 unsigned nextEvo=75,regen=25,attack=45,pursue=0,reinforce=200,consume=500;
 unsigned novaUntil=0,nextUltra=0,infect=0,absorb=0,rage=0,blood=0,stage=0,nowBuff=0;
 unsigned openingUntil=0;
 std::unordered_map<Domain::Id,unsigned> bloodUntil;
 int stacks=0,rotation=0,spikes=0,salvos=0;
 unsigned viewer=0,killFrame=0,retries=0;bool requested=false;
 int count(bool arena)const{return int(std::count_if(army.begin(),army.end(),[arena](auto& a){return a.arena==arena;}));}
 unsigned volley=0;Point origin{};int phase=1;
 std::vector<Anchor> sites,pods;
 std::vector<UnitRef> army;
 std::vector<Shape> marks;
 // Render tails are never fed back into the damage or cast scheduler.
 std::vector<Shape> impacts;
 std::array<Point,3> shelters{};
 int totalPods()const{return int(std::count_if(pods.begin(),pods.end(),[](auto& a){return !a.dead;}));}
 bool channel()const{return incubating||pendingFinal||apoc||n<novaUntil||absorb||n<rest;}
 // Count time in the arena, including only frames with a successful first spawn.
 bool opening()const{return n<openingUntil;}
 bool shield()const{return opening()||lethal||done||incubating||pendingFinal;}
 int damage(int amount){
  if(shield()||amount<=0)return 0;
  int lost=std::min(evo.life,evo.resolved(n<exposed?amount:amount/4));
  if(phase==1&&evo.life-lost<=evo.threshold(66)){
   lost=std::max(0,evo.life-evo.threshold(66));incubating=true;phase=2;
  }else if(phase==2&&evo.life-lost<=evo.threshold(33)){
   lost=std::max(0,evo.life-evo.threshold(33));phase=3;pendingFinal=true;
  }
  if(phase==3&&(!apocUsed||apoc))lost=std::min(std::max(0,evo.life-256),lost);
  evo.life-=lost;if(!evo.life)lethal=true;
  return lost;
 }
 bool sheltered(Point q)const{for(auto a:shelters)if(inside(q,a,6))return true;return false;}
 bool creep(Point q)const{
  for(auto& a:sites)if(a.cls==Tumor&&a.dead&&inside(q,a.at,8))return false;
  return true;
 }
};
inline Hive h;
inline unsigned roll(unsigned n){return SC2League::Random(h.seed)%n;}
inline void layout(){
 for(int col:{161,177,196,212,230,246,258}){
  int i=int(h.sites.size()/3);
  h.sites.push_back({{X+5*col+2,Y+(i%2?192:112)},Nydus});
  h.sites.push_back({{X+5*col+2,Y+(i%2?112:192)},Tumor});
  h.sites.push_back({{X+5*(col+3)+2,Y+(i%2?208:96)},Tumor});
  for(auto& a:h.sites)if(!clear(a.at))a.at=safe(a.at,false);
 }
 for(int col=158;col<=258;col+=6)for(int z:{15,23,37,45}){
  if(!floorAt({X+col*5,Y+z*5}))continue;
  for(int k=0;k<4;++k){
   Point q{X+5*col+k%2*6,Y+5*z+k/2*6};
   if(!clear(q)||std::any_of(h.sites.begin(),h.sites.end(),[&](auto& a){return inside(q,a.at,5);}))continue;
   int list[]={1808,1808,1809,1810,1811,1812,1813,1814,1815,1816,1807};
   h.sites.push_back({q,list[roll(11)]});
  }
 }
}
}
