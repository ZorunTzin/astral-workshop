#define main AuraBase
#include "aura_test.cpp"
#undef main
namespace A=Ailments;
Unit mob[6],missile,child;
unsigned hits=0;
int dmg=0,packed[16]{};
// Independent fixture from the loader's 0x138-byte elemental probe.
// Never use the runtime offset table to construct or validate these hits.
constexpr unsigned fields[]={0x20,0x2c,0x34,0x30,0x38,0x18};
std::array<int,6> delivered{};
int __fastcall get(void* u,int s,unsigned layer){
 if(s==251&&layer<16&&u==&player)return packed[layer];
 return GetUnit(u,s,layer);
}
void* __fastcall lookup(void*,int type,unsigned id){
 if(type==0)return id==player.id?&player:nullptr;
 if(type==1)for(auto& u:mob)if(u.id==id)return &u;
 return nullptr;
}
// The game's damage finalizer reacts to an already committed HP value.
// In particular this stub must never subtract life on behalf of the mod.
void __fastcall finalize(void*,void*,void* v,void* p){
 int value=Barbarian::ReadDamage(p,0x134);
 assert(A::secondary&&Curses::ProcDepth&&value>0);
 int parts=0;
 for(int k=0;k<6;k++){
  int amount=Barbarian::ReadDamage(p,fields[k]);
  if(amount){assert(amount==value);delivered[k]+=amount;++parts;}
 }
 assert(parts==1);
 ++hits;dmg+=value;
 assert(bool(static_cast<unsigned char*>(p)[4]&2)==(get(v,6,0)==0));
}
void reset(){
 WorkshopPlayer::SessionKey+=2;Frame(100);
 player={};player.mode=10;player.stats[6]=100000;hits=dmg=0;delivered={};
 for(unsigned i=0;i<6;i++){
  auto& v=mob[i];v={};v.type=1;v.cls=5;v.id=100+i;v.x=20+i;v.stats[6]=100000;
  void* p=&v;std::memcpy(game+0x2630+i*8,&p,8);
 }
 WorkshopPlayer::Id=player.id;
 for(auto& n:packed)n=100*257;
 missile={};missile.id=51;missile.cls=62;missile.type=3;
 child=missile;child.id++;
 assert(A::ready(game));
}
void step(unsigned n){Frame(n);A::frame(game);}
void cast(int id,int k,int power=1000){
 auto* s=A::spell(id);assert(s&&s->kind==k);
 A::proc(&player,mob,*s,power);
}
void packet(void* attacker,unsigned field,int power,unsigned short flags,bool shock=false){
 alignas(8) unsigned char d[0x138]{};
 std::memcpy(d+4,&flags,2);
 std::memcpy(d+field,&power,4);std::memcpy(d+0x134,&power,4);
 if(shock)A::amplify(game,mob,d);
 A::hit(game,attacker,mob,d);
}
void impact(int kind,int power=1000,unsigned flags=1,bool shock=false){
 packet(&player,fields[kind],power,static_cast<unsigned short>(flags),shock);
}
void runRules(){
 using namespace Ailments;
 assert(spell(47)->chance==20&&spell(56)->chance==50&&spell(234)->chance==4);
 assert(!spell(49)&&!spell(10)&&!spell(62)&&!spell(0));
 assert(chance(0,200)==0&&chance(3,8)==11&&chance(10,98)==100);
 for(auto pair:pairs)for(int swap:{0,1}){
  int i=swap?pair.a:pair.b,j=swap?pair.b:pair.a;
  Status t{};
  assert(!t.apply(i,0,1,1,100,0,false).reaction);
  auto r=t.apply(j,1,1,1,120,0,false);
  assert(r.reaction==pair.reaction&&r.power==110&&!t.effects[i].end&&!t.effects[j].end);
  assert(!t.apply(i,1,1,1,100,0,false).reaction);
  assert(!t.apply(j,25,1,1,120,0,false).reaction);
  assert(t.apply(i,26,1,1,100,0,false).reaction==pair.reaction);
  assert(!t.effects[i].end&&!t.effects[j].end);
 }
 Status z{};
 z.apply(Cold,0,1,1,100,0,false);z.apply(Poison,1,1,1,100,0,false);
 assert(z.apply(Fire,2,1,1,100,0,false).reaction==ThermalShock&&z.effects[Poison].end);
 for(bool boss:{false,true}){
  Status frost{},shock{};
  for(int n=1;n<=4;n++){
   auto r=frost.apply(Cold,n,1,1,100,0,boss);assert(r.freeze==(n==3&&!boss));
   shock.apply(Lightning,n,1,1,100,0,boss);
   assert(shock.shock(n,boss)==(15+5*std::min(n,3))/(boss?2:1));
   assert(frost.slow(n,boss)==(20+10*std::min(n,3))/(boss?2:1));
  }
  assert(shock.shock(128,boss)&&frost.slow(128,boss));
  assert(!shock.shock(129,boss)&&!frost.slow(129,boss));
 }
 static_assert(percent(1000,15)==150);
}
void runSources(){
 reset();
 for(auto& s:A::Spells){
  reset();
  player.mode=Evolved::castMode(s.id);
  if(s.id==64||s.id==229||s.id==251){
   auto m=s.id==64?260:s.id==229?453:385;missile.cls=m;
   Pulse::Params p{};p.owner=&player;p.origin=&player;p.missile=m;p.skill=s.id;p.level=10;
   PoeMythicals::ExtraSpawn=true;A::created(game,&p,&missile);assert(!A::shot(&missile).skill);PoeMythicals::ExtraSpawn=false;
   A::created(game,&p,&missile);assert(A::shot(&missile).skill==s.id);
   A::beforeTick(game,&missile);
  }else{
   A::begin(game,&player,s.id,1);assert(A::manual.skill==s.id);
  }
  impact(s.kind,1000,33);assert(!A::find(mob));
  impact(s.kind);
  assert(A::find(mob)&&A::find(mob)->effects[s.kind].stacks==1);
  A::manual={};A::finishTick();
 }
 reset();
 Pulse::Params p{};p.owner=&player;p.origin=&player;p.missile=62;p.skill=47;p.level=3;
 A::begin(game,&player,49,10);A::created(game,&p,&missile);assert(!A::shot(&missile).skill);
 Curses::ProcDepth=1;A::begin(game,&player,47,10);Curses::ProcDepth=0;assert(!A::manual.skill);
 A::begin(game,&player,47,10);A::created(game,&p,&missile);A::manual={};
 A::beforeTick(game,&missile);p.origin=&missile;A::created(game,&p,&child);A::finishTick();
 assert(A::shot(&child).skill==47);
 Amazon::CurrentHitMissile=&child;
 Evolved::sending=true;impact(0);Evolved::sending=false;assert(!A::find(mob));
 player.mode=7;impact(0);assert(A::find(mob)->effects[0].end==225);
 Amazon::CurrentHitMissile=nullptr;
 WorkshopPlayer::SessionKey+=2;step(100);
 assert(!A::shot(&child).skill&&!A::find(mob));
 reset();
 Curses::ProcDepth=1;
 {A::Impact i(player.id,230,true);impact(2);}
 Curses::ProcDepth=0;assert(A::find(mob)->effects[2].end);
}
void chains(){
 // An unidentified child may be a genuine split missile, lingering
 // terrain or an unrelated proc made during the same native callback.
 struct Route{int skill,root,next;bool allowed;};
 for(auto route:{Route{56,101,240,false}, {483,869,874,false},
                 {229,453,452,true},{229,452,455,false},{476,856,861,false},
                 {398,690,695,false},{398,690,716,false},{398,690,240,false},
                 {51,68,69,true},{482,865,866,true},{64,260,261,true},
                 {64,260,262,true},{59,158,162,true},{53,93,267,true},
                 {47,62,192,false},{47,62,874,false},{47,62,101,false}}){
  reset();player.mode=Evolved::castMode(route.skill);
  Pulse::Params p{};p.owner=&player;p.origin=&player;p.level=1;
  p.skill=route.skill;p.missile=missile.cls=route.root;
  A::begin(game,&player,route.skill,1);A::created(game,&p,&missile);A::manual={};
  assert(A::shot(&missile).skill==route.skill);
  A::beforeTick(game,&missile);p.origin=&missile;p.missile=child.cls=route.next;
  for(int id:{0,route.skill}){
   p.skill=id;A::created(game,&p,&child);
   assert(A::shot(&child).skill==(route.allowed?route.skill:0));
  }
  PoeMythicals::CastDepth=1;A::begin(game,&player,49,1);
  assert(!A::current().skill);A::created(game,&p,&child);assert(!A::shot(&child).skill);
  PoeMythicals::CastDepth=0;assert(A::current().skill==route.skill);A::finishTick();
 }
 reset();packed[7]=0;SetSelectors::Random=1;
 cast(51,A::Fire);const auto first=SetSelectors::Random;
 assert(A::find(mob)&&!A::find(mob)->effects[A::Fire].end);
 packed[7]=100;
 for(unsigned n=100;n<113;++n){step(n);cast(51,A::Fire);assert(first==SetSelectors::Random);}
 A::proc(&player,mob+1,*A::spell(51),1000);
 assert(A::find(mob+1)->effects[A::Fire].power==1000);
 step(113);cast(51,A::Fire);
 assert(A::find(mob)->effects[A::Fire].power==1000);
 cast(482,A::Fire,1500);cast(482,A::Fire,2000);
 assert(A::find(mob)->effects[A::Fire].power==1500);
}
void discharge(){
 for(bool amplified:{false,true})for(bool magicFirst:{false,true}){
  reset();packed[12]=0;
  for(int id:{magicFirst?84:48,magicFirst?48:84}){
   A::manual={player.id,id};impact(A::spell(id)->kind,1000,1,amplified);A::manual={};
  }
  auto t=A::find(mob);assert(t&&!t->store&&!t->effects[A::Lightning].end&&!t->effects[A::Magic].end);
  step(101);int value=amplified&&!magicFirst?1980:1800;
  assert(hits==5&&dmg==5*value&&mob[0].stats[6]==100000-value);
  step(177);assert(hits==5);
 }
 reset();packed[12]=10*256;
 cast(84,A::Magic);impact(A::Physical,500);mob[1].stats[41]=100;
 A::manual={player.id,48};impact(A::Lightning);A::manual={};step(101);
 assert(hits==5&&dmg==10450&&mob[1].stats[6]==100000);
}
void spreadDefense(){
 reset();packed[12]=0;mob[1].stats[39]=100;mob[2].stats[39]=80;
 std::array<unsigned char,64> data{};data[0x1a]=8;data[0x20]=28;
 auto ptr=data.data();std::memcpy(reinterpret_cast<unsigned char*>(mob+3)+0x10,&ptr,8);
 cast(47,A::Fire);mob[0].stats[6]=0;step(101);step(126);
 assert(hits==3&&mob[1].stats[6]==100000&&mob[2].stats[6]==99970);
 assert(mob[3].stats[6]==99963&&mob[4].stats[6]==99850&&!A::find(mob+5));
 // A vulnerable target must not double the seed again on every jump.
 reset();packed[12]=0;mob[1].stats[39]=mob[4].stats[39]=-100;
 cast(47,A::Fire);mob[0].stats[6]=0;step(101);mob[1].stats[6]=0;step(102);
 assert(A::find(mob+4)->effects[A::Fire].power==2000);
}
void timedEffects(){
 reset();packed[12]=0;
 cast(47,0);cast(47,0,500);assert(A::find(mob)->effects[0].power==1000);
 for(unsigned n=101;n<=225;n++)step(n);
 assert(hits==5&&dmg==750&&!A::find(mob));
 reset();packed[12]=0;cast(84,3);step(110);impact(5,500);step(224);assert(hits==0);step(225);
 assert(hits==6&&dmg==1800);
 reset();cast(45,2);cast(45,2);cast(45,2);
 assert(get(mob,67,0)==-50&&get(mob,68,0)==-50&&get(mob,105,0)==-50);
 assert(GetList(mob,1));cast(47,0);step(101);
 assert(!GetList(mob,1)&&!get(mob,67,0)&&hits==1);
 reset();mob->cls=Domain::Boss;cast(47,0);assert(!A::find(mob));
 reset();mob->cls=Throne::King;cast(47,0);assert(!A::find(mob));
 reset();mob->cls=Titan::Boss;cast(47,0);assert(!A::find(mob));
 reset();mob->cls=156;for(int i=0;i<3;i++)cast(45,2);
 assert(get(mob,67,0)==-25&&!GetList(mob,1));
 reset();cast(154,5);assert(get(mob,36,0)==-20&&get(mob,171,0)==-50);
 cast(47,0);assert(!get(mob,36,0)&&!get(mob,171,0));
 step(101);step(126);step(151);assert(hits==18);
 reset();cast(45,2);cast(48,1);
 for(int r:A::resist)assert(get(mob,r,0)==-15);
 step(200);assert(!get(mob,39,0));
 reset();cast(47,0);step(104);mob->stats[6]=0;step(105);
 assert(A::targets.size()==3&&hits==0);
 reset();cast(48,1);cast(48,1);cast(48,1);
 for(int n=101;n<=225;n++)step(n);
 assert(hits==10);
 reset();cast(92,4);mob->stats[6]=0;step(101);step(126);step(151);assert(hits==15);
 reset();cast(84,3);mob->stats[6]=0;step(101);assert(hits==5);
 reset();cast(45,2);cast(45,2);cast(45,2);mob->stats[6]=0;step(101);assert(hits==5);
 reset();cast(47,0);cast(48,1);step(101);assert(hits==12); // both elements
 reset();cast(45,2);cast(154,5);step(101);assert(hits==6);
 reset();cast(84,3);cast(48,1);step(101);assert(hits==5);
 reset();cast(84,3);cast(92,4);step(101);step(126);step(151);assert(hits==3);
 reset();cast(47,0);mob->stats[39]=100;step(125);assert(!hits);
 reset();cast(47,0);WorkshopPlayer::SessionKey+=2;step(125);
 assert(!hits&&A::targets.empty()&&A::pending.empty());
}
// Poison times are native floating-point frame numbers, independent
// from the map-backed mock lists used by all other status effects.
struct Dot {unsigned char padding[0x24]{};float end=0;int rate=0;};
Dot dot;
void poisonTest(){
 reset();packed[12]=0;
 Ramp::OriginalList=[](void* u,int state)->void*{
  if(u==mob&&state==2)return dot.end>Ramp::Frame(game)?&dot:nullptr;
  return GetList(u,state);
 };
 Ramp::SetExpiry=[](void* p,int n){if(p==&dot)dot.end=float(n);else Expiry(p,n);};
 Ramp::Get=[](unsigned char version,void* p,int stat,unsigned layer){
  return p==&dot?dot.rate:Get(version,p,stat,layer);
 };
 Ramp::Set=[](unsigned char version,void* p,int stat,int value,unsigned layer){
  if(p==&dot){assert(stat==74);dot.rate=value;}else Set(version,p,stat,value,layer);
 };
 A::begin(game,&player,92,1);A::observePoison(mob,nullptr);
 dot.end=151;dot.rate=-10;A::manual={};step(101);
 assert(get(mob,45,0)==-25);
 cast(47,0);assert(!get(mob,45,0));step(102);
 assert(hits==1&&dmg==1250&&!dot.rate&&dot.end==102);
 step(103);assert(!GetList(mob,A::FirstState+A::Poison)&&hits==1);
 reset();dot.end=180;dot.rate=-10;
 A::begin(game,&player,92,1);A::observePoison(mob,&dot);
 impact(A::Poison,0);A::manual={};step(101);assert(!A::find(mob));
 // Fire after poison expiry must not spend either status for zero damage.
 reset();packed[12]=0;dot.end=150;dot.rate=-10;cast(92,A::Poison);
 step(151);cast(47,A::Fire);step(152);
 assert(!hits&&!A::find(mob)->recovery&&get(mob,45,0)==-25);
 assert(A::find(mob)->effects[A::Fire].active(152));
 cast(45,A::Cold);step(153);assert(hits==1&&dmg==2500&&get(mob,45,0)==-25);
 // A packet and its list are a single roll, even when poison comes last.
 reset();packed[12]=0;dot={};cast(47,A::Fire);
 A::manual={player.id,92};A::observePoison(mob,nullptr);impact(A::Poison,10);
 A::manual={};dot.end=151;dot.rate=-10;step(101);
 assert(hits==1&&dmg==1250&&!dot.rate&&!get(mob,45,0)&&A::find(mob)->recovery==126);
 // A fresh poison placed after the trigger belongs to the next attack.
 reset();packed[12]=2560;dot.end=150;dot.rate=-10;cast(92,A::Poison);cast(47,A::Fire);
 assert(!dot.rate);dot.end=170;dot.rate=-20;step(101);
 assert(hits==1&&dmg==2200&&dot.rate==-20&&dot.end==170);
 // A large remaining poison is converted at its full value, never added twice.
 reset();packed[12]=0;dot.end=200;dot.rate=-40;
 cast(92,A::Poison);cast(47,A::Fire);step(101);
 assert(hits==1&&dmg==4000&&!dot.rate&&get(mob,6,0)==96000);
 reset();dot.end=150;dot.rate=-10;cast(92,A::Poison);
 Curses::ListOwnerId=[](void*)->int{return 101;};cast(47,A::Fire);step(101);
 assert(!hits&&dot.rate==-10&&!A::find(mob)->recovery);Curses::ListOwnerId=nullptr;
 Curses::ListOwnerId=[](void*)->int{return player.id;};
 Curses::ListOwnerType=[](void*)->int{return 1;};
 assert(!A::ownPoison(&dot,player.id));
 Curses::ListOwnerType=[](void*)->int{return 3;};
 assert(!A::ownPoison(&dot,player.id));
 A::flights[player.id]={player.id,118,{player.id,92}};
 assert(A::ownPoison(&dot,player.id)&&!A::ownPoison(&dot,player.id+1));
 Curses::ListOwnerType=Curses::ListOwnerId=nullptr;
 // A rejected weaker poison must not detonate an earlier, stronger one.
 for(bool observed:{false,true}){
  reset();dot.end=180;dot.rate=-22;cast(47,A::Fire);A::manual={player.id,92};
  if(observed)A::observePoison(mob,&dot);
  impact(A::Poison,observed?22:5);A::manual={};step(101);
  assert(!hits&&dot.rate==-22&&A::find(mob)->effects[A::Fire].active(101));
 }
 reset();packed[12]=0;cast(84,3);
 Frame(225);assert(A::ready(game));cast(84,3);step(225);
 assert(hits==6&&dmg==1200&&A::find(mob)->store==200);
 reset();packed[12]=0;
 std::array<unsigned char,64> data{};data[0x1a]=8;data[0x20]=28;
 auto ptr=data.data();std::memcpy(reinterpret_cast<unsigned char*>(mob)+0x10,&ptr,8);
 A::deliver(&player,mob,A::Fire,1000);assert(dmg==250);
 A::deliver(&player,mob,A::Fire,1000,true);assert(dmg==1250);
}
int traceLines=0;
void fieldTests(){
 // Values from controlled elemental hits, combined with the actual missile
 // classes and result flags. Test the hit after the player changes action.
 struct Case{int id,k,field,n,root,next,flags;};
 for(Case c:{Case{47,0,0x20,10132,62,0,5},{56,0,0x20,10132,101,0,5},
   {51,0,0x20,10132,68,69,1},{38,1,0x2c,48499,56,0,4},{48,1,0x2c,48499,90,201,4},
   {53,1,0x2c,48499,93,267,4},{45,2,0x34,5714,91,0,4},{55,2,0x34,5714,96,0,5},
   {59,2,0x34,5714,158,159,4},{59,2,0x34,5714,158,162,4},
   {64,2,0x34,5714,260,261,5},{64,2,0x34,5714,260,262,5},
   {67,3,0x30,1641,114,0,4},{92,4,0x38,1537,118,0,1},{154,5,0x18,1120,235,0,4},
   {399,3,0x30,1641,712,0,0x4001}}){
  reset();player.mode=Evolved::castMode(c.id);
  Pulse::Params p{};p.owner=p.origin=&player;p.level=10;p.skill=c.id;p.missile=missile.cls=c.root;
  if(c.id!=64)A::begin(game,&player,c.id,10);
  A::created(game,&p,&missile);A::manual={};player.mode=7;
  assert(A::shot(&missile).skill==c.id);
  A::beforeTick(game,&missile);packet(&child,c.field,c.n,c.flags);A::finishTick();
  assert(!A::find(mob));
  auto* m=&missile;
  if(c.next){
   p.origin=&missile;p.skill=0;p.missile=child.cls=c.next;
   PoeMythicals::ExtraSpawn=true;A::created(game,&p,&child);PoeMythicals::ExtraSpawn=false;
   assert(!A::shot(&child).skill);
   p.skill=49;A::created(game,&p,&child);assert(!A::shot(&child).skill);
   p.skill=0;A::created(game,&p,&child);m=&child;
   assert(A::shot(m).skill==c.id);
  }
  for(int bad:{0,0x11,0x21,0x44,0x81,0x101,0x201,0x4021,0x8001})packet(m,c.field,c.n,bad);
  if(c.id!=399)packet(m,c.field,c.n,0x4001);
  if(c.k==1||c.k==2)packet(m,c.k==1?0x34:0x2c,c.n,c.flags);
  packet(m,0x24,c.n,c.flags);
  assert(!A::find(mob));
  packet(m,c.field,c.n,c.flags);
  auto t=A::find(mob);assert(t&&t->effects[c.k].active(100));
  Amazon::CurrentHitMissile=m;packet(&player,c.field,c.n,c.flags);Amazon::CurrentHitMissile=nullptr;
  if(c.k==1)assert(t->shock(100,false)==25);
  if(c.k==2)assert(get(mob,67,0)==-40);
  step(101);assert(A::Visual::display.notices.size()==1&&A::Visual::display.notices[0].k==c.k);
 }
 reset();A::manual={player.id,38};packet(&player,0x2c,1000,6);mob->stats[6]=0;
 step(101);assert(!A::find(mob)&&A::Visual::display.notices.size()==1);
 step(125);assert(A::Visual::display.notices.empty());
 reset();cast(84,A::Magic);A::manual={player.id,38};
 Unit foreign=player;foreign.id++;packet(&foreign,0x2c,1000,4);
 assert(A::find(mob)->store==200&&!A::find(mob)->effects[1].end);
 // Check unboosted rolls and a bounded audit log even during sustained fire.
 for(int id:{38,53,55,59,64}){
  reset();for(auto& b:packed)b=0;
  SetSelectors::Random=1;traceLines=0;Ramp::Log=[](const char*) noexcept {++traceLines;};
  A::manual={player.id,id};int k=A::spell(id)->kind;
  for(int i=0;i<1000;++i)impact(k,1000,k==1||id==59?4:5);
  assert(A::find(mob)&&A::find(mob)->effects[k].stacks==3&&traceLines==3);
  Ramp::Log=nullptr;
 }
 puts("PASS independent elemental packets, delayed splits, blocked hits, normal Sorceress chances and lethal notices.");
}
void sigilTests(){
 // Replay a saved Sigil. Use the same random draw with and without its
 // bonuses, right at the base chance and at the boosted cutoff.
 auto equip=[](){
  for(auto& b:packed)b=0;
  packed[7]=1544;packed[9]=519;packed[10]=40;packed[12]=1285;
 };
 struct Roll{int id,base,boosted;};
 for(Roll r:{Roll{38,4,10},{53,12,18},{47,20,28},{56,50,58},{55,16,16},{59,4,4},{64,2,2},
             {67,4,4},{84,16,16},{48,16,22},{51,6,14},{83,12,12},{154,16,16}}){
  for(bool equipped:{false,true})for(int draw:{r.base-1,r.base,r.boosted-1,r.boosted}){
   reset();for(auto& b:packed)b=0;
   if(equipped)equip();
   auto s=A::spell(r.id);assert(s&&s->chance==r.base);
   unsigned seed=0;
   do{SetSelectors::Random=++seed;}while(SetSelectors::Draw(100)!=unsigned(draw));
   SetSelectors::Random=seed;
   A::manual={player.id,r.id};impact(s->kind,1000,5);A::manual={};
   auto t=A::find(mob);
   assert(bool(t&&t->effects[s->kind].active(100))==(draw<(equipped?r.boosted:r.base)));
  }
 }
 reset();equip();
 for(int i=0;i<8;i++){
  constexpr int expected[]={8,6,0,0,0,0,5,5};
  assert(A::bonus(&player,i)==expected[i]);
 }
 // Use guaranteed rolls only for damage. Keep the saved layer 12 intact.
 packed[7]=100+256*100;cast(47,0,2000);step(125);assert(delivered[0]==315);
 cast(48,1,2000);step(126);assert(delivered[0]==315+11340&&delivered[1]==11340);
 reset();packed[7]=1544+3*256;assert(A::bonus(&player,0)==8&&A::bonus(&player,1)==9);
 puts("PASS saved Sigil thresholds, separate equipment and masks, status and reaction damage.");
}
void pairTests(){
 constexpr int skills[]={47,48,55,84,92,154};
 for(auto pair:A::pairs)for(int swap:{0,1}){
  reset();packed[12]=0;dot={};
  int first=swap?pair.a:pair.b,second=swap?pair.b:pair.a;
  for(int k:{first,second}){
   A::manual={player.id,skills[k]};
   if(k==A::Poison){A::observePoison(mob,nullptr);dot.end=150;dot.rate=-40;}
   impact(k,k==A::Poison?40:1000,5);A::manual={};
  }
  step(101);
  auto t=A::find(mob);
  assert(t&&t->recovery>=125&&!t->effects[first].end&&!t->effects[second].end);
  assert(A::Visual::display.notices.size()==1&&A::Visual::display.notices[0].combo==pair.reaction);
  step(126);step(151);assert(A::Visual::display.notices.empty());
  std::array<int,6> expected{};
  switch(pair.reaction){
   case A::Overload:expected[0]=expected[1]=6*900;break;
   case A::ThermalShock:expected[2]=2500;break;
   case A::Combustion:expected[4]=2000;assert(!dot.rate);break;
   case A::Superconduct:expected[1]=expected[2]=920;for(int r:A::resist)assert(get(mob,r,0)==-15);break;
   case A::Discharge:expected[1]=5*1800;break;
   case A::SoulRot:expected[3]=3*700;break;
   case A::Shatter:expected[5]=6*1900;break;
   case A::Rupture:expected[0]=6*3*600;break;
   default:assert(false);
  }
  assert(delivered==expected&&A::pending.empty());
  int lost=0;
  for(auto& u:mob)lost+=100000-get(&u,6,0);
  assert(lost==dmg&&lost>0&&!A::secondary&&!Curses::ProcDepth);
 }
 puts("PASS all 16 ordered reaction paths, element-specific damage, stats, consumption and notices.");
}
void lifeTests(){
 // Reproduce real fixed-point packets, independently of the damage finalizer.
 // Verify the exact frame of each debit, with no second hit in between.
 constexpr int start=1000000*256;
 reset();packed[12]=0;mob->stats[6]=start;
 A::manual={player.id,92};packet(&player,0x38,1065,1);
 A::manual={player.id,84};packet(&player,0x30,30316,5);A::manual={};
 constexpr int rot=((1065*25+30316)/2)*70/100;
 for(unsigned n=101;n<=180;n++){
  step(n);
  assert(get(mob,6,0)==start-rot*(1+int(n>=126)+int(n>=151)));
 }
 assert(hits==3&&dmg==rot*3);
 reset();packed[12]=0;mob->stats[6]=start;
 A::manual={player.id,55};packet(&player,0x34,265276,5);
 A::manual={player.id,51};packet(&player,0x20,34511,1);A::manual={};
 step(101);step(126);
 assert(hits==1&&get(mob,6,0)==start-((265276+34511)/2)*250/100);
 for(int remaining:{-1,0,255,256}){
  reset();packed[12]=0;mob->stats[6]=2500+remaining;
  cast(47,0);cast(55,2);step(101);
  assert(hits==1&&get(mob,6,0)==(remaining<256?0:256));
 }
 // Immunity, resistance, a late veto and a nested native hit.
 for(int resist:{100,80}){
  reset();packed[12]=0;cast(47,0);cast(55,2);mob->stats[43]=resist;step(101);
  assert(get(mob,6,0)==(resist==100?100000:99500));
 }
 reset();packed[12]=0;cast(47,0);cast(55,2);
 Curses::AdditionalIgnoreDamage=[](void*,void*,void*,void*){return true;};
 step(101);Curses::AdditionalIgnoreDamage=nullptr;
 assert(!hits&&get(mob,6,0)==100000&&!A::secondary&&!Curses::ProcDepth);
 for(int mode:{0,12}){
  mob->mode=mode;A::deliver(&player,mob,A::Magic,1000);
  assert(!hits&&get(mob,6,0)==100000);
 }
 mob->mode=1;
 alignas(8) unsigned char nativeHit[0x138]{},other[0x138]{};
 int value=3000;std::memcpy(nativeHit+0x134,&value,4);nativeHit[4]=1;
 A::SecondaryHit ctx{other,A::SoulRot};
 A::secondary=&ctx;AuraFeatures::ResolvedHit(game,&player,mob,nativeHit);A::secondary=nullptr;
 assert(get(mob,6,0)==100000);
 // Shared boss life is reduced once and only after the opening shield.
 reset();mob->cls=Council::Lich;
 auto& c=Council::state;c=Council::Battle{};c.game=game;c.active=c.ready=true;
 c.bosses[2].id=mob->id;c.bosses[2].hp=100000;c.openingUntil=101;
 A::deliver(&player,mob,A::Cold,4000);
 assert(!hits&&get(mob,6,0)==100000&&c.bosses[2].hp==100000);
 step(101);A::deliver(&player,mob,A::Cold,4000);
 assert(hits==1&&get(mob,6,0)==99000&&c.bosses[2].hp==99000);
 c=Council::Battle{};
 puts("PASS actual HP loss for Soul Rot and Thermal Shock, lethal rounding, immunity, veto, nested hit and Council protection.");
}
void fiveSeconds(){
 constexpr int skills[]={47,48,55,84,92,154};
 for(int k=0;k<6;++k){
  reset();cast(skills[k],k);step(100);
  assert(A::find(mob)->effects[k].end==225&&GetList(mob,A::FirstState+k));
  auto& bars=A::Visual::display.bars;
  assert(bars.size()==1&&bars.front().remaining==1);
  for(int n=101;n<225;++n)step(n);
  assert(A::find(mob)->effects[k].active(224)&&GetList(mob,A::FirstState+k));
  assert(bars.size()==1&&std::abs(bars.front().remaining-.008f)<.00001f);
  step(225);assert(!GetList(mob,A::FirstState+k)&&bars.empty()&&!A::find(mob));
 }
 // The last eligible frame still allows a reaction. Exactly five seconds
 // after the initial cast the next status starts a new window.
 for(unsigned n:{224u,225u}){
  reset();cast(45,2);step(n);cast(47,0);
  assert((A::find(mob)->recovery>n)==(n==224));
 }
 puts("PASS six five-second states, native expiries, HUD and last eligible combo frame.");
}
void reactionTests(){
 namespace V=Ailments::Visual;
 namespace O=D2RL::Overlay;
 static int lines=0;
 auto original=Arena::OverlayApi;
 D2RL::OverlayService api{};
 api.drawLine=[](const D2RL::PluginContext*,const O::LineRequest* req) noexcept {
  for(float f:{req->start.x,req->start.y,req->end.x,req->end.y,req->thickness})assert(std::isfinite(f));
  assert(req->thickness>0);
  for(float c:{req->color.red,req->color.green,req->color.blue,req->color.alpha})assert(c>=0&&c<=1);
  ++lines;return O::Result::Success;
 };
 Arena::OverlayApi=&api;O::Frame f{};f.screenWidth=1920;f.screenHeight=1080;
 for(auto pair:A::pairs){
  reset();
  auto r=pair.reaction;
  V::reaction(1,{20,20},r,100,mob->id,mob->cls);
  const bool follows=r==A::Superconduct||r==A::SoulRot;
  unsigned life=V::sparks.front().end-100;
  if(r==A::Superconduct)assert(life==100);
  if(r==A::SoulRot||r==A::Rupture)assert(life==75);
  mob->x=24;
  for(unsigned n=100;n<100+life;++n){
   step(n);assert(V::display.fx.size()==1);
   assert(V::display.fx[0].from.x==(follows&&n!=100?24:20));
   lines=0;V::draw(nullptr,&f);assert(lines>0&&lines<=1150);
  }
  step(100+life);assert(V::display.fx.empty());
 }
 reset();cast(84,3);cast(48,1);step(101);
 assert(V::display.fx.size()==5);
 for(auto& s:V::display.fx)assert(s.combo==A::Discharge);
 reset();cast(84,3);cast(92,4);step(101);mob->stats[6]=0;step(102);
 assert(V::display.fx.empty());
 reset();cast(45,2);cast(48,1);step(101);mob->room=2;step(102);
 assert(V::display.fx.empty());
 reset();for(int i=0;i<180;i++)V::reaction(1,{10+i%20,10+i/20},A::Reaction(i%8+1),100);
 step(102);assert(V::sparks.size()==128);
 lines=0;V::draw(nullptr,&f);assert(lines>0&&lines<=1150);
 WorkshopPlayer::SessionKey+=2;step(103);
 assert(V::sparks.empty()&&V::display.fx.empty());
 Arena::OverlayApi=original;
 puts("PASS eight reaction animations, tracking, ground anchors, lightning links, lifetime and crowded HUD.");
}
void noticeTests(){
 namespace O=D2RL::Overlay;
 static std::vector<std::string> labels;
 auto original=Arena::OverlayApi;
 D2RL::OverlayService api{};
 api.drawText=[](const D2RL::PluginContext*,const O::TextRequest* req) noexcept {
  if(req->color.red>0)labels.emplace_back(req->text,req->textLength);
  return O::Result::Success;
 };
 api.drawLine=[](const D2RL::PluginContext*,const O::LineRequest*) noexcept {return O::Result::Success;};
 Arena::OverlayApi=&api;
 for(float height:{720.f,1080.f,2160.f}){
  O::Frame f{};f.screenHeight=height;f.screenWidth=height*16/9;
  auto draw=[&](){labels.clear();A::Visual::draw(nullptr,&f);};
  reset();cast(38,1);cast(38,1);step(101);draw();
  assert(labels.size()==1&&labels[0]=="Shocked x2");
  cast(55,2);step(102);draw();assert(labels.size()==1&&labels[0]=="Superconduct");
  step(134);draw();assert(labels.empty());
  reset();cast(55,2);mob->stats[6]=0;step(101);draw();assert(labels.size()==1&&labels[0]=="Frostbite");
  step(125);draw();assert(labels.empty());
 }
 Arena::OverlayApi=original;
 puts("PASS HUD labels without hover, stacks, reactions, death and expiry at 720p, 1080p and 2160p.");
}
int main(){
 Ramp::GetUnit=get;Ramp::SetUnit=SetUnit;Ramp::OriginalList=GetList;
 Ramp::Get=Get;Ramp::Set=Set;Ramp::SetExpiry=Expiry;Ramp::Schedule=Schedule;
 Curses::OriginalApply=Apply;Curses::Find=lookup;Curses::Update=Update;
 Curses::OriginalDamage=finalize;
 Barbarian::AuraArea=[](const void* u) noexcept {return static_cast<const Unit*>(u)->room;};
 Curses::Owner=[](void*,void*)->void*{return nullptr;};
 Curses::X=[](void* u){return static_cast<Unit*>(u)->x;};
 Curses::Y=[](void* u){return static_cast<Unit*>(u)->y;};
 Curses::AdditionalIncomingHit=AuraFeatures::ResolvedHit;
 lifeTests();
 runRules();runSources();chains();discharge();spreadDefense();timedEffects();poisonTest();
 fieldTests();sigilTests();pairTests();fiveSeconds();reactionTests();noticeTests();
 puts("PASS Discharge damage in both orders, spread defenses, native poison expiry, impact eligibility and ground roll spacing.");
 puts("PASS Combustion, nova boundary, Stone Skin, 45 spell routes, eight pairs in both orders, consumption and recovery, timers, boss limits, immunity, delayed sources, death effects and session reset.");
}
