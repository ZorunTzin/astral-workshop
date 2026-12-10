#include "merc_unique_bridge.h"
#include <cassert>
using namespace D2RL;
using namespace MercUniqueBridge;
Items::ItemInfo fixture{};
const ItemService* testService=nullptr;
ServiceQueryResult __cdecl Query(const PluginContext*,ServiceId id,unsigned,const void** out) noexcept {
 if(id!=ServiceId::Item)return ServiceQueryResult::Unavailable;*out=testService;return ServiceQueryResult::Success;
}
bool allowed=true, stale=false, detailsFail=false, invalidStat=false, normalReject=false;
unsigned detailsCalls=0;
bool Check(const Items::ItemInfo&,const Collection&){return allowed;}
Items::Result __cdecl Info(const PluginContext*,ItemHandle,Items::ItemInfo* out) noexcept {*out=fixture;if(stale)++out->itemSeed;return Items::Result::Success;}
Items::Result __cdecl Details(const PluginContext*,ItemHandle,Items::ItemDetails* out,Items::ItemStatValue* vals,unsigned cap) noexcept {
 ++detailsCalls;if(detailsFail)return Items::Result::InvalidArgument;
 assert(cap>=5);out->statCount=5;
 vals[0]={invalidStat?0xffffu:0u,0,20,0};vals[1]={39,0,20,0};vals[2]={127,0,1,0};vals[3]={384,0,0,0};vals[4]={384,0,0,0};return Items::Result::Success;
}
Action __cdecl Prior(const PluginContext*,const Items::ItemInfo* item,void* raw) noexcept {
 if(normalReject||item->quality!=Items::Quality::Unique)return Action::Continue;
 static_cast<Collection*>(raw)->valid=false;return Action::Stop;
}
Collection Empty(){return {reinterpret_cast<void*>(1),reinterpret_cast<void*>(2),reinterpret_cast<void*>(3),true,{}, {}};}
struct Plan {bool valid;unsigned char pad[7];Vec<Vec<Stat>> synced;Vec<Stat> host;};
int main(int argc,char** argv){
 assert(argc==2);auto dll=LoadLibraryA(argv[1]);assert(dll);auto* base=reinterpret_cast<unsigned char*>(dll);
 // Exercise the real pinned binary's vector ABI and allocator, not a copied implementation.
 assert(ExactFile(dll));AddEntry=reinterpret_cast<decltype(AddEntry)>(base+0x1670);AddStat=reinterpret_cast<decltype(AddStat)>(base+0x14d0);
 ItemService service{};service.serviceSize=sizeof(service);service.serviceVersion=1;service.getItemInfo=Info;service.getItemDetails=Details;
 MercUniqueBridge::Items=&service;Validate=Check;Original=Prior;Enabled=true;
 fixture.structSize=Items::ItemInfoSize;fixture.runtimeId=100;fixture.itemSeed=123;fixture.code=Items::MakeItemCode("cm1");fixture.quality=Items::Quality::Unique;
 fixture.container=Items::ItemContainer::CustomPage;fixture.inventoryPage=6;fixture.stateFlags=Items::ItemStateIdentified;fixture.qualityRecordId=381;
 auto c=Empty();assert(Collect(nullptr,&fixture,&c)==Action::Continue&&c.valid);assert(c.entries.end-c.entries.begin==1);
 auto& e=c.entries.begin[0];assert(e.id==100&&e.seed==123&&e.eligible&&e.group==1002&&e.stats.end-e.stats.begin==4);
 assert(e.stats.begin[0].value==20&&e.stats.begin[1].id==39&&e.stats.begin[2].id==127&&e.stats.begin[3].value==1);
 fixture.code=Items::MakeItemCode("cm2");fixture.qualityRecordId=400;fixture.runtimeId=101;
 assert(Collect(nullptr,&fixture,&c)==Action::Continue&&c.entries.end-c.entries.begin==2);
 assert(c.entries.begin[1].group==1003&&c.entries.begin[1].stats.begin[3].value==2);
 // Force several allocations/moves to verify retained nested stat vectors.
 for(unsigned i=0;i<12;++i){fixture.runtimeId=200+i;assert(Collect(nullptr,&fixture,&c)==Action::Continue);}
 assert(c.entries.end-c.entries.begin==14&&c.entries.begin[0].stats.begin[0].value==20);
 for(int kind=0;kind<5;++kind){auto rejected=Empty();allowed=kind!=0;stale=kind==1;detailsFail=kind==2;invalidStat=kind==3;fixture.stateFlags=kind==4?0:Items::ItemStateIdentified;
  assert(Collect(nullptr,&fixture,&rejected)==Action::Stop&&!rejected.valid&&rejected.entries.begin==nullptr);
 }
 allowed=true;stale=detailsFail=invalidStat=false;fixture.stateFlags=Items::ItemStateIdentified;
 unsigned before=detailsCalls;normalReject=true;auto level=Empty();assert(Collect(nullptr,&fixture,&level)==Action::Continue&&level.entries.begin==nullptr&&detailsCalls==before);
 normalReject=false;fixture.quality=Items::Quality::Magic;auto magic=Empty();assert(Collect(nullptr,&fixture,&magic)==Action::Continue&&detailsCalls==before);
 Uninstall();assert(Collect(nullptr,&fixture,&magic)==Action::Stop);
 PluginApi api{};api.apiSize=sizeof(api);api.queryService=Query;PluginContext ctx{};ctx.contextSize=sizeof(ctx);ctx.api=&api;
 testService=&service;
 auto plan=reinterpret_cast<Plan*(__fastcall*)(Plan*,Vec<Stat>*)>(base+0x9a80);
 Stat extended[]={ {127,0,1},{397,0,1},{398,0,1},{414,0,10} };Vec<Stat> extendedVec{extended,extended+4,extended+4};
 Plan prior{};plan(&prior,&extendedVec);assert(!prior.valid); // Reproduce real plugin's rejection of Torch/Anni/percent attributes.
 assert(Install(&ctx));Plan fixed{};plan(&fixed,&extendedVec);assert(fixed.valid);
 for(unsigned id=0;id<StatCount;++id){Stat value{id,0,1};Vec<Stat> input{&value,&value+1,&value+1};Plan result{};plan(&result,&input);assert(result.valid);}
 Stat unknown{StatCount,0,1};Vec<Stat> unknownVec{&unknown,&unknown+1,&unknown+1};Plan rejected{};plan(&rejected,&unknownVec);assert(!rejected.valid);
assert(base[0x829f]==0x4c&&base[0x82a0]==0x8b);
 int32_t disp=0;std::memcpy(&disp,base+0x82a2,4);auto callbackSlot=reinterpret_cast<Callback*>(base+0x82a6+disp);assert(*callbackSlot==Collect);
 Uninstall();assert(std::memcmp(base+0x829f,Expected,7)==0&&!Enabled);assert(!std::memcmp(base+0x9ae6,EncodingExpected,7)&&!std::memcmp(base+0x9b04,BoundExpected,5));
 puts("PASS original planner rejection reproduced, extended stats fixed, all Workshop stat IDs accepted, unknown IDs rejected; merc unique recovery: pinned binary allocator, Anni/Torch stats and weights, growth, rejection and ordinary-charm paths");
}

