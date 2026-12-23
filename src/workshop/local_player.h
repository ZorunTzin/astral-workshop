#pragma once
#include <D2RLPlugin/api.h>
#include <D2RLPlugin/lifecycle_events.h>
#include <atomic>
#include <cstring>
namespace WorkshopPlayer {
inline std::atomic<unsigned> Id{D2RL::Lifecycle::InvalidUnitId};
// UI callbacks only publish lifecycle state. Server-side consumers own
// their queues. The low bit marks a closed game, the upper bits identify
// transitions even when the game pointer and the player ID are reused.
inline std::atomic<unsigned> SessionKey{0};
inline bool Current(unsigned key) noexcept {return !(key&1u)&&SessionKey.load()==key;}
using FindFn=void*(__fastcall*)(unsigned,unsigned);
inline FindFn Find=nullptr;
inline void __cdecl Event(const D2RL::PluginContext*,const D2RL::Lifecycle::GameplayEvent* e,void*) noexcept {
 if(!e)return;
 using K=D2RL::Lifecycle::GameplayEventKind;
 if(e->kind==K::GameJoined||e->kind==K::GameLeft){
  Id=D2RL::Lifecycle::InvalidUnitId;
  SessionKey.store(((SessionKey.load()&~1u)+2u)|unsigned(e->kind==K::GameLeft));
 }
 else if(e->kind==K::LocalPlayerReady)Id=e->playerId;
}
inline void* Local() noexcept {
 unsigned id=Id.load();return Find&&id!=D2RL::Lifecycle::InvalidUnitId?Find(id,0):nullptr;
}
inline bool Install(const D2RL::PluginContext* c){
 const D2RL::LifecycleService* life=nullptr;
 if(c->QueryService(&life)!=D2RL::ServiceQueryResult::Success)return false;
 constexpr unsigned char expected[]={0x4c,0x63,0xca,0x48,0x8d,0x05,0x36,0x93,0x98,0x02,0x8b,0xd1,0x44,0x8b,0xc1,0x49};
 if(!c->api->checkExpectedBytes(c,0x9a5d0,expected,sizeof(expected)))return false;
 Find=reinterpret_cast<FindFn>(c->exeBase+0x9a5d0);
 for(auto kind:{D2RL::Lifecycle::GameplayEventKind::GameJoined,D2RL::Lifecycle::GameplayEventKind::GameLeft,D2RL::Lifecycle::GameplayEventKind::LocalPlayerReady}){
  D2RL::Lifecycle::GameplayEventListener listener{.structSize=D2RL::Lifecycle::GameplayEventListenerSize,.kind=kind,.callback=Event};
  D2RL::Lifecycle::ListenerHandle handle=0;
  if(life->registerGameplayEventListener(c,&listener,&handle)!=D2RL::Lifecycle::Result::Success)return false;
 }
 return true;
}
}
