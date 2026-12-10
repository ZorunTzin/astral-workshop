#define main PreviousAuraTests
#include "aura_test.cpp"
#undef main
#include <string>
#include <map>
static std::map<std::string,bool> shown;
static std::map<std::string,std::string> texts;
static std::vector<std::string> names;
static unsigned lookups=0,opens=0,closes=0;
static bool panelOpen=false;
int main(){
 PreviousAuraTests();using namespace D2RL;
 WorkshopWidgets::Names(Arena::NativeChoiceLayout,[](const char* key){shown[key]=true;});
 assert(shown.size()<70);
 WidgetService svc{};svc.serviceSize=WidgetServiceSize;svc.serviceVersion=1;
 svc.findPanel=[](const PluginContext*,const char*,Widgets::WidgetHandle* h) noexcept{*h=1;return Widgets::Result::Success;};
 svc.findWidget=[](const PluginContext*,Widgets::WidgetHandle,const char* key,Widgets::WidgetHandle* h) noexcept{assert(shown.count(key));++lookups;names.emplace_back(key);*h=names.size()+1;return Widgets::Result::Success;};
 svc.setWidgetVisible=[](const PluginContext*,Widgets::WidgetHandle h,bool v) noexcept{shown[names.at(h-2)]=v;return Widgets::Result::Success;};
 svc.setText=[](const PluginContext*,Widgets::WidgetHandle h,const char* text) noexcept{texts[names.at(h-2)]=text;return Widgets::Result::Success;};
 svc.releaseHandle=[](const PluginContext*,Widgets::WidgetHandle) noexcept{return Widgets::Result::Success;};
 Arena::ChoiceWidgets=&svc;Arena::Run r;r.start(1,1,123);r.phase=Arena::Phase::Choice;r.roll();
 assert(Arena::SetWidgetOffers(r)==3&&lookups<60&&Arena::ChoiceApplyComplete);
 auto key=Arena::ChoiceKey(r);assert(key==Arena::ChoiceKey(r));r.roll();assert(key!=Arena::ChoiceKey(r));
 // Every catalog entry, all stages, all rarities and league substitutions.
 for(int stage=1;stage<=5;++stage)for(int mod=0;mod<Arena::ModCount;++mod)for(int tier=0;tier<5;++tier){
  r.stage=stage;for(auto& o:r.offers)o={Arena::Mod(mod),tier,1,0};
  assert(Arena::SetWidgetOffers(r)==3);assert(!texts["OfferText_0"].empty());
 }
 for(int league=1;league<=5;++league){r.offers[0]={Arena::Mod::LeagueWave,2,league,0};assert(Arena::SetWidgetOffers(r)==3);}
 Arena::ShowActive=true;for(int i=0;i<10;++i)r.bonuses[i]=10+i;
 Arena::SetWidgetOffers(r);assert(shown["ActiveNext"]&&!shown["OfferText_0"]);
 Arena::ActivePage=1;Arena::SetWidgetOffers(r);assert(shown["ActiveText_1"]&&!shown["ActiveText_2"]);
 // Recreated root: disregard all JSON visibility defaults.
 for(auto& [name,v]:shown)v=true;
 Arena::ShowActive=false;lookups=0;assert(Arena::SetWidgetOffers(r)==3&&lookups<60);
 int rarityCount=0;for(auto& [name,v]:shown){if(name.starts_with("Rarity_")&&v)++rarityCount;if(name.starts_with("ActiveText_"))assert(!v);}
 assert(rarityCount==3&&!shown["ActiveNext"]&&!shown["ActiveHelp"]&&!shown["ActiveEmpty"]);
 PanelService panels{};
 panels.getPanelInfo=[](const PluginContext*,Panels::RegistrationHandle,Panels::PanelInfo* info) noexcept{info->presentationState=panelOpen?Panels::PresentationState::Open:Panels::PresentationState::Closed;return Panels::Result::Success;};
 panels.closePanel=[](const PluginContext*,Panels::RegistrationHandle) noexcept{panelOpen=false;++closes;return Panels::Result::Success;};
 panels.openPanel=[](const PluginContext*,Panels::RegistrationHandle) noexcept{panelOpen=true;++opens;return Panels::Result::Success;};
 Arena::ChoicePanels=&panels;Arena::ChoicePanel=1;Arena::ChoiceSessionActive=true;panelOpen=true;
 Arena::Display={r,0,true,"",true};Arena::Command=123;
 Lifecycle::GameplayEvent event{};event.kind=Lifecycle::GameplayEventKind::GameLeft;
 Arena::ChoiceSessionEvent(nullptr,&event,nullptr);
 assert(!panelOpen&&!Arena::Display.visible&&!Arena::ChoiceSessionActive&&Arena::Command==0&&closes==1);
 // Already queued UI work, even with a late stale publish, cannot reopen in menu.
 Arena::Display={r,0,true,"",true};Arena::ChoiceSyncPending=true;
 Arena::SyncChoicePanel(nullptr,nullptr);assert(!panelOpen&&opens==0&&!Arena::ChoiceSyncPending);
 event.kind=Lifecycle::GameplayEventKind::GameJoined;Arena::ChoiceSessionEvent(nullptr,&event,nullptr);assert(!Arena::ChoiceSessionActive);
 event.kind=Lifecycle::GameplayEventKind::LocalPlayerReady;Arena::ChoiceSessionEvent(nullptr,&event,nullptr);assert(Arena::ChoiceSessionActive&&!Arena::Display.visible);
 printf("PASS: compact layout, all card variants, reopen visibility, active pages, immediate game-exit close and queued stale callback.\n");
}
