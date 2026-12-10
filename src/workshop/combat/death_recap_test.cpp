#define main ExistingTests
#include "aura_test.cpp"
#undef main
int main(){
 ExistingTests();using namespace DeathRecap;
 History h;Totals weights{};weights[0]=1;weights[1]=3;h.add(0,1024,weights);auto t=h.total(124);assert(t[0]==256&&t[1]==768);assert(h.total(125)==Totals{});
 h.add(125,100,{});assert(h.total(125)[8]==100);h.add(126,-99,weights);assert(h.total(126)[8]==100);
 for(unsigned frame=127;frame<400;++frame)h.add(frame,1,weights);auto sum=h.total(399);assert(sum[0]+sum[1]+sum[8]==125);
 assert(HintEligible(1,false)&&HintEligible(5,false)&&!HintEligible(6,false)&&!HintEligible(1,true)&&!HintEligible(0,false));

 // Regression from live logs: 16 dead placeholder units exhausted all recap slots at frame 5.
 DeathRecap::Game=nullptr;::Frame(5);Reset(game);
 for(unsigned i=2;i<40;++i){Unit placeholder;placeholder.id=i;placeholder.mode=0;placeholder.stats[6]=0;assert(!DeathRecap::Find(&placeholder));}
 Unit monster;monster.type=1;monster.id=50;monster.stats[6]=256;assert(!DeathRecap::Find(&monster));
 for(const auto& slot:DeathRecap::Players)assert(slot.id==~0u);
 player.lists.clear();player.stats.clear();player.stats[6]=1000*256;player.mode=1;::Frame(100);Game=nullptr;Reset(game);
 alignas(8) unsigned char packet[0x200]{};int phys=100*256,fire=300*256;std::memcpy(packet+0x18,&phys,4);std::memcpy(packet+0x20,&fire,4);
 auto observation=Begin(game,&player,packet,false);player.stats[6]-=200*256;End(game,&player,observation);
 auto p=Find(&player);t=p->history.total(100);assert(t[0]==50*256&&t[1]==150*256);
 // Fully absorbed/blocked damage adds nothing; nested callbacks cannot double count.
 auto recorded=p->history.recorded;observation=Begin(game,&player,packet,false);End(game,&player,observation);assert(p->history.recorded==recorded);
 auto outer=Begin(game,&player,packet,false),inner=Begin(game,&player,packet,false);player.stats[6]-=100*256;End(game,&player,inner);End(game,&player,outer);assert(p->history.recorded==recorded+100*256);
 auto& poison=player.lists[2];poison.expiry=999;poison.stats[74]=-3;
 auto& burning=player.lists[115];burning.expiry=999;burning.stats[74]=-1;
 // The observer attributes actual periodic HP loss, rather than the displayed rate.
 observation=Begin(game,&player,nullptr,true);player.stats[6]-=4*256;End(game,&player,observation);t=p->history.total(100);assert(t[5]==3*256&&t[6]==256);
 static int playerRegenCalls=0;OriginalPlayerRegen=[](void*,void* u,int a,int b){assert(a==12&&b==34);++playerRegenCalls;static_cast<Unit*>(u)->stats[6]-=4*256;};
 auto oldScheduled=scheduled;PlayerRegen(game,&player,12,34);assert(playerRegenCalls==1&&scheduled==oldScheduled);t=p->history.total(100);assert(t[5]==6*256&&t[6]==2*256);
 player.lists.clear();observation=Begin(game,&player,packet,false);player.stats[6]=0;End(game,&player,observation);assert(p->dead);auto frozen=p->frozen;
 ::Frame(500);Reset(game);assert(p->frozen==frozen);player.stats[6]=1000*256;Begin(game,&player,packet,false);assert(!p->dead&&p->history.total(500)==Totals{});

 // A dead unit may retain positive server HP. Freeze by mode and render the client death screen.
 player.mode=17;player.stats[6]=1000*256;*reinterpret_cast<void**>(game+0x2230)=&player;
 DeathRecap::Frame(game);assert(p->dead);Begin(game,&player,packet,false);assert(p->dead);
 static unsigned textCalls=0;static D2RL::OverlayService overlay{};
 overlay.drawText=[](const D2RL::PluginContext*,const D2RL::Overlay::TextRequest*)noexcept{++textCalls;return D2RL::Overlay::Result::Success;};
 overlay.drawFilledRectangle=[](const D2RL::PluginContext*,const D2RL::Overlay::FilledRectangleRequest*)noexcept{return D2RL::Overlay::Result::Success;};
 Overlay=&overlay;LeagueStorage::LocalPlayer=[]()->void*{return &player;};
 D2RL::Overlay::Frame screen{};screen.screenWidth=3840;screen.screenHeight=2160;Draw(nullptr,&screen,nullptr);assert(textCalls==11);
 player.mode=1;DeathRecap::Frame(game);assert(!p->dead);*reinterpret_cast<void**>(game+0x2230)=nullptr;
 // Native HP updates outside the old damage callback must not show all zeros.
 DeathRecap::Players={};DeathRecap::Views={};player.mode=1;player.stats[6]=1000*256;::Frame(510);Reset(game);auto sampled=Find(&player);Sample(*sampled,&player);
 player.stats[6]-=75*256;::Frame(511);Reset(game);Sample(*sampled,&player);assert(sampled->history.total(511)[8]==75*256);
 auto w=Begin(game,&player,packet,false);player.stats[6]-=100*256;End(game,&player,w);Sample(*sampled,&player);assert(sampled->history.recorded==175*256);
 player.stats[6]=0;player.mode=17;::Frame(512);Reset(game);Sample(*sampled,&player);Freeze(*sampled);assert(sampled->history.recorded==1000*256);player.mode=1;player.stats[6]=1000*256;
 puts("PASS recap fallback: real HP loss captured, observed callbacks not double-counted, lethal sample frozen.");
 // Both new buffs use the native buff function through its trampoline, without recursion.
 AuraBuffs::Players={};AuraBuffs::OriginalBuff=Aura;player.lists.clear();player.stats[9]=1000*256;player.stats[8]=1000*256;
 for(int sid:{258,267}){player.levels[sid]=10;assert(AuraBuffs::Cost(AuraBuffs::Index(sid),10)==(sid==258?135:270));assert(AuraBuffs::Toggle(game,&player,sid,10)==1);}
 assert(AuraBuffs::Reservation(game,&player)==405*256);
 for(int sid:{258,267})assert(AuraBuffs::Toggle(game,&player,sid,10)==1);
 assert(AuraBuffs::Reservation(game,&player)==0);
 AuraBuffs::ItemCall=true;assert(AuraBuffs::Toggle(game,&player,258,10)==1);AuraBuffs::ItemCall=false;
 // Native monster flags: champion 4; unique 8; superunique 2. Boss class takes precedence.
 Unit ranked;ranked.type=1;ranked.cls=0;alignas(8) unsigned char md[80]{};void* ptr=md;std::memcpy(reinterpret_cast<unsigned char*>(&ranked)+0x10,&ptr,8);
 assert(EliteResistance::Scale(&ranked,1000)==1000);
 for(auto pair:{std::pair<unsigned short,int>{4,750},{8,500},{2,500}}){std::memcpy(md+0x1a,&pair.first,2);assert(EliteResistance::Scale(&ranked,1000)==pair.second);}
 ranked.cls=156;assert(EliteResistance::Scale(&ranked,1000)==250);assert(EliteResistance::Scale(&player,1000)==1000);
 // Gravity curse scales every resolved damage component, and disappears with the curse.
 Unit enemy;enemy.type=1;enemy.lists[Assassin::GravitySlow].expiry=999;
 auto oldLevel=Curses::ListLevel;Curses::ListLevel=[](void*)->int{return 20;};
 int amount=100;for(unsigned off:{0x18u,0x20u,0x24u,0x2cu,0x30u,0x34u,0x38u,0x134u})std::memcpy(packet+off,&amount,4);
 Assassin::GravityIncoming(game,&enemy,packet);for(unsigned off:{0x18u,0x20u,0x24u,0x2cu,0x30u,0x34u,0x38u,0x134u})assert(Barbarian::ReadDamage(packet,off)==130);
 enemy.lists.clear();Assassin::GravityIncoming(game,&enemy,packet);assert(Barbarian::ReadDamage(packet,0x134)==130);Curses::ListLevel=oldLevel;
 puts("PASS recap 5-second cutoff/wrap, actual HP loss, absorption, nested hits, poison/burn attribution, frozen death snapshot, respawn reset, hint gates and Gravity damage multiplier.");
}
