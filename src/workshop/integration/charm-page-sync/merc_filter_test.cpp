#define NOMINMAX
#include "merc_page_filter.h"
#include <D2RLPlugin/api.h>
#include <D2RLPlugin/inventory.h>
#include <cassert>
#include <cstdio>
void* __fastcall Find(void*,int,unsigned){return nullptr;}
int main(int argc,char** argv){assert(argc==2);auto m=reinterpret_cast<unsigned char*>(LoadLibraryA(argv[1]));assert(m);
 *reinterpret_cast<void**>(m+0x2cb48)=reinterpret_cast<void*>(&Find);
 using Callback=D2RL::Inventory::ItemCallback;auto collect=reinterpret_cast<Callback>(m+0x8fe0);
 D2RL::Items::ItemInfo item{};item.structSize=sizeof(item);item.code=D2RL::Items::MakeItemCode("cm1");item.container=D2RL::Items::ItemContainer::CustomPage;item.inventoryPage=7;
 alignas(8) unsigned char c[64]{};c[24]=1;
 assert(collect(nullptr,&item,c)==D2RL::Inventory::IterationAction::Stop&&!c[24]);
 // Reproduce 0.1.2: page check was fixed, but cm5/Wsig failed the earlier whitelist.
 DWORD old=0;assert(VirtualProtect(m+0x90ad,4,PAGE_EXECUTE_READWRITE,&old));int32_t skip=0x72c;memcpy(m+0x90ad,&skip,4);
 item.code=D2RL::Items::MakeItemCode("Wsig");c[24]=1;assert(collect(nullptr,&item,c)==D2RL::Inventory::IterationAction::Stop&&!c[24]);
 skip=0x745;memcpy(m+0x90ad,&skip,4);DWORD ignored;VirtualProtect(m+0x90ad,4,old,&ignored);
 assert(MercPageFilter::Apply(m));
 for(const char* type: {"cm1","cm2","cm3","cm5","Wsig","xxxx"}){item.code=D2RL::Items::MakeItemCode(type[0],type[1],type[2],type[3] ? type[3] : ' ');for(unsigned page=7;page<253;++page){item.inventoryPage=page;c[24]=1;assert(collect(nullptr,&item,c)==D2RL::Inventory::IterationAction::Continue&&c[24]);}}
 item.code=D2RL::Items::MakeItemCode("cm1");item.inventoryPage=6;c[24]=1;assert(collect(nullptr,&item,c)==D2RL::Inventory::IterationAction::Stop&&!c[24]);
 for(const char* type: {"cm5","Wsig","xxxx"}){item.code=D2RL::Items::MakeItemCode(type[0],type[1],type[2],type[3] ? type[3] : ' ');item.inventoryPage=6;c[24]=1;assert(collect(nullptr,&item,c)==D2RL::Inventory::IterationAction::Stop&&!c[24]);}
 item.inventoryPage=7;item.container=D2RL::Items::ItemContainer::Inventory;c[24]=1;assert(collect(nullptr,&item,c)==D2RL::Inventory::IterationAction::Stop&&!c[24]);
 assert(!MercPageFilter::Apply(m));puts("PASS real FMMP callback: previous rejection reproduced; foreign pages skipped; native page-6 validation retained; changed bytes rejected.");}


