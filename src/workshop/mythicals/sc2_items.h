#pragma once
#include "sc2_pets.h"
namespace SC2Items {
constexpr unsigned Invalid=0xffffffffu;
constexpr int Counter=299;
// The native heal-after-kill stat stores only 7 bits. Store the item's full roll
// in the unused tree layer 14, without changing any character save widths.
constexpr int FrostmourneStat=251,FrostmourneLayer=14;
inline int HarvestLife(void* u){return std::clamp(Ramp::GetUnit(u,FrostmourneStat,FrostmourneLayer),0,800);}
struct Player{unsigned id=Invalid,quiet=0,ready=0,nextWard=0;int ward=0,lastLife=-1;};
struct Pet{unsigned id=Invalid,owner=Invalid,until=0;};
struct Kill{unsigned monster=Invalid,owner=Invalid,item=Invalid,frame=0,offhand=Invalid;};
inline std::array<Player,16> Players{};inline std::array<Pet,256> Pets{};inline std::array<Kill,4096> Hits{};
struct PendingKill{unsigned owner,item;};inline std::vector<PendingKill> Pending;
inline std::vector<unsigned> CountedDeaths;
inline unsigned CounterReports=0;
// Value snapshots bridge the authoritative game thread and local tooltip thread.
inline std::array<std::atomic<unsigned long long>,4096> DisplayKills{};
inline void PublishKills(void* item){auto id=Barbarian::Id(item);auto value=unsigned(std::max(0,Ramp::GetUnit(item,Counter,0)));DisplayKills[id%DisplayKills.size()].store((static_cast<unsigned long long>(id+1)<<32)|value);}
inline void* Game=nullptr;inline unsigned Last=0;
inline bool Has(void* u,int index){return Curses::Player(u)&&Ramp::GetUnit(u,258,46+index)>0;}
inline void Reset(void* g){auto n=Ramp::Frame(g);if(Game!=g||n<Last){Game=g;Players={};Pets={};Hits={};Pending.clear();CountedDeaths.clear();for(auto& value:DisplayKills)value.store(0);}Last=n;}
inline Player* Track(void* u){for(auto& p:Players)if(p.id==Barbarian::Id(u))return &p;for(auto& p:Players)if(p.id==Invalid){p.id=Barbarian::Id(u);p.quiet=Last;p.nextWard=Last+100;return &p;}return nullptr;}
inline std::array<void*,2> Claws(void* u){std::array<void*,2> result{};
 if(!Has(u,3)||!AmazonMasteries::Body||!LeagueStorage::Inventory||!LeagueStorage::First||!LeagueStorage::Next)return result;
 auto inv=LeagueStorage::Inventory(u);if(!inv)return result;unsigned count=0;
 for(auto item=LeagueStorage::First(inv);item&&count++<4096;item=LeagueStorage::Next(item)){
  if(static_cast<unsigned*>(item)[0]!=4||static_cast<unsigned*>(item)[3]!=1||Ramp::GetUnit(item,258,49)<=0)continue;
  auto slot=AmazonMasteries::Body(item);if(slot==4||slot==5)result[slot-4]=item;
 }return result;
}
inline int Stacks(int kills){return std::max(0,kills)/500;}
inline void PlayerTick(void* g,void* u){auto p=Track(u);if(!p)return;
 int life=Ramp::GetUnit(u,6,0);if(p->lastLife>=0&&life<p->lastLife){p->quiet=Last;p->nextWard=Last+100;}p->lastLife=life;
 if(!AuraFeatures::Alive(u)){p->ward=0;p->quiet=Last;p->nextWard=Last+100;return;}
 if(!Has(u,1)){p->ward=0;p->quiet=Last;p->nextWard=Last+100;}
 else {p->ward=std::min(p->ward,std::max(0,Ramp::GetUnit(u,9,0)/2));if(Last>=p->nextWard&&Last-p->quiet>=100){p->ward=std::max(0,Ramp::GetUnit(u,9,0)/2);p->nextWard=Last+100;}}
 auto list=Ramp::OriginalList(u,ItemState);bool active=Has(u,0)||Has(u,3);
 if(!list&&active){Curses::Curse request{u,u,0,1,15,-1,0,ItemState,nullptr};list=Curses::OriginalApply(&request);}if(!list)return;
 int magic=Has(u,0)?std::max(0,Ramp::GetUnit(u,9,0)/256):0;int stacks=0;for(auto claw:Claws(u))if(claw){stacks+=Stacks(Ramp::GetUnit(claw,Counter,0));PublishKills(claw);}
 bool changed=false;
 for(auto [stat,value]:{std::pair<int,int>{52,magic},{53,magic},{25,stacks*10},{60,stacks},{93,stacks}}){if(Curses::Read(g,list,stat)!=value){Curses::Write(g,list,stat,value);changed=true;}}
 if(changed){if(SoulHarvest::Refresh)SoulHarvest::Refresh(u);if(SoulHarvest::MarkGfxDirty)SoulHarvest::MarkGfxDirty(u,ItemState,1);if(Curses::Update)Curses::Update(u,"SC2 item bonuses",0);}
 Ramp::SetExpiry(list,Last+15);Ramp::Schedule(g,u,12,Last+15,0,0,0);
}
inline void Before(void* g,void* a,void* d,void* packet){Reset(g);if(!packet||!d)return;
 if(Curses::Monster(d)){auto& hit=Hits[Barbarian::Id(d)%Hits.size()];hit={};
  if(Curses::Player(a)&&HarvestLife(a)>0)hit={Barbarian::Id(d),Barbarian::Id(a),Invalid,Last};
  if(Curses::Player(a)&&!PoeMythicals::SpellHit()&&PoeMythicals::Read(packet,0x18)>0){auto claws=Claws(a);if(claws[0]||claws[1])hit={Barbarian::Id(d),Barbarian::Id(a),claws[0]?Barbarian::Id(claws[0]):Invalid,Last,claws[1]?Barbarian::Id(claws[1]):Invalid};}
 }
}
inline void After(void* g,void*,void* d,void* packet){if(!packet||!d)return;Reset(g);
 if(ZerglingPet(d)){AuraFeatures::ScaleResolvedDamage(packet,0,1);return;}
 if(!Curses::Player(d))return;auto p=Track(d);if(!p)return;unsigned short flags=0;std::memcpy(&flags,static_cast<unsigned char*>(packet)+4,2);if(!(flags&1)||(flags&0x83b0))return;int total=PoeMythicals::Read(packet,0x134);if(total<=0)return;
 p->quiet=Last;p->nextWard=Last+100;if(!Has(d,1)){p->ward=0;return;}int used=std::min(total,p->ward);p->ward-=used;if(used)AuraFeatures::ScaleResolvedDamage(packet,total-used,total);
}
using ApplyFn=void(__fastcall*)(bool,int,void*,void*,void*,int,int,int,const D2RL::Items::PropertySpec*,int,unsigned,void*);
inline ApplyFn Apply=nullptr;
inline void __cdecl Death(const D2RL::PluginContext*,const D2RL::Lifecycle::MonsterDeathEvent* e,void*)noexcept{
 if(!Game||!e||e->structSize<D2RL::Lifecycle::MonsterDeathEventRequiredSize)return;
 auto& hit=Hits[e->monster.id%Hits.size()];unsigned owner=Invalid;
 if(static_cast<unsigned>(e->killer.type)==0)owner=e->killer.id;
 // Missile kills may report the missile rather than its player as direct killer.
 else if(static_cast<unsigned>(e->killer.type)==3&&hit.monster==e->monster.id&&Last-hit.frame<=25)owner=hit.owner;
 if(owner==Invalid||!Curses::Find)return;
 auto player=Curses::Find(Game,0,owner);if(!Curses::Player(player))return;auto claws=Claws(player);
 int heal=HarvestLife(player);
 if(!heal&&!claws[0]&&!claws[1])return;
 auto at=std::lower_bound(CountedDeaths.begin(),CountedDeaths.end(),e->monster.id);
 if(at!=CountedDeaths.end()&&*at==e->monster.id)return;
 CountedDeaths.insert(at,e->monster.id);
 if(heal){
  int current=Ramp::GetUnit(player,6,0),cap=Ramp::GetUnit(player,7,0);
  if(current>0&&current<cap&&AuraFeatures::Alive(player)){
   Ramp::SetUnit(player,6,int(std::min<int64_t>(cap,int64_t(current)+heal*256)),0);
   if(Curses::Update)Curses::Update(player,"Frostmourne",0);
  }
 }
 for(auto item:claws)if(item)Pending.push_back({owner,Barbarian::Id(item)});
 hit={};
}
inline AuraBuffs::SkillFn NativeSummon=nullptr;
inline int __fastcall Summon(void* g,void* u,int skill,int level){if(skill!=ZerglingSkill){
  if((skill!=227&&skill!=237)||!Curses::Player(u))return NativeSummon(g,u,skill,level);
  std::vector<unsigned> previous;
  AuraFeatures::Units(g,1,[&](void* pet){if(Curses::SkeletonOwner(g,pet)==u)previous.push_back(Barbarian::Id(pet));});
  int result=NativeSummon(g,u,skill,level);
  if(result)AuraFeatures::Units(g,1,[&](void* pet){
   if(Curses::SkeletonOwner(g,pet)!=u||std::find(previous.begin(),previous.end(),Barbarian::Id(pet))!=previous.end()||!AuraFeatures::Alive(pet))return;
   // The native summon applies max-life passives after initializing current HP.
   Ramp::SetUnit(pet,6,Ramp::GetUnit(pet,7,0),0);Curses::Update(pet,"New wolf full life",0);
  });return result;
 }Reset(g);if(!Curses::Player(u)||!AuraFeatures::Alive(u)||!Has(u,2))return 0;auto p=Track(u);if(!p||Last<p->ready)return 0;
 int count=std::clamp(9+Ramp::GetUnit(u,468,0),1,128),made=0;for(int i=0;i<count;++i)made+=NativeSummon(g,u,skill,level)!=0;if(made)p->ready=Last+TreeStats::Duration(u,1500);return made?1:0;
}
// A non-null unit sends properties to the player, not the item (native ITEMMODS contract).
inline void Frame(void* g){if(!g)return;Reset(g);
 for(auto q:Pending){auto owner=Curses::Find(g,0,q.owner);auto item=Curses::Find(g,4,q.item);if(!owner||!item||Ramp::GetUnit(item,258,49)<=0||!Apply)continue;
  if(Ramp::GetUnit(item,Counter,0)<4194303){const int before=Ramp::GetUnit(item,Counter,0);D2RL::Items::PropertySpec property{KillProperty,0,1,1};Apply(true,7,nullptr,item,&property,0,0,0,&property,0,0x40,nullptr);PublishKills(item);if(Ramp::Log&&CounterReports++<12){char line[160];std::snprintf(line,sizeof(line),"SC2 evolution: item=%u owner=%u saved kills %d -> %d",q.item,q.owner,before,Ramp::GetUnit(item,Counter,0));Ramp::Log(line);}if(Curses::Update)Curses::Update(item,"Kerrigan evolution counter",0);}}
 Pending.clear();if(Last%5)return;
 AuraFeatures::Units(g,0,[&](void* u){PlayerTick(g,u);});
 AuraFeatures::Units(g,1,[&](void* u){if(!ZerglingPet(u))return;auto owner=Curses::SkeletonOwner(g,u);if(!Curses::Player(owner))return;Pet* slot=nullptr;for(auto& p:Pets)if(p.id==Barbarian::Id(u)){slot=&p;break;}if(!slot)for(auto& p:Pets)if(p.id==Invalid){p={Barbarian::Id(u),Barbarian::Id(owner),Last+750};slot=&p;break;}
  if(!slot)return;if(Last>=slot->until||!AuraFeatures::Alive(owner)){auto id=slot->id;slot->id=Invalid;if(auto room=SoulHarvest::Room(u))Barbarian::RoomDelete(room,1,id);Barbarian::RemovePet(g,owner,id,0);Barbarian::DeleteUnit(g,u);return;}
  // Native pet ownership and passive minion bonuses remain intact.
  for(int stat:{36,37,39,41,43,45})Ramp::SetUnit(u,stat,1000,0);
 });
 for(auto& p:Pets)if(p.id!=Invalid&&!Curses::Find(g,1,p.id))p={};
}
// Read the hovered client item, never a server pointer retained across frames.
inline int TooltipKills(const D2RL::PluginContext* c,D2RL::ItemHandle handle,const D2RL::Items::ItemInfo& info){
 auto snapshot=DisplayKills[info.runtimeId%DisplayKills.size()].load();if(unsigned(snapshot>>32)==info.runtimeId+1)return int(unsigned(snapshot));
 auto items=PoeMythicals::Items;
 if(D2RL::HasItemServiceField(items,D2RL::ItemServiceDetailsFieldEnd)&&items->getItemDetails){
  D2RL::Items::ItemDetails details{.structSize=D2RL::Items::ItemDetailsSize};std::array<D2RL::Items::ItemStatValue,1024> stats{};
  if(items->getItemDetails(c,handle,&details,stats.data(),unsigned(stats.size()))==D2RL::Items::Result::Success){int total=0;for(unsigned i=0;i<std::min<unsigned>(details.statCount,unsigned(stats.size()));++i)if(stats[i].statId==Counter&&!stats[i].layer)total+=stats[i].value;return total;}
 }
 // Same guarded ABI-1 client lookup used by the Forge tooltip.
 auto lookup=WorkshopPlayer::Find;if(!lookup||!Ramp::GetUnit)return -1;
 auto u=static_cast<unsigned*>(lookup(info.runtimeId,4));if(!u||u[0]!=4||u[1]!=info.classId||u[2]!=info.runtimeId)return -1;
 return Ramp::GetUnit(u,Counter,0);
}
inline std::string GoldLines(const std::string& text){std::string s="\xee\x81\xbe" "4";for(char ch:text){s+=ch;if(ch=='\n')s+="\xee\x81\xbe" "4";}return s+"\xee\x81\xbe" "0";}
inline void __cdecl Tooltip(const D2RL::PluginContext* c,D2RL::SharedEvents::ItemTooltipEvent* e,void*)noexcept{
 if(!e||!e->text||!PoeMythicals::Items)return;D2RL::Items::ItemInfo info{.structSize=D2RL::Items::ItemInfoSize};if(PoeMythicals::Items->getItemInfo(c,e->item,&info)!=D2RL::Items::Result::Success)return;
 const char* texts[]={"Gain Flat Magic damage to attacks\nequal to 100% of your maximum mana","Every 4 seconds without taking damage, gain a shield\nwhich absorbs 50% of your maximum mana","","Count every kill made with this weapon\nEvery 500 kills grant 10% enhanced damage,\n1% lifesteal and 1% attack speed"};
 int index=-1;for(int i=0;i<4;++i){char code[]={'Y','9',char('2'+i),0};if(info.code==D2RL::Items::MakeItemCode(code))index=i;}if(index<0||index==2)return;
 std::string text=texts[index];if(index==0){auto player=LeagueStorage::LocalPlayer?LeagueStorage::LocalPlayer():nullptr;text+="\ncurrent: ";text+=Curses::Player(player)?std::to_string(std::max(0,Ramp::GetUnit(player,9,0)/256)):"unavailable";}if(index==3){int kills=TooltipKills(c,e->item,info);text+="\nKills with this weapon: ";text+=kills>=0?std::to_string(kills):"unavailable";}
 auto s=GoldLines(text);if(s.size()>=e->capacity)return;std::memcpy(e->text,s.c_str(),s.size()+1);e->length=unsigned(s.size());
}
// Verify the compiled linker index rather than trusting editable *Id annotations.
inline void __cdecl AuditCounter(const D2RL::PluginContext* c,const D2RL::Lifecycle::DataTablesLoadedEvent*,void*)noexcept{
 const D2RL::DataTableService* tables=nullptr;if(c->QueryService(&tables)!=D2RL::ServiceQueryResult::Success)return;
 D2RL::DataTables::TableView view{.structSize=D2RL::DataTables::TableViewSize};
 if(tables->getTable(c,D2RL::DataTables::Bank::Rotw,D2RL::DataTables::TableId::Properties,&view)!=D2RL::DataTables::Result::Success)return;
 auto value=[&](unsigned row,unsigned offset){unsigned short stat=0;std::memcpy(&stat,static_cast<const unsigned char*>(view.rows)+row*view.rowSize+offset,2);return stat;};
 unsigned offset=0,candidates=0;for(unsigned i=0;i+2<=view.rowSize;i+=2)if(value(7,i)==0&&value(8,i)==2&&value(11,i)==9){offset=i;++candidates;}
 if(candidates==1&&KillProperty<view.rowCount&&value(KillProperty,offset)==Counter)c->LogInfo("SC2 counter compiled binding PASS: property 502 -> saved stat 299");
 else {Apply=nullptr;c->LogError("SC2 counter compiled binding FAILED; counter writes disabled");}
}
inline bool Install(const D2RL::PluginContext* c){
 NativeSummon=PoeMythicals::NativeSkills[119];if(!NativeSummon){c->LogError("SC2 Items: missing native summon handler");return false;}
 // Use the existing dispatcher; do not patch an already-owned skill-table slot twice.
 PoeMythicals::SummonOverride=Summon;
 // Reuse the guarded Forge dispatcher. D2RLoader emits E9 rel32 when its relay is near,
 // or FF25 absolute when far; both are valid installed hooks. It writes saved item stats.
 auto entry=reinterpret_cast<unsigned char*>(c->exeBase+0x3d5060);const unsigned char original[]={0x48,0x89,0x6c,0x24,0x20,0x56,0x41,0x56,0x41,0x57,0x48,0x83,0xec,0x60};if(!(entry[0]==0xe9||(entry[0]==0xff&&entry[1]==0x25))&&std::memcmp(entry,original,sizeof(original))){char message[128];std::snprintf(message,sizeof(message),"SC2 Items: property dispatcher signature %02x %02x %02x %02x",entry[0],entry[1],entry[2],entry[3]);c->LogError(message);return false;}Apply=reinterpret_cast<ApplyFn>(entry);
 const D2RL::LifecycleService* life=nullptr;const D2RL::SharedEventService* events=nullptr;if(c->QueryService(&life)!=D2RL::ServiceQueryResult::Success||c->QueryService(&events)!=D2RL::ServiceQueryResult::Success)return false;
 D2RL::Lifecycle::DataTablesLoadedListener audit{D2RL::Lifecycle::DataTablesLoadedListenerSize,0,AuditCounter,nullptr};D2RL::Lifecycle::ListenerHandle ah=0;
 if(life->registerDataTablesLoadedListener(c,&audit,&ah)!=D2RL::Lifecycle::Result::Success)return false;
 D2RL::Lifecycle::MonsterDeathListener listener{D2RL::Lifecycle::MonsterDeathListenerSize,0,Death,nullptr};D2RL::Lifecycle::ListenerHandle h=0;if(life->registerMonsterDeathListener(c,&listener,&h)!=D2RL::Lifecycle::Result::Success)return false;
 D2RL::SharedEvents::ItemTooltipListener tip{.structSize=D2RL::SharedEvents::ItemTooltipListenerSize,.region=D2RL::SharedEvents::ItemTooltipRegion::Attributes,.position=D2RL::SharedEvents::ItemTooltipPosition::Top,.callback=Tooltip};D2RL::SharedEvents::ListenerHandle th{};bool ok=events->registerItemTooltipListener(c,&tip,&th)==D2RL::SharedEvents::Result::Success;if(ok)c->LogInfo("SC2 Items: summon dispatcher, saved evolution counters and tooltips enabled");else c->LogError("SC2 Items: tooltip registration failed");return ok;
}
}
