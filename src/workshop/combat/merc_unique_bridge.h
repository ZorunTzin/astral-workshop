#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <array>
#include <vector>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <D2RLPlugin/api.h>
#include <D2RLPlugin/inventory.h>
#include <bcrypt.h>
#include <fstream>
#include "merc_stat_encoding.h"
#include "mercenary_classes.h"
#pragma comment(lib,"bcrypt.lib")
// Compatibility adapter for the exact installed FMMP 0.25.5 binary. Retains
// its saved page, requirement checks, duplicate policy and timed projection.
namespace MercUniqueBridge {
struct Stat {unsigned id,layer;int value;};
template<class T> struct Vec {T* begin=nullptr;T* end=nullptr;T* capacity=nullptr;};
struct Entry {unsigned id,seed,group;bool eligible;unsigned char padding[3]{};Vec<Stat> stats;};
struct Collection {void* game;void* player;void* merc;bool valid;unsigned char padding[7];Vec<Entry> entries;};
static_assert(sizeof(Entry)==40&&offsetof(Collection,entries)==32);
using Action=D2RL::Inventory::IterationAction;
using Callback=D2RL::Inventory::ItemCallback;
inline Callback Original=nullptr;
inline const D2RL::ItemService* Items=nullptr;
inline unsigned char* Module=nullptr;
inline const D2RL::PluginContext* Log=nullptr;
inline Stat* (__fastcall* AddStat)(Vec<Stat>*,Stat*,const Stat*)=nullptr;
inline Entry* (__fastcall* AddEntry)(Vec<Entry>*,Entry*,Entry*)=nullptr;
inline unsigned Recoveries=0,Rejected=0;
inline SRWLOCK Gate=SRWLOCK_INIT;
inline bool Enabled=false;
inline unsigned char* Site=nullptr;
inline void* Slot=nullptr;
inline const unsigned char EncodingExpected[]={0x4c,0x8d,0x05,0xf3,0x4f,0x01,0};
inline const unsigned char BoundExpected[]={0x3d,0x84,0x01,0,0};
inline bool EncodingPatched=false;
inline const unsigned char Expected[]={0x4c,0x8d,0x0d,0x3a,0x0d,0,0};
struct SharedGuard {SharedGuard(){AcquireSRWLockShared(&Gate);}~SharedGuard(){ReleaseSRWLockShared(&Gate);}};
template<class T> bool Read(const void* p,T& out){SIZE_T got=0;return p&&ReadProcessMemory(GetCurrentProcess(),p,&out,sizeof(out),&got)&&got==sizeof(out);}
inline int Cells(unsigned code){switch(code&0xffffff){case 0x316d63:return 1;case 0x326d63:return 2;case 0x336d63:return 3;default:return 0;}}
inline bool NativeValidate(const D2RL::Items::ItemInfo& item,const Collection& c){
 if(!Module||!c.game||!c.player||!c.merc)return false;
 using Find=void*(__fastcall*)(void*,int,unsigned);using Owner=void*(__fastcall*)(void*);
 using Dead=int(__fastcall*)(void*);using Req=int(__fastcall*)(void*,void*,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t);
 Find find=nullptr;Owner owner=nullptr;Dead dead=nullptr;Req req=nullptr;
 if(!Read(Module+0x2cb48,find)||!find||!Read(Module+0x2cb50,owner)||!owner||!Read(Module+0x2cb58,dead)||!dead||!Read(Module+0x2cb98,req)||!req)return false;
 auto unit=find(c.game,4,item.runtimeId);unsigned type=0,id=0,mercType=0,mercClass=0;
 void* data=nullptr;void* inventory=nullptr;void* player=nullptr;
 if(!Read(unit,type)||type!=4||!Read(static_cast<char*>(unit)+8,id)||id!=item.runtimeId||
    !Read(static_cast<char*>(unit)+16,data)||!data||!Read(static_cast<char*>(data)+0xa0,inventory)||!inventory||
    !Read(static_cast<char*>(inventory)+8,player)||player!=c.player)return false;
 if(!Read(c.merc,mercType)||mercType!=1||!Read(static_cast<char*>(c.merc)+4,mercClass))return false;
 if(!MercenaryClass(mercClass))return false;
 return owner(c.merc)==c.player&&!dead(c.merc)&&req(unit,c.merc,0,0,0,0,0)!=0;
}
inline bool (*Validate)(const D2RL::Items::ItemInfo&,const Collection&)=NativeValidate;
// FMMP 0.25.5 uses group 1 for unrelated uniques, dropping later stat lists.
// For affected charms, match the base code before restoring UniqueItems.txt carry1.
inline constexpr int ArgoAnchorRecord=1383;
struct CarryGroup {unsigned record,group;int cells=0;};
inline CarryGroup LookupCarryGroup(unsigned record){
 static constexpr CarryGroup groups[]={
  {381,1002},{400,1003},{401,1},{402,1},{403,1},{404,1},{405,1},{406,1},
  {427,1004},{433,1004},{434,1004},{435,1004},{436,1004},{437,1004},
  {1381,1101,1}, // Autumn's Avatar
  {1382,1},
  {ArgoAnchorRecord,1103,1},
  {1384,1},{1385,1},
  {1386,1106,2}, // Life & Death
  {1387,1107,2}, // Throne of Power
  {1388,1},{1389,1},{1408,1},{1409,1},{1410,1}
 };
 for(auto& g:groups)if(g.record==record)return g;
 return {};
}
inline unsigned Group(unsigned record){return LookupCarryGroup(record).group;}
inline bool Recover(const D2RL::PluginContext* context,const D2RL::Items::ItemInfo& item,Collection& c){
 using namespace D2RL;
 if(!Items||!Items->getItemInfo||!HasItemServiceField(Items,ItemServiceDetailsFieldEnd)||!Items->getItemDetails||!AddEntry||!AddStat||!Validate(item,c))return false;
 Items::ItemInfo current{.structSize=Items::ItemInfoSize};
 if(Items->getItemInfo(context,item.handle,&current)!=Items::Result::Success||
    current.runtimeId!=item.runtimeId||current.itemSeed!=item.itemSeed||current.code!=item.code||
    !(current.stateFlags&Items::ItemStateIdentified)||current.qualityRecordId!=item.qualityRecordId||current.quality!=Items::Quality::Unique||current.container!=Items::ItemContainer::CustomPage||current.inventoryPage!=6)return false;
 std::array<Items::ItemStatValue,512> values{};Items::ItemDetails details{.structSize=Items::ItemDetailsSize};
 if(Items->getItemDetails(context,item.handle,&details,values.data(),unsigned(values.size()))!=Items::Result::Success||!details.statCount||details.statCount>values.size())return false;
 std::vector<Stat> stats;bool weight=false;
 for(unsigned n=0;n<details.statCount;++n){auto& v=values[n];if(v.statId>=0x8000)return false;
  if(v.statId==384&&!v.layer){if(weight)continue;weight=true;stats.push_back({384,0,Cells(item.code)});}
  else stats.push_back({v.statId,v.layer,v.value});
 }
 if(!weight)stats.push_back({384,0,Cells(item.code)});
 // Allocate with the original DLL's vector implementation; no CRT ownership crosses modules.
 Entry entry{item.runtimeId,item.itemSeed,Group(unsigned(item.qualityRecordId)),false,{}, {}};
 Entry* destination=c.entries.end;
 if(destination!=c.entries.capacity){*destination=entry;++c.entries.end;}
 else {AddEntry(&c.entries,c.entries.end,&entry);destination=c.entries.end-1;}
 for(auto& v:stats){auto& vec=destination->stats;if(vec.end!=vec.capacity)*vec.end++=v;else AddStat(&vec,vec.end,&v);}
 destination->eligible=true;c.valid=true;++Recoveries;
 if(Log&&Recoveries<=8){char message[180];std::snprintf(message,sizeof(message),"Merc unique SDK stat recovery: id=%u unique=%d stats=%u weight=%d (native ownership/requirements retained)",item.runtimeId,item.qualityRecordId,unsigned(stats.size()),Cells(item.code));Log->LogInfo(message);}
 return true;
}
inline Action __cdecl Collect(const D2RL::PluginContext* context,const D2RL::Items::ItemInfo* item,void* raw) noexcept {
 SharedGuard guard;if(!Enabled)return Action::Stop;
 auto* c=static_cast<Collection*>(raw);if(!Original||!c)return Action::Stop;
 const bool valid=c->valid;
 // The native callback may grow the vector. Track counts, not old pointers.
 auto count=[&](){return c->entries.begin?c->entries.end-c->entries.begin:0;};
 const auto before=count();
 auto result=Original(context,item,raw);
 if(!valid||!item||item->structSize<D2RL::Items::ItemInfoSize||
    item->quality!=D2RL::Items::Quality::Unique||!Cells(item->code)||!(item->stateFlags&D2RL::Items::ItemStateIdentified)||
    item->container!=D2RL::Items::ItemContainer::CustomPage||item->inventoryPage!=6)return result;
 const auto carry=LookupCarryGroup(unsigned(item->qualityRecordId));
 if(carry.cells&&Cells(item->code)!=carry.cells)return result;
 if(result==Action::Continue){
  // Correct only the eligible item FMMP just appended. Skips and requirement
  // failures remain authoritative. Recovery below uses the same group table.
  if(carry.cells&&c->valid&&count()==before+1){
   auto& entry=c->entries.begin[before];
   if(entry.eligible&&entry.id==item->runtimeId&&entry.seed==item->itemSeed&&entry.group==1)
    entry.group=carry.group;
  }
  return result;
 }
 if(result!=Action::Stop||c->valid||count()!=before)return result;
 try{if(Recover(context,*item,*c))return Action::Continue;}catch(...){c->valid=false;}
 if(Log&&Rejected++<8)Log->LogInfo("Merc unique recovery rejected: SDK identity/details or native ownership/requirements failed; no stats granted.");
 return result;
}
inline bool ExactFile(HMODULE module){
 wchar_t path[MAX_PATH]{};if(!GetModuleFileNameW(module,path,MAX_PATH))return false;
 std::ifstream file(path,std::ios::binary);if(!file)return false;std::vector<unsigned char> data((std::istreambuf_iterator<char>(file)),{});
 BCRYPT_ALG_HANDLE alg=nullptr;BCRYPT_HASH_HANDLE hash=nullptr;unsigned char digest[32]{};bool ok=false;
 if(BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,nullptr,0)>=0&&BCryptCreateHash(alg,&hash,nullptr,0,nullptr,0,0)>=0&&BCryptHashData(hash,data.data(),ULONG(data.size()),0)>=0&&BCryptFinishHash(hash,digest,32,0)>=0){
  char hex[65]{};for(int i=0;i<32;++i)std::snprintf(hex+i*2,3,"%02x",digest[i]);ok=!std::strcmp(hex,"94bad6f7789a16aa7045c0d15b749ade171c88f30189b55ac5a39645fd870440");
 }
 if(hash)BCryptDestroyHash(hash);if(alg)BCryptCloseAlgorithmProvider(alg,0);return ok;
}
inline bool Install(const D2RL::PluginContext* context){
 auto module=GetModuleHandleW(L"d2rl-fmmp-mercenary-charms.dll");if(!module||!ExactFile(module))return false;
 Module=reinterpret_cast<unsigned char*>(module);Log=context;
 if(context->QueryService(&Items)!=D2RL::ServiceQueryResult::Success||!D2RL::HasItemServiceField(Items,D2RL::ItemServiceDetailsFieldEnd)||!Items->getItemDetails)return false;
 auto* site=Module+0x829f;
 if(std::memcmp(site,Expected,7)||std::memcmp(Module+0x9ae6,EncodingExpected,7)||std::memcmp(Module+0x9b04,BoundExpected,5))return false;
 // Indirect callback operand in nearby non-executable storage; no native guard is bypassed.
 void* slot=nullptr;uintptr_t origin=reinterpret_cast<uintptr_t>(Module)&~uintptr_t(0xffff);
 for(uintptr_t delta=0x10000;delta<0x70000000&&!slot;delta+=0x10000)slot=VirtualAlloc(reinterpret_cast<void*>(origin+delta),4096,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);
 if(!slot)return false;*static_cast<Callback*>(slot)=Collect;
 intptr_t displacement=reinterpret_cast<intptr_t>(slot)-reinterpret_cast<intptr_t>(site+7);
 if(displacement<INT32_MIN||displacement>INT32_MAX){VirtualFree(slot,0,MEM_RELEASE);return false;}
 Original=reinterpret_cast<Callback>(Module+0x8fe0);AddStat=reinterpret_cast<decltype(AddStat)>(Module+0x14d0);AddEntry=reinterpret_cast<decltype(AddEntry)>(Module+0x1670);
 unsigned char replacement[]={0x4c,0x8b,0x0d,0,0,0,0};int32_t disp=int32_t(displacement);std::memcpy(replacement+3,&disp,4);
 DWORD old=0;if(!VirtualProtect(site,7,PAGE_EXECUTE_READWRITE,&old)){VirtualFree(slot,0,MEM_RELEASE);return false;}
 // A callback already dispatched by the other plugin must never point to unloaded code.
 HMODULE self=nullptr, pinnedMerc=nullptr;
 if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_PIN,reinterpret_cast<LPCWSTR>(&Collect),&self)||
    !GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_PIN,reinterpret_cast<LPCWSTR>(Module),&pinnedMerc)){
  DWORD ignored;VirtualProtect(site,7,old,&ignored);VirtualFree(slot,0,MEM_RELEASE);return false;
 }
 static_assert(sizeof(StatEncoding)+16<=4096);
 auto* storage=static_cast<unsigned char*>(slot);std::memcpy(storage+16,StatEncoding,sizeof(StatEncoding));
 *reinterpret_cast<void**>(storage+8)=storage+16;
 unsigned char encodingReplacement[]={0x4c,0x8b,0x05,0,0,0,0};
 intptr_t encodingOffset=reinterpret_cast<intptr_t>(storage+8)-reinterpret_cast<intptr_t>(Module+0x9aed);
 if(encodingOffset<INT32_MIN||encodingOffset>INT32_MAX){DWORD ignored;VirtualProtect(site,7,old,&ignored);VirtualFree(slot,0,MEM_RELEASE);return false;}
 int32_t encodingDisp=int32_t(encodingOffset);std::memcpy(encodingReplacement+3,&encodingDisp,4);
 DWORD encodingOld=0;if(!VirtualProtect(Module+0x9ae6,0x23,PAGE_EXECUTE_READWRITE,&encodingOld)){
  DWORD ignored;VirtualProtect(site,7,old,&ignored);VirtualFree(slot,0,MEM_RELEASE);return false;
 }
 std::memcpy(Module+0x9ae6,encodingReplacement,7);unsigned count=StatCount;std::memcpy(Module+0x9b05,&count,4);
 FlushInstructionCache(GetCurrentProcess(),Module+0x9ae6,0x23);DWORD encodingIgnored;VirtualProtect(Module+0x9ae6,0x23,encodingOld,&encodingIgnored);
 EncodingPatched=true;Site=site;Slot=slot;Enabled=true;
 std::memcpy(site,replacement,7);FlushInstructionCache(GetCurrentProcess(),site,7);DWORD ignored;VirtualProtect(site,7,old,&ignored);
 context->LogInfo("Merc charm adapter v2 installed: projection encoding uses Workshop ItemStatCost, including extended unique/charm stats; native ownership and requirements retained.");return true;
}
inline void Uninstall() noexcept {
 AcquireSRWLockExclusive(&Gate);Enabled=false;Log=nullptr;
 if(Site){DWORD old=0;if(VirtualProtect(Site,7,PAGE_EXECUTE_READWRITE,&old)){
   std::memcpy(Site,Expected,7);FlushInstructionCache(GetCurrentProcess(),Site,7);DWORD ignored;VirtualProtect(Site,7,old,&ignored);
   Site=nullptr;
 }}
 if(EncodingPatched){DWORD old=0;if(VirtualProtect(Module+0x9ae6,0x23,PAGE_EXECUTE_READWRITE,&old)){
  std::memcpy(Module+0x9ae6,EncodingExpected,7);std::memcpy(Module+0x9b04,BoundExpected,5);
  FlushInstructionCache(GetCurrentProcess(),Module+0x9ae6,0x23);DWORD ignored;VirtualProtect(Module+0x9ae6,0x23,old,&ignored);EncodingPatched=false;
 }}
 // Keep the tiny pointer slot and pinned code alive for already-dispatched foreign callbacks.
 ReleaseSRWLockExclusive(&Gate);
}
}

