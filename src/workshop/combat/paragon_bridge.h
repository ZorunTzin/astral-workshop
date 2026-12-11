#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <algorithm>
#include <cstdint>
#include <atomic>
namespace ParagonBridge {
using BonusFn=int(__cdecl*)(unsigned,unsigned) noexcept;
inline BonusFn TestBonus=nullptr;
inline int Bonus(void* unit,unsigned stat)noexcept{
 if(!unit||static_cast<unsigned*>(unit)[0]!=0)return 0;
 auto fn=TestBonus;
 if(!fn){
  // Pin once resolved: calls remain safe if the plugin is disabled/unloaded.
  static std::atomic<BonusFn> cached{nullptr};fn=cached.load();
  if(!fn){HMODULE module=nullptr;if(GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_PIN,L"d2rl-workshop-paragon.dll",&module)){
   fn=reinterpret_cast<BonusFn>(GetProcAddress(module,"WorkshopParagonBonusV1"));cached.store(fn);
  }}
 }
 return fn?std::clamp(fn(static_cast<unsigned*>(unit)[2],stat),0,10000):0;
}
inline int Scale(int value,void* unit,unsigned stat)noexcept{return int(std::clamp<std::int64_t>(std::int64_t(value)*(100+Bonus(unit,stat))/100,0,0x3fffffff));}
inline double Radius(double radius,void* unit)noexcept{return radius*(100+Bonus(unit,19))/100.0;}
}
