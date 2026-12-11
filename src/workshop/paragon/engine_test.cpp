#include "engine.h"
#include <cassert>
#include <iostream>
int main(){using namespace Paragon;State a,b;
 assert(Threshold(1)==200000000ull);assert(Threshold(2)-Threshold(1)==220000000ull);
 State slow;assert(Gain(slow,70,199999999));assert(Level(slow.xp)==0);assert(Gain(slow,70,1));assert(Level(slow.xp)==1);
 assert(!Gain(a,69,Threshold(1)));assert(Gain(a,70,Threshold(1)));assert(Level(a.xp)==1);assert(b.xp==0);
 assert(Allocate(a,0,1));assert(!Allocate(a,4,1));assert(!Allocate(a,0,1));assert(Allocate(a,0,-1));assert(!Allocate(a,0,-1));
 a.xp=Threshold(2000);for(unsigned i=0;i<32;++i)assert(Allocate(a,i,50));assert(!Allocate(a,4,1));assert(Valid(a));
 a.xp=Threshold(2008);assert(Available(a,0)==408);for(unsigned c=1;c<8;++c)assert(Available(a,c)==0);
 assert(Bonus(a,6)==1250&&Bonus(a,9)==100&&Bonus(a,11)==150);
 Reset(a);assert(a.xp==Threshold(2008));assert(Available(a,0)==608);
 a.points[5]=51;assert(!Valid(a));a={};a.points[0]=1;assert(!Valid(a));
 a={};assert(Gain(a,120,UINT64_MAX));assert(Level(a.xp)==MaxLevel);assert(!Gain(a,120,1));
 for(unsigned l:{0u,1u,2u,799u,800u,801u,1000000u}){assert(Level(Threshold(l))==l);if(l)assert(Level(Threshold(l)-1)==l-1);unsigned n=0;for(unsigned c=0;c<8;++c)n+=Budget(l,c);assert(n==l);}
 std::cout<<"PASS independent XP, unlock, category budgets, refunds, caps, stat replacements, corrupt state, overflow and 120+ progression\n";
 State clicks;clicks.xp=Threshold(52);
 assert(ClickMode(false,false)==0&&ClickMode(true,false)==1&&ClickMode(false,true)==2&&ClickMode(true,true)==2);
 assert(AllocateClick(clicks,4,true,1)&&clicks.points[4]==5);
 assert(AllocateClick(clicks,4,true,2)&&clicks.points[4]==7&&Available(clicks,1)==0);
 assert(!AllocateClick(clicks,4,true,1));assert(AllocateClick(clicks,4,false,1)&&clicks.points[4]==2);
 assert(AllocateClick(clicks,4,false,2)&&clicks.points[4]==0);
 clicks.xp=Threshold(2000);assert(Allocate(clicks,4,48));assert(AllocateClick(clicks,4,true,1)&&clicks.points[4]==50);
 assert(!AllocateClick(clicks,4,true,2));assert(Available(clicks,0)==600);
 assert(AllocateClick(clicks,0,true,2)&&clicks.points[0]==600);assert(Valid(clicks));
 clicks={};clicks.xp=Threshold(8);assert(AllocateClick(clicks,4,true,1)&&clicks.points[4]==1);
 State last;last.xp=Threshold(56);assert(AllocateClick(last,31,true,1)&&last.points[31]==5);assert(AllocateClick(last,31,true,2)&&last.points[31]==7);assert(!AllocateClick(last,32,true,0));
 std::cout<<"PASS Ctrl/Shift batch allocation, modifier priority, remaining budget, stat caps and refunds\n";
}
