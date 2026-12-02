#pragma once
#include <atomic>
#include <cstring>
// Crash reports 2026-12-02: F6A030 loads a released handle at +10, then
// A46950 attempts to lock handle+20. Do not enter that callback when released.
namespace ResourceCallbackGuard {
using Fn=void(__fastcall*)(void*,void*);
inline Fn Original=nullptr;
inline const D2RL::PluginContext* Context=nullptr;
inline std::atomic<unsigned> Skipped{0};
inline void __fastcall Invoke(void* context,void* argument){
 void* resource=nullptr;
 if(context)std::memcpy(&resource,static_cast<unsigned char*>(context)+0x10,sizeof(resource));
 if(!resource){auto n=Skipped.fetch_add(1,std::memory_order_relaxed);if(Context&&n<8)Context->LogInfo("Skipped released resource callback (portal crash guard)");return;}
 if(Original)Original(context,argument);
}
inline bool Install(const D2RL::PluginContext* c){
 constexpr unsigned char guard[]={0x48,0x89,0x5c,0x24,0x10,0x57,0x48,0x83,0xec,0x20,0x48,0x8b,0x79,0x10};
 auto hook=D2RL::MakeInlineHook(0xf6a030,guard,sizeof(guard),reinterpret_cast<void*>(Invoke),reinterpret_cast<void**>(&Original));
 if(!c->api->installInlineHook(c,&hook))return false;
 Context=c;
 c->LogInfo("Resource completion callback: released-handle null guard enabled (Radament portal crash signature)");return true;
}
}
