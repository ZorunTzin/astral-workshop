#include "engine.h"
#include "bindings.h"
#include <cassert>
#include <cstdio>
int main(){using namespace SC2League;
 for(unsigned r=0;r<130;++r)assert(NydusRadius(r)==(32+r%13)*0.66);
 for(int loot:{100,200,500,1000}){int nexus=0,nydus=0;for(unsigned r=0;r<20000;++r){nexus+=MythicalWin(2,loot,r);nydus+=MythicalWin(3,loot,r);}assert(nexus==5*loot&&nydus==loot);}
 assert(MythicalChance(2,100000)==10000&&MythicalChance(3,100000)==10000&&MythicalChance(0,100)==0&&MythicalChance(1,100)==0&&MythicalChance(2,-1)==0);

 assert(MythicalWin(2,100000,9999)&&!MythicalWin(2,100000,10000));
 std::vector<Building> bs(5);bs[0].kind=2;bs[1].kind=0;bs[1].at={-14,-7};bs[2].kind=0;bs[2].at={14,7};bs[3].kind=1;bs[3].at={-14,10};bs[4].kind=1;bs[4].at={14,-10};
 assert(Protected(bs,0)&&!Protected(bs,1)&&!Protected(bs,2)&&Protected(bs,3)&&Protected(bs,4));
 bs[1].dead=true;assert(!Protected(bs,3)&&Protected(bs,4)&&Protected(bs,0));bs[2].dead=true;assert(!Protected(bs,4)&&Protected(bs,0));bs[3].dead=bs[4].dead=true;assert(!Protected(bs,0));
 bs.push_back({});bs.back().kind=CannonKind;bs.back().at={0,13};
 assert(Protected(bs,0)&&!Protected(bs,5));bs[2].dead=false;assert(Protected(bs,5));
 bs[2].dead=true;bs[5].dead=true;assert(!Protected(bs,0));
 for(int l=1;l<=120;++l)for(int n:{4,5}){int sum=0;for(int i=0;i<n;++i)sum+=RewardShare(RewardTotal(l),n,i);assert(sum==RewardTotal(l));}
 for(int race=0;race<2;++race)for(int i=0;i<4;++i){auto r=Composition(race,i);assert(r.size()>=9);for(int j:r){assert(j>=0&&j<int(std::size(Units)));assert(Originals[j]!=1790&&Originals[j]!=1799);}if(race)assert(std::count(r.begin(),r.end(),1)>=10);}
 assert(SpawnFrames==750&&DeadlineFrames==1500);assert(!Outdoor(1)&&!Outdoor(8)&&!Outdoor(9)&&!Outdoor(40)&&Outdoor(2)&&Outdoor(111));assert(RewardTier(35)==0&&RewardTier(36)==1&&RewardTier(65)==1&&RewardTier(66)==2);
 unsigned seed=19;int counts[2]{};for(int i=0;i<100000;++i){auto m=Roll(seed);for(int k=0;k<2;++k)counts[k]+=(m>>k)&1;}for(int n:counts)assert(n>11500&&n<12500);
 puts("PASS SC2 protection graph, reward conservation, rosters, outdoor filtering and 12% rolls");
}
