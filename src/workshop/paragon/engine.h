#pragma once
#include <array>
#include <cstdint>
#include <algorithm>
#include <limits>
namespace Paragon {
constexpr unsigned StartLevel=70;
constexpr unsigned MaxLevel=1000000; // arithmetic/storage bound, not a balance cap
constexpr unsigned Count=32,CategoryCount=8;
constexpr std::array<unsigned,9> Starts={0,4,9,14,18,22,25,29,32};
constexpr std::array<const char*,8> Categories={"ATTRIBUTES","LIFE & MANA","ATTACK & SPELLS","IMPALE & BLEED","SPLASH & AURAS","SUMMONS","DEFENSE & RECOVERY","MOVEMENT & LOOT"};
constexpr std::array<const char*,32> Names={"Strength","Dexterity","Vitality","Energy","Maximum life","Maximum mana","Flat life","Flat mana","Mana regeneration","Attack speed","Cast rate","Minimum damage","Physical damage","Elemental damage","Impale damage","Impale chance","Bleed damage","Bleed chance","Melee splash damage","Melee splash radius","Aura effect","Reservation efficiency","Summon damage","Summon life","Summon resistances","Elemental resistances","Magic resistance","Physical reduction","Life regeneration","Movement speed","Magic find","Gold find"};
constexpr std::array<unsigned,32> Rates={5,5,3,5,1,1,25,25,5,2,2,3,3,1,1,1,1,1,1,2,1,1,1,1,1,1,1,1,10,1,2,10};
struct State {uint64_t xp=0;std::array<uint32_t,32> points{};};
constexpr unsigned Category(unsigned index){for(unsigned c=0;c<8;++c)if(index<Starts[c+1])return c;return 8;}
constexpr unsigned Capacity(unsigned c){return c==0?MaxLevel:(c<8?(Starts[c+1]-Starts[c])*50:0);}
// 2000x test curve: 200,000,000 XP first level, +20,000,000 per following level.
constexpr uint64_t XpCostMultiplier=2000;
constexpr uint64_t Threshold(unsigned level){return XpCostMultiplier*(100000ull*level+5000ull*level*(level?level-1:0));}
inline unsigned Level(uint64_t xp){unsigned lo=0,hi=MaxLevel;while(lo<hi){unsigned mid=lo+(hi-lo+1)/2;if(Threshold(mid)<=xp)lo=mid;else hi=mid-1;}return lo;}
constexpr unsigned Budget(unsigned level,unsigned category){
 if(category>=8)return 0;
 if(category)return std::min((level+7-category)/8,Capacity(category));
 unsigned others=0;for(unsigned c=1;c<8;++c)others+=std::min((level+7-c)/8,Capacity(c));return level-others;
}
inline uint64_t Spent(const State& s,unsigned category){if(category>=8)return 0;uint64_t n=0;for(unsigned i=Starts[category];i<Starts[category+1];++i)n+=s.points[i];return n;}
inline bool Valid(const State& s){if(s.xp>Threshold(MaxLevel))return false;for(unsigned i=4;i<32;++i)if(s.points[i]>50)return false;for(unsigned c=0;c<8;++c)if(Spent(s,c)>Budget(Level(s.xp),c))return false;return true;}
inline unsigned Available(const State& s,unsigned c){auto b=Budget(Level(s.xp),c);auto n=Spent(s,c);return n<=b?unsigned(b-n):0;}
inline bool Allocate(State& s,unsigned index,int delta){if(index>=32||!delta||!Valid(s))return false;auto next=int64_t(s.points[index])+delta;if(next<0||next>(index<4?MaxLevel:50))return false;if(delta>0&&unsigned(delta)>Available(s,Category(index)))return false;s.points[index]=unsigned(next);return true;}
constexpr unsigned ClickMode(bool control,bool shift){return shift?2u:control?1u:0u;}
inline bool AllocateClick(State& s,unsigned index,bool add,unsigned mode){
 if(index>=32||mode>2||!Valid(s))return false;
 unsigned limit=add?std::min(Available(s,Category(index)),(index<4?MaxLevel:50)-s.points[index]):s.points[index];
 unsigned count=std::min(limit,mode==2?MaxLevel:mode==1?5u:1u);
 return count&&Allocate(s,index,add?int(count):-int(count));
}
inline bool Gain(State& s,unsigned charLevel,uint64_t xp){if(charLevel<StartLevel||!xp||!Valid(s))return false;auto old=s.xp;s.xp+=std::min(xp,Threshold(MaxLevel)-s.xp);return s.xp!=old;}
inline int Bonus(const State& s,unsigned i){return int(uint64_t(s.points[i])*Rates[i]);}
inline void Reset(State& s){s.points={};}
}
