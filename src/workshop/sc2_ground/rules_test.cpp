#include "rules.h"
#include <cassert>
int main(){using namespace SC2Ground;
 Burrow b;assert(!b.attacks());assert(b.step(100,true)==1);assert(b.rooted()&&!b.attacks());assert(b.step(134,true)==0);assert(b.step(135,true)==2);assert(b.attacks());assert(b.step(136,false)==3);assert(!b.attacks());assert(b.step(166,false)==4&&!b.rooted());
 assert(SpawnBudget(0)==2&&SpawnBudget(3)==1&&SpawnBudget(4)==0&&SpawnBudget(9)==0);assert(ExpireChild(300,300,true)&&ExpireChild(1,300,false)&&!ExpireChild(299,300,true));
 Shield s;s.init(4000);assert(s.value==1000);assert(s.absorb(300,20)==0&&s.value==700);assert(s.absorb(900,21)==200&&s.value==0);s.regen(195);assert(s.value==0);s.regen(196);assert(s.value==50);s.regen(197);assert(s.value==50);s.regen(221);assert(s.value==100);
 assert(SpellDamage(-50)==10&&SpellDamage(2000)==408);assert(Protoss(Kind::Archon)&&!Protoss(Kind::Locust));assert(EchoFrames(6,0)==16&&EchoFrames(0,0)==1&&EchoFrames(1000,0)==100);return 0;
}
