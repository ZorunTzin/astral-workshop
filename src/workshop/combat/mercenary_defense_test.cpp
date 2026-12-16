#define main ExistingAuraTests
#include "aura_test.cpp"
#undef main

static bool owned=true,exists=true;
static int ticks=0,seenRate=0;
void* __fastcall OwnerOf(void* u){return owned&&u==&mercenary?&player:nullptr;}
void* __fastcall Lookup(void*,int type,unsigned id){
 if(type==1&&id==mercenary.id&&exists)return &mercenary;
 if(type==0&&id==player.id)return &player;
 return nullptr;
}
void __fastcall TickRegen(void*,void* u,int a,int b){
 assert(a==3&&b==5);++ticks;seenRate=GetUnit(u,74,0);
 SetUnit(u,6,GetUnit(u,6,0)+seenRate,0);
}
void CheckHit(Unit& target,bool reduced){
 unsigned char packet[0x180]{};packet[4]=3;
 int val=202;
 for(unsigned offset:{0x18u,0x20u,0x24u,0x2cu,0x30u,0x34u,0x38u,0x134u})
  std::memcpy(packet+offset,&val,4);
 SetUnit(&target,6,150,0);
 MercenaryDefense::Resolved(game,&target,packet);
 for(unsigned off:{0x18u,0x20u,0x2cu,0x30u,0x34u,0x134u})
  assert(Barbarian::ReadDamage(packet,off)==(reduced?101:202));
 assert(packet[4]==(reduced?1:3));
 assert(Barbarian::ReadDamage(packet,0x24)==202&&Barbarian::ReadDamage(packet,0x38)==202);
 if(reduced){
  int lethal=301;packet[4]=3;std::memcpy(packet+0x134,&lethal,4);
  MercenaryDefense::Resolved(game,&target,packet);
  assert(packet[4]==3&&Barbarian::ReadDamage(packet,0x134)==150);
 }
}
int main(){
 ExistingAuraTests();Frame(250);mercenary={};mercenary.type=1;mercenary.id=200;
 Curses::Find=Lookup;Curses::MinionOwner=OwnerOf;Curses::Owner=[](void*,void*)->void*{return nullptr;};
 Curses::Game=[](void*)->void*{return game;};
 Curses::BaseGet=[](void* u,int stat,unsigned){return static_cast<Unit*>(u)->stats[stat];};
 alignas(8) unsigned char md[80]{};void* ptr=md;std::memcpy(mercenary.native,&ptr,8);
 for(unsigned cls:{271u,338u,359u,560u,561u}){
  mercenary.cls=cls;owned=true;CheckHit(mercenary,true);
  assert(WorkshopCrushingResistanceScale(&mercenary,1000)==500);
  owned=false;CheckHit(mercenary,false);assert(WorkshopCrushingResistanceScale(&mercenary,1000)==1000);
 }
 owned=true;mercenary.cls=363;CheckHit(mercenary,false);CheckHit(player,false);
 mercenary.cls=338;
 Ramp::OriginalRegen=TickRegen;Ramp::BeforeRegen=[](void*) noexcept {};
 Ramp::OverrideRegen=MercenaryDefense::Regen;
 for(int state:{2,9,19,62,115}){
  mercenary.lists.clear();mercenary.stats[74]=20;
  mercenary.lists[state].stats[74]=-100;mercenary.lists[10].stats[74]=10;
  int before=ticks;Ramp::OnRegen(game,&mercenary,3,5);
  assert(ticks==before+1&&seenRate==-20&&mercenary.stats[74]==20);
  assert(GetUnit(&mercenary,74,0)==-70);
 }
 mercenary.lists[2].stats[74]=-60;
 Ramp::OnRegen(game,&mercenary,3,5);assert(seenRate==-50);
 owned=false;Ramp::OnRegen(game,&mercenary,3,5);assert(seenRate==-130);
 owned=true;mercenary.lists.clear();Ramp::OnRegen(game,&mercenary,3,5);assert(seenRate==20);
 mercenary.stats[74]=-80;Ramp::OnRegen(game,&mercenary,3,5);assert(seenRate==-40&&mercenary.stats[74]==-80);

 mercenary.lists[2].stats[74]=-100;mercenary.lists[10].stats[74]=30;
 Ramp::OnRegen(game,&mercenary,3,5);
 assert(seenRate==-60&&GetUnit(&mercenary,74,0)==-150&&mercenary.stats[74]==-80);
 mercenary.lists.clear();mercenary.stats[74]=0;
 // Both boss arenas. A failed carrier, real hit or lethal mark must each pay once.
 MonsterRuntime::Game=Domain::f.game=game;
 Arena::Level=[](const void* u) noexcept {return static_cast<const Unit*>(u)->room;};
 Curses::X=[](void* u){return static_cast<Unit*>(u)->x;};
 Curses::Y=[](void* u){return static_cast<Unit*>(u)->y;};
 static Unit boss,carrier;
 boss.type=1;boss.id=2;boss.cls=1852;mercenary.x=14225;
 SetUnit(&mercenary,7,10000*256,0);SetUnit(&mercenary,41,0,0);
 for(bool hive:{false,true}){
  mercenary.room=hive?172:171;
  for(bool native:{false,true}){
   Pulse::OriginalCreate=[](void*,void*)->void*{return &carrier;};
   Curses::NativeMissileHit=[](void* g,void*,void* v,int){
    unsigned char packet[0x180]{};int value=1000*256;
    std::memcpy(packet+0x134,&value,4);
    Domain::resolve(g,&boss,v,packet);
    MercenaryDefense::Resolved(g,v,packet);
    SetUnit(v,6,GetUnit(v,6,0)-Barbarian::ReadDamage(packet,0x134),0);
    return 1;
   };
   if(!native)Curses::NativeMissileHit=nullptr;
   SetUnit(&mercenary,6,10000*256,0);
   Domain::hurt(&boss,MonsterRuntime::Key(&mercenary),{{},0,2,75,1000,false,false,Domain::Plasma},hive);
   assert(GetUnit(&mercenary,6,0)==5750*256);
   Domain::hurt(&boss,MonsterRuntime::Key(&mercenary),{{},0,2,100,1000,false,true,Domain::Storm},hive);
   assert(GetUnit(&mercenary,6,0)==2875*256);
  }
 }
 puts("PASS all five mercenary classes, ownership, direct hits, lethal boundary, CB, periodic drain, healing and both boss paths");
}
