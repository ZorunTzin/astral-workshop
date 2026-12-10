#pragma once
#include "panel_layout.h"
#include "panel_text.h"
inline const PanelService* ChoicePanels=nullptr;
inline const WidgetService* ChoiceWidgets=nullptr;
inline const ThreadService* ChoiceThreads=nullptr;
inline Panels::RegistrationHandle ChoicePanel=0;
inline std::atomic<bool> ChoiceSyncPending{false};
inline unsigned ChoiceShownEpoch=0;
inline bool ChoiceHidden=false,ToggleWasDown=false;inline unsigned HiddenEpoch=0;
inline bool ShowActive=false;inline int ActivePage=0;
// Only UI-thread code accesses these snapshots. Never retain widget handles.
inline bool ChoiceSessionActive=false;
inline std::string ChoiceAppliedKey;
inline bool ChoiceApplyComplete=false;
inline std::string ChoiceKey(const Run& r){
 std::string key;auto add=[&](int n){key+=std::to_string(n);key+=',';};
 add(r.owner);add(r.epoch);add(r.stage);add(r.wave);add(r.rerolls);add(r.banishes);add(ShowActive);add(ActivePage);
 for(const auto& o:r.offers){add(int(o.mod));add(o.tier);add(o.value);}
 for(int n:r.bonuses)add(n);return key;
}
inline const char* ChoiceText(const std::string& key){
 for(const auto& entry:ChoiceTextCatalog)if(key==entry.key)return entry.text;
 return nullptr;
}
inline int SetWidgetOffers(const Run& run) noexcept {
 ChoiceApplyComplete=false;
 if(!WorkshopWidgets::Supported(ChoiceWidgets)||!ChoiceWidgets->setText)return 0;
 Widgets::WidgetHandle root=0;
 if(ChoiceWidgets->findPanel(Context,"workshop-curses/TrialChoices",&root)!=Widgets::Result::Success)return 0;
 ChoiceApplyComplete=true;
 auto set=[&](const std::string& key,bool visible,const char* text=nullptr){
  Widgets::WidgetHandle child=0;
  if(ChoiceWidgets->findWidget(Context,root,key.c_str(),&child)!=Widgets::Result::Success){ChoiceApplyComplete=false;return;}
  if(text&&ChoiceWidgets->setText(Context,child,text)!=Widgets::Result::Success)ChoiceApplyComplete=false;
  if(ChoiceWidgets->setWidgetVisible(Context,child,visible)!=Widgets::Result::Success)ChoiceApplyComplete=false;
  ChoiceWidgets->releaseHandle(Context,child);
 };
 // Explicitly update every conditional field, including initially hidden ones.
 // Native panel roots can be recreated with all children visible.
 for(int slot=0;slot<3;++slot){
  const auto& offer=run.offers[slot];auto suffix=std::to_string(slot);
  std::string key="Offer_0_"+std::to_string(run.stage)+"_"+std::to_string(int(offer.mod))+"_"+std::to_string(offer.tier);
  if(offer.mod==Mod::LeagueWave)key="League"+key+"_"+std::to_string(offer.value);
  auto text=ChoiceText(key);if(!text)ChoiceApplyComplete=false;
  set("OfferText_"+suffix,!ShowActive,text?text:"");
  set("CategoryText_"+suffix,!ShowActive,Positive[int(offer.mod)]?"CHARACTER BONUS":"MONSTER MODIFIER");
  set("Card"+suffix,!ShowActive);
  for(int tier=0;tier<5;++tier)set("Rarity_"+suffix+"_"+std::to_string(tier),!ShowActive&&tier==offer.tier);
 }
 set("WaveText",true,std::to_string(run.wave+1).c_str());
 set("RerollText",!ShowActive,("REROLLS: "+std::to_string(run.rerolls)).c_str());
 set("BanishText",!ShowActive,("BANISHES: "+std::to_string(run.banishes)).c_str());
 for(auto key:{"Reroll","Banish","Finish","FinishLabel","Hint"})set(key,!ShowActive);
 int active[ModCount]{},count=0;
 for(int i=0;i<ModCount;++i)if(run.bonuses[i])active[count++]=i;
 int page=ActivePage%std::max(1,(count+7)/8);
 for(int row=0;row<8;++row){
  int index=page*8+row;std::string value;
  if(index<count){auto text=ChoiceText("Active_0_"+std::to_string(active[index]));if(!text)ChoiceApplyComplete=false;
   value=(text?text:"")+std::string(" : ")+std::to_string(run.bonuses[active[index]]);}
  set("ActiveText_"+std::to_string(row),ShowActive&&index<count,value.c_str());
 }
 set("ActiveNext",ShowActive&&count>8);set("ActiveNextLabel",ShowActive&&count>8);
 set("ActiveHelp",ShowActive);set("ActiveEmpty",ShowActive&&!count);
 ChoiceWidgets->releaseHandle(Context,root);
 return ChoiceApplyComplete&&!ShowActive?3:0;
}
inline int SetNativeOffers(const Run& run) noexcept {return SetWidgetOffers(run);}
inline void __cdecl ChoiceSessionEvent(const PluginContext* c,const Lifecycle::GameplayEvent* event,void*) noexcept {
 if(!event)return;
 using K=Lifecycle::GameplayEventKind;
 if(event->kind!=K::GameJoined&&event->kind!=K::GameLeft&&event->kind!=K::LocalPlayerReady)return;
 // Lifecycle listeners run on the UI thread, even when AfterGameUi stops.
 ChoiceSessionActive=event->kind==K::LocalPlayerReady;
 {std::lock_guard<std::mutex> lock(ViewMutex);Display={};}
 Command=0;ChoiceHidden=false;ToggleWasDown=false;ShowActive=false;ActivePage=0;
 ChoiceAppliedKey.clear();ChoiceShownEpoch=0;
 if(ChoicePanels&&ChoicePanel)ChoicePanels->closePanel(c,ChoicePanel);
}
inline void __cdecl SyncChoicePanel(const PluginContext* c,void*) noexcept {
 try {
  View view;{std::lock_guard<std::mutex> lock(ViewMutex);view=Display;}
  Panels::PanelInfo info{.structSize=Panels::PanelInfoSize};
  bool open=ChoicePanels->getPanelInfo(c,ChoicePanel,&info)==Panels::Result::Success&&info.presentationState==Panels::PresentationState::Open;
  if(HiddenEpoch!=view.run.epoch){HiddenEpoch=view.run.epoch;ChoiceHidden=false;}
  DWORD pid=0;GetWindowThreadProcessId(GetForegroundWindow(),&pid);
  bool down=pid==GetCurrentProcessId()&&(GetAsyncKeyState(VK_CONTROL)&0x8000)&&(GetAsyncKeyState('J')&0x8000);
  if(down&&!ToggleWasDown&&view.visible)ChoiceHidden=!ChoiceHidden;ToggleWasDown=down;
  bool wanted=ChoiceSessionActive&&view.visible&&view.run.phase==Phase::Choice&&view.choiceReady&&!ChoiceHidden;
  if(!wanted){if(open)ChoicePanels->closePanel(c,ChoicePanel);ChoiceShownEpoch=0;ChoiceAppliedKey.clear();ShowActive=false;ActivePage=0;}
  else {
   if(!open){auto result=ChoicePanels->openPanel(c,ChoicePanel);ChoiceShownEpoch=0;ChoiceAppliedKey.clear();if(result!=Panels::Result::Success)c->LogWarn("Arena native choice panel could not open");}
   // Also retry after opening: the first native root can still be cached.
   auto key=ChoiceKey(view.run);
   if(key!=ChoiceAppliedKey){
    static ULONGLONG retryAt=0;auto now=GetTickCount64();if(now<retryAt){ChoiceSyncPending=false;return;}
    ChoiceApplyComplete=true;int shown=SetNativeOffers(view.run);
    if(ChoiceApplyComplete&&(ShowActive||shown==3)){ChoiceAppliedKey=std::move(key);retryAt=0;}
    else retryAt=now+250;
    if(shown==3&&ChoiceShownEpoch!=view.run.epoch){ChoiceShownEpoch=view.run.epoch;c->LogInfo("Arena native choice panel: three offer texts visible");}
   }
  }
 }catch(...){}
 ChoiceSyncPending=false;
}
inline void RequestPanelSync(){
 if(!ChoiceThreads||!ChoicePanels||!Context)return;
 static ULONGLONG next=0;auto now=GetTickCount64();if(now<next)return;next=now+50;
 if(!ChoiceSyncPending.exchange(true)&&ChoiceThreads->runOnUiThread(Context,SyncChoicePanel,nullptr)!=Threads::Result::Success)ChoiceSyncPending=false;
}
inline SharedEvents::UiMessageAction __cdecl ChoiceMessage(const PluginContext*,const SharedEvents::UiMessageEvent* e,void*) noexcept {
 if(!e||!e->text)return SharedEvents::UiMessageAction::Continue;
 if(!std::strcmp(e->text,"TrialActive")){ShowActive=!ShowActive;ActivePage=0;return SharedEvents::UiMessageAction::Consume;}
 if(!std::strcmp(e->text,"TrialActiveNext")){++ActivePage;return SharedEvents::UiMessageAction::Consume;}
 int choice=-1;
 if(!std::strcmp(e->text,"TrialClearLoot"))choice=6;
 if(!std::strcmp(e->text,"TrialReroll"))choice=4;
 if(!std::strcmp(e->text,"TrialBanish"))choice=5;
 if(!std::strcmp(e->text,"TrialFinish"))choice=3;
 for(int i=0;i<3;++i){char key[30];std::snprintf(key,sizeof(key),"TrialChoice%d",i);if(!std::strcmp(e->text,key))choice=i;}
 if(choice<0)return SharedEvents::UiMessageAction::Continue;
 std::lock_guard<std::mutex> lock(ViewMutex);
 if(!ShowActive&&Display.visible&&Display.run.phase==Phase::Choice&&Display.choiceReady)QueueChoice(Display.run.epoch,choice);
 return SharedEvents::UiMessageAction::Consume;
}
inline bool InstallChoicePanel(const PluginContext* c){
 if(c->QueryService(&ChoiceWidgets)!=ServiceQueryResult::Success||!WorkshopWidgets::Supported(ChoiceWidgets)||!ChoiceWidgets->setText)return false;
 const LifecycleService* lifecycle=nullptr;
 if(c->QueryService(&lifecycle)!=ServiceQueryResult::Success||!lifecycle->registerGameplayEventListener)return false;
 const ResourceService* resources=nullptr;const SharedEventService* events=nullptr;
 if(c->QueryService(&ChoicePanels)!=ServiceQueryResult::Success||c->QueryService(&ChoiceThreads)!=ServiceQueryResult::Success||c->QueryService(&resources)!=ServiceQueryResult::Success||c->QueryService(&events)!=ServiceQueryResult::Success)return false;
 Resources::ResourceRegistration resource{.structSize=Resources::ResourceRegistrationSize,.path="data/global/ui/layouts/workshop-curses/TrialChoiceshd.json",.bytes=NativeChoiceLayout,.byteCount=sizeof(NativeChoiceLayout)-1};Resources::RegistrationHandle resourceHandle=0;
 Panels::PanelRegistration reg{.structSize=Panels::PanelRegistrationSize,.flags=Panels::PanelFlags::None,.localId="TrialChoices"};
 if(resources->registerResource(c,&resource,&resourceHandle)!=Resources::Result::Success||ChoicePanels->registerPanel(c,&reg,&ChoicePanel)!=Panels::Result::Success)return false;
 SharedEvents::UiMessageListener listener{.structSize=SharedEvents::UiMessageListenerSize,.callback=ChoiceMessage};SharedEvents::ListenerHandle handle=0;
 for(auto kind:{Lifecycle::GameplayEventKind::GameJoined,Lifecycle::GameplayEventKind::GameLeft,Lifecycle::GameplayEventKind::LocalPlayerReady}){
  Lifecycle::GameplayEventListener session{.structSize=Lifecycle::GameplayEventListenerSize,.kind=kind,.callback=ChoiceSessionEvent};
  Lifecycle::ListenerHandle sessionHandle=0;
  if(lifecycle->registerGameplayEventListener(c,&session,&sessionHandle)!=Lifecycle::Result::Success)return false;
 }
 return events->registerUiMessageListener(c,&listener,&handle)==SharedEvents::Result::Success;
}
