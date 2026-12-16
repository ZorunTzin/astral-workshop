#pragma once
#include <array>
#include <vector>
#include <algorithm>
#include <cstdint>
namespace SC2League {
constexpr bool TestAreas=false; // Normal 12% rolls also apply in Blood Moor / Cold Plains.
inline unsigned TestMask(int area){return TestAreas?(area==2?2u:area==3?1u:0u):0u;}
constexpr unsigned SpawnFrames=30*25,DeadlineFrames=60*25;
// Nydus buildings use 66% of the former 32..44-subtile ring.
inline double NydusRadius(unsigned roll){return (32+roll%13)*0.66;}
struct Point {int x=0,y=0;};
inline int Distance(Point a,Point b){return (a.x-b.x)*(a.x-b.x)+(a.y-b.y)*(a.y-b.y);}
inline bool Outdoor(int area){switch(area){case 2:case 3:case 4:case 5:case 6:case 7:case 26:case 27:case 40:case 41:case 42:case 43:case 44:case 45:case 76:case 77:case 78:case 80:case 81:case 82:case 83:case 104:case 105:case 106:case 110:case 111:case 112:case 113:case 117:case 118:return area!=40;default:return false;}}
inline unsigned Random(unsigned& seed){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;}
inline unsigned Roll(unsigned& seed){unsigned mask=0;for(int i=0;i<2;++i)if(Random(seed)%100<12)mask|=1u<<i;return mask;}
inline int MythicalChance(int kind,int lootPercent){return (kind==2||kind==3)?int(std::min<int64_t>(10000,int64_t(kind==2?500:100)*std::max(0,lootPercent)/100)):0;}
// The separate Trial-only Mythical roll is halved after the old 100% cap.
inline bool MythicalWin(int kind,int lootPercent,unsigned roll){return roll%20000<unsigned(MythicalChance(kind,lootPercent));}
inline int RewardTotal(int level){return 8+std::clamp(level,1,120)/10;}
inline int RewardShare(int total,int count,int index){return total/count+(index<total%count?1:0);}
inline int RewardTier(int level){return level<36?0:level<66?1:2;}
constexpr int PhotonCannon=1851,CannonKind=4;
inline bool Structure(int cls){
 // Pylon, Warpgate, Nexus, Nydus, Photon Cannon, Creep Tumor, Brood Chamber.
 return (cls>=1803&&cls<=1806)||cls==PhotonCannon||cls==1856||cls==1857;
}
struct Building {unsigned id=0;int cls=0,kind=0;Point at;bool dead=false,paid=false;unsigned diedAt=0;std::vector<int> roster;unsigned cursor=0;unsigned next=0,impact=0;int tx=0,ty=0,shotDamage=0;};
inline bool Protected(const std::vector<Building>& bs,unsigned index){
 if(index>=bs.size()||bs[index].dead)return false;
 auto& b=bs[index];if(b.kind==0||b.kind==3)return false;
 for(unsigned i=0;i<bs.size();++i)if(i!=index&&!bs[i].dead){if(b.kind==2)return true;if(bs[i].kind==0&&Distance(b.at,bs[i].at)<=24*24)return true;}
 return false;
}
inline std::vector<int> Composition(int race,unsigned n){
 // Unit indices are stable in bindings.h; each spawner rolls one complete roster.
 static const std::vector<int> protoss[]={
 {11,11,11,11,11,14,15,17,17},
 {12,12,12,12,12,13,13,13,13,18,18,19},
 {11,11,11,11,13,13,13,14,16,16,18},
 {12,12,12,12,12,11,11,15,14,17}};
 static const std::vector<int> zerg[]={
 {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,8,8,2,2,2,2,2,0},
 {1,1,1,1,1,1,1,1,1,1,4,4,4,4,3,3,3,5,6},
 {1,1,1,1,1,1,1,1,1,1,1,1,2,2,2,2,3,3,7,9,5},
 {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,4,4,8,6,0}};
 return race?zerg[n%4]:protoss[n%4];
}
}
