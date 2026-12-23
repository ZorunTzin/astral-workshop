// Exercise the real capture path and current generated catalog without loading the game.
#include "passives.cpp"
#include <cassert>
namespace {
namespace Org=WorkshopStash::Organizer;
alignas(8) unsigned char page[0x180]{};
unsigned liveItem[]{4,123,500};
std::array<Items::ItemInfo,4> sample{};
bool enumerating=false,removed=false;
unsigned reads=0,detailReads=0;
void* __fastcall lookupItem(unsigned runtime,unsigned type){
 assert(!enumerating&&type==4&&runtime!=502);
 return runtime==500?liveItem:nullptr;
}
int __fastcall readStat(void* unit,int stat,unsigned layer){
 assert(!enumerating&&unit==liveItem&&!layer);++reads;
 return stat==39||stat==41||stat==43||stat==45?17:stat==17?151:0;
}
Items::Result __cdecl details(const PluginContext*,ItemHandle handle,Items::ItemDetails* out,Items::ItemStatValue* entries,unsigned capacity) noexcept {
 assert(!enumerating&&capacity>=7&&handle!=1&&handle!=3);
 ++detailReads;
 if(handle!=2)return Items::Result::StaleHandle;
 entries[0]={39,0,9};entries[1]={41,0,9};entries[2]={43,0,9};
 entries[3]={45,0,10};entries[4]={45,0,removed?-10:-1};
 entries[5]={45,3,100}; // A distinct layer cannot fill the missing resistance.
 entries[6]={39,0,1}; // Duplicate entries count once.
 out->statCount=7;return Items::Result::Success;
}
Inventory::Result __cdecl enumerate(const PluginContext* c,PlayerHandle,const Inventory::ItemFilter*,Inventory::ItemCallback fn,void* data) noexcept {
 enumerating=true;
 for(auto& item:sample)fn(c,&item,data);
 enumerating=false;
 return Inventory::Result::Success;
}
}
int main(){
 WorkshopPlayer::Find=lookupItem;readItemStat=readStat;
 ItemService service{.serviceSize=ItemServiceSize,.serviceVersion=ItemService::AbiVersion,.getItemDetails=details};
 items=&service;
 InventoryService inv{};
 inv.getLocalPlayer=[](const PluginContext*,PlayerHandle* p) noexcept {*p=1;return Inventory::Result::Success;};
 inv.forEachInventoryItem=enumerate;inventory=&inv;
 void* panel=page;
 WorkshopStash::manager=&panel;
 WorkshopStash::find=[](void* p,const char*)->void*{return p;};
 WorkshopStash::count=[](uintptr_t)->uint64_t{return 2;};
 WorkshopStash::season=[](uintptr_t)->uint8_t{return 0;};
 Org::activeSeason=Org::current=0;Org::total=2;Org::known[0]=true;
 for(unsigned i=0;i<sample.size();++i){
  auto& v=sample[i];v.structSize=Items::ItemInfoSize;v.handle=i+1;v.code=Items::MakeItemCode("rin");v.classId=123;v.runtimeId=500+i;
  v.container=Items::ItemContainer::SharedStash;v.sharedStashPage=i%2;v.x=i;
  v.quality=Items::Quality::Magic;v.stateFlags=i==2?0:Items::ItemStateIdentified;
 }
 Org::query=L"all res";assert(Org::capture());assert(reads==std::size(Org::SearchStats)&&detailReads==2);
 assert(Org::results.size()==2&&Org::results[0].x==0&&Org::results[1].x==1);
 for(auto q:{L"ALL RES",L"allres",L"all resistances",L"to all resistances",L"magic fire res"}){
  Org::query=q;Org::rebuild();assert(Org::results.size()==2);
 }
 Org::query=L"enhanced weapon damage";Org::rebuild();assert(Org::results.size()==1&&Org::results[0].x==0);
 removed=true;Org::query=L"all res";assert(Org::capture());assert(Org::results.size()==1&&Org::results[0].x==0);
 Org::query=L"magic";Org::rebuild();assert(Org::results.size()==4);
 service.serviceSize=ItemServiceRequiredSize;liveItem[1]=987;
 auto n=reads;assert(Org::affixText(sample[0]).empty()&&reads==n);
 puts("PASS Organizer: live totals and handle-based fallback, repeated stats, layers, all res, refresh, unidentified and stale items");
}
