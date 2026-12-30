#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
namespace Ailments {
enum Element {Fire,Lightning,Cold,Magic,Poison,Physical,Count};
enum Reaction {None,Overload,ThermalShock,Combustion,Superconduct,Discharge,SoulRot,Shatter,Rupture};
struct Pair {int a,b;Reaction reaction;};
inline constexpr Pair pairs[]={
 {Fire,Lightning,Overload},{Fire,Cold,ThermalShock},{Fire,Poison,Combustion},
 {Cold,Lightning,Superconduct},{Magic,Lightning,Discharge},{Magic,Poison,SoulRot},
 {Physical,Cold,Shatter},{Physical,Fire,Rupture}
};
constexpr unsigned statusFrames=5*25;
constexpr unsigned conductFrames=4*25, pulseFrames=3*25;
constexpr int resist[]={39,41,43,37,45,36};
// D2R 0x138-byte resolved record, verified by the loader's controlled
// elemental hits (floating-damage/NATIVE-CONTRACT.md). 0x24 is burn.
// Both incoming hits and outgoing reaction packets use these fixed fields.
inline constexpr int offset[Count]={0x20,0x2c,0x34,0x30,0x38,0x18};
constexpr int amount(std::int64_t n){return int(std::clamp<std::int64_t>(n,0,0x3fffffff));}
constexpr int percent(int n,int p){return amount(std::int64_t(n)*p/100);}
constexpr int chance(int base,int extra){return base>0?std::min(100,base+extra):0;}
struct Effect {
 unsigned owner=~0u,end=0,next=0;
 int power=0,stacks=0,bonus=0,skill=0;
 // Keep the original seed across jumps. Each new victim applies its own
 // defenses once, without compounding vulnerabilities down the chain.
 int seed=0;
 bool active(unsigned n)const{return end>n;}
};
struct Result {
 Reaction reaction=None;
 int partner=-1,power=0,stored=0;
 bool changed=false,freeze=false;
};
struct Status {
 std::array<Effect,Count> effects{};
 unsigned recovery=0,frozen=0,stagger=0;
 int store=0;
 int shock(unsigned n,bool boss)const{
  const auto& s=effects[Lightning];return s.active(n)?(15+5*s.stacks)/(boss?2:1):0;
 }
 int slow(unsigned n,bool boss)const{
  const auto& s=effects[Cold];return s.active(n)?(20+10*s.stacks)/(boss?2:1):0;
 }
 void absorb(unsigned n,int dealt){
  if(effects[Magic].active(n))store=amount(std::int64_t(store)+percent(dealt,20));
 }
 // A new hit can complete one pair. Prefer the soonest expiry, with table
 // order as a deterministic tie breaker. Never consume a third effect.
 Result apply(int k,unsigned n,unsigned owner,int skill,int power,int bonus,bool boss,int spreadSeed=0,bool canCombust=true){
  Result out;
  if(k<0||k>=Count||power<=0)return out;
  auto& e=effects[k];
  if(!spreadSeed&&n>=recovery){
   for(auto pair:pairs){
    if(pair.reaction==Combustion&&!canCombust)continue;
    const int other=pair.a==k?pair.b:pair.b==k?pair.a:-1;
    if(other<0||!effects[other].active(n))continue;
    if(out.partner!=-1&&effects[out.partner].end<=effects[other].end)continue;
    out.partner=other;out.reaction=pair.reaction;
   }
   if(out.partner!=-1){
    out.changed=true;
    out.power=amount((std::int64_t(power)+effects[out.partner].power)/2);
    if(k==Magic||out.partner==Magic){
     // An active reservoir already absorbed this hit in hit(). When magic
     // completes the pair there was no reservoir yet. Seed both components.
     out.stored=store;
     if(out.reaction==Discharge&&k==Magic&&!e.active(n))
      out.stored=percent(power,20)+percent(effects[Lightning].power,20);
     store=0;
    }
    if(k==Cold||out.partner==Cold)frozen=0;
    effects[out.partner]={};e={};recovery=n+25;
    return out;
   }
  }
  bool continuing=e.active(n);
  if(k==Fire&&continuing&&percent(power,100+bonus)<percent(e.power,100+e.bonus))return out;
  if(k==Magic&&continuing)return out; // do not postpone the nova
  int stacks=(k==Cold||k==Lightning)&&continuing?std::min(3,e.stacks+1):1;
  unsigned next=0;
  if(k==Fire)next=continuing?e.next:n+25;
  if(k==Lightning&&stacks==3)next=continuing&&e.next?e.next:n+13;
  if(k==Cold&&stacks==3&&e.stacks<3&&!boss){frozen=n+38;out.freeze=true;}
  if(k==Magic){store=percent(power,20);}
  e={owner,n+statusFrames,next,power,stacks,bonus,skill,spreadSeed};
  out.changed=true;
  return out;
 }
};
}
