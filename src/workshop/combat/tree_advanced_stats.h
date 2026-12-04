#pragma once
#include <D2RLPlugin/threads.h>
#include <atomic>
// Native static-digit labels avoid the loader's broken child-path resolver.
// Only the UI thread traverses widgets; no native pointer survives a callback.
namespace TreeAdvancedStats {
inline const D2RL::ThreadService* Threads=nullptr;
inline const D2RL::WidgetService* Widgets=nullptr;
inline const D2RL::PluginContext* WidgetContext=nullptr;
inline const D2RL::OverlayService* Overlay=nullptr;
inline D2RL::Overlay::CallbackHandle Handle=0;
inline std::atomic<bool> Pending{false};
inline bool DigitVisible(int value,int position,int digit){
 constexpr int power[]={10000,1000,100,10,1};
 return position>=0&&position<5&&value/power[position]%10==digit&&(position==4||value>=power[position]);
}
inline void UpdateNative() noexcept {
 __try {
  if(!LeagueStorage::LocalPlayer)return;
  auto player=LeagueStorage::LocalPlayer();if(!Curses::Player(player))return;
  constexpr int channels[]={0,1,2,3,5,6};int values[6]{};
  for(int i=0;i<6;++i)values[i]=std::clamp(TreeStats::Value(player,channels[i]),0,65535);
  values[4]=std::clamp(TreeEffects::TotalPercent(player),0,65535);values[5]=std::clamp(TreeEffects::RadiusHalfYards(player),0,65535);
  if(WorkshopWidgets::Supported(Widgets)){
   D2RL::Widgets::WidgetHandle root=0;
   if(Widgets->findPanel(WidgetContext,"AdvancedStatsPanel",&root)!=D2RL::Widgets::Result::Success)return;
   char name[64];
   for(int row=0;row<6;++row)for(int pos=0;pos<5;++pos)for(int digit=0;digit<10;++digit){
    std::snprintf(name,sizeof(name),"AstralDigit_%d_%d_%d",row,pos,digit);
    WorkshopWidgets::Visible(WidgetContext,Widgets,root,name,DigitVisible(row==5?values[row]/2:values[row],pos,digit));
   }
   for(int digit=0;digit<2;++digit){
    std::snprintf(name,sizeof(name),"AstralFraction_%d",digit);
    WorkshopWidgets::Visible(WidgetContext,Widgets,root,name,values[5]%2==digit);
   }
   Widgets->releaseHandle(WidgetContext,root);return;
  }
  auto core=reinterpret_cast<unsigned char*>(GetModuleHandleW(L"D2RCore.dll"));
  auto exe=reinterpret_cast<unsigned char*>(GetModuleHandleW(nullptr));
  const unsigned char guard[]={0xff,0x25,0xf2,0x51,0xb3,0x03};
  if(!core||!exe||std::memcmp(exe+0x2f5020,guard,sizeof(guard)))return;
  auto global=*reinterpret_cast<unsigned char***>(core+0x701bb0);if(!global||!*global)return;
  auto roots=*reinterpret_cast<unsigned char***>(*global+0x58);auto count=*reinterpret_cast<size_t*>(*global+0x60);if(count>2048)return;
  for(size_t j=0;j<count;++j){auto root=roots[j];if(!root||!root[0x51])continue;
   auto name=*reinterpret_cast<const char**>(root+8);if(!name||std::strcmp(name,"AdvancedStatsPanel"))continue;
   auto children=*reinterpret_cast<unsigned char***>(root+0x58);auto n=*reinterpret_cast<size_t*>(root+0x60);if(n>16384)return;
   for(size_t k=0;k<n;++k){auto widget=children[k];if(!widget)continue;auto key=*reinterpret_cast<const char**>(widget+8);if(!key)continue;
    int row,pos,digit;bool visible;
    if(std::sscanf(key,"AstralDigit_%d_%d_%d",&row,&pos,&digit)==3&&row>=0&&row<6&&pos>=0&&pos<5)
     visible=DigitVisible(row==5?values[row]/2:values[row],pos,digit);
    else if(std::sscanf(key,"AstralFraction_%d",&digit)==1)visible=values[5]%2==digit;
    else continue;
    auto table=*reinterpret_cast<void***>(widget);auto show=reinterpret_cast<void(__fastcall*)(void*,bool)>(table[10]);
    const unsigned char setter[]={0x88,0x51,0x51,0xc3};if(!show||std::memcmp(reinterpret_cast<const void*>(show),setter,sizeof(setter)))return;
    show(widget,visible);
   }
  }
 }__except(EXCEPTION_EXECUTE_HANDLER){}
}
inline void __cdecl Sync(const D2RL::PluginContext*,void*) noexcept {UpdateNative();Pending=false;}
inline void __cdecl Draw(const D2RL::PluginContext* c,const D2RL::Overlay::Frame*,void*) noexcept {
 static ULONGLONG next=0;auto now=GetTickCount64();if(now<next)return;next=now+200;
 if(!Pending.exchange(true)&&Threads->runOnUiThread(c,Sync,nullptr)!=D2RL::Threads::Result::Success)Pending=false;
}
inline bool Install(const D2RL::PluginContext* c){
 WidgetContext=c;(void)c->QueryService(&Widgets);
 if(c->QueryService(&Threads)!=D2RL::ServiceQueryResult::Success||c->QueryService(&Overlay)!=D2RL::ServiceQueryResult::Success)return false;
 D2RL::Overlay::CallbackRegistration draw{.structSize=D2RL::Overlay::CallbackRegistrationSize,.phase=D2RL::Overlay::Phase::AfterGameUi,.callback=Draw};
 return Overlay->registerFrameCallback(c,&draw,&Handle)==D2RL::Overlay::Result::Success;
}
}
