#pragma once
#include "../ailment_stats.h"
// ws-tree is saved and replicated, but has no native description string.
// Always read the hovered item's actual rolls, including older drops.
namespace ThroneTooltip {
constexpr int CrownId=1584, RollStat=AilmentStats::stat, RollLayer=15;
using Layers=std::array<int,16>;
inline Layers ReadLayers(const D2RL::PluginContext* c,D2RL::ItemHandle handle,const D2RL::Items::ItemInfo& info) noexcept {
 Layers rolls{};
 auto items=PoeMythicals::Items;
 if(D2RL::HasItemServiceField(items,D2RL::ItemServiceDetailsFieldEnd)&&items->getItemDetails){
  D2RL::Items::ItemDetails details{.structSize=D2RL::Items::ItemDetailsSize};
  std::array<D2RL::Items::ItemStatValue,128> stats{};
  if(items->getItemDetails(c,handle,&details,stats.data(),unsigned(stats.size()))==D2RL::Items::Result::Success){
   for(unsigned i=0;i<std::min<unsigned>(details.statCount,unsigned(stats.size()));++i){
    const auto& s=stats[i];
    if(s.statId==RollStat&&s.layer<rolls.size()&&s.value>0&&s.value<=65535)rolls[s.layer]+=s.value;
   }
   return rolls;
  }
 }
 if(!WorkshopPlayer::Find||!Ramp::GetUnit)return rolls;
 auto u=static_cast<unsigned*>(WorkshopPlayer::Find(info.runtimeId,4));
 if(!u||u[0]!=4||u[1]!=info.classId||u[2]!=info.runtimeId)return rolls;
 for(int layer:AilmentStats::layers)rolls[layer]=Ramp::GetUnit(u,RollStat,layer);
 for(int layer:{0,13,14,15})rolls[layer]=Ramp::GetUnit(u,RollStat,layer);
 return rolls;
}
inline std::string SpellLines(const Layers& rolls) {
 std::string text;
 for(unsigned i=0;i<8;++i){
  const int amount=AilmentStats::value(i,rolls[AilmentStats::layers[i/2]]);
  if(!amount)continue;
  if(!text.empty())text+='\n';
  text+="\xee\x81\xbe" "3+"+std::to_string(amount)+"% "+AilmentStats::labels[i];
  if(i<6)text+=" with Spells";
 }
 if(!text.empty())text+="\xee\x81\xbe" "0";
 return text;
}
inline void __cdecl Tooltip(const D2RL::PluginContext* c,D2RL::SharedEvents::ItemTooltipEvent* e,void*) noexcept {
 auto items=PoeMythicals::Items;
 if(!e||!e->text||!items||!items->getItemInfo)return;
 D2RL::Items::ItemInfo info{.structSize=D2RL::Items::ItemInfoSize};
 if(items->getItemInfo(c,e->item,&info)!=D2RL::Items::Result::Success||
    (info.quality!=D2RL::Items::Quality::Unique&&info.quality!=D2RL::Items::Quality::Set)||
    info.code==D2RL::Items::MakeItemCode("Wsig"))return;
 const auto rolls=ReadLayers(c,e->item,info);
 std::string text;
 if(info.code==D2RL::Items::MakeItemCode("Y96")&&info.qualityRecordId==1585){
  int amount=rolls[SC2Items::FrostmourneLayer];
  text=SC2Items::GoldLines("+"+(amount>=200&&amount<=400?std::to_string(amount):"200-400")+" Life after each Kill");
 }else if(info.code==D2RL::Items::MakeItemCode("cm2")&&info.qualityRecordId==1586){
  auto range=[&](int layer,int low,int high){
   int value=rolls[layer];
   return value>=low&&value<=high?std::to_string(value):std::to_string(low)+"-"+std::to_string(high);
  };
  text=SC2Items::GoldLines("+"+range(13,13,20)+"% Total Damage\n"+
   range(15,7,13)+"% Total Damage Reduction\n+"+range(0,7,10)+"% Cooldown Recovery");
 }else if(info.code==D2RL::Items::MakeItemCode("cm1")&&info.qualityRecordId==CrownId){
  int roll=rolls[RollLayer];
  std::string amount=roll>=5&&roll<=10?std::to_string(roll):"5-10";
  text=SC2Items::GoldLines("Congratulations!\n"+amount+"% Total Damage Reduction");
 }else{
  if(!(info.stateFlags&D2RL::Items::ItemStateIdentified))return;
  text=SpellLines(rolls);
  if(text.empty())return;
 }
 if(text.size()>=e->capacity)return;
 std::memcpy(e->text,text.c_str(),text.size()+1);
 e->length=unsigned(text.size());
}
inline bool Install(const D2RL::PluginContext* c){
 const D2RL::SharedEventService* events=nullptr;
 if(c->QueryService(&events)!=D2RL::ServiceQueryResult::Success)return false;
 D2RL::SharedEvents::ItemTooltipListener listener{
  .structSize=D2RL::SharedEvents::ItemTooltipListenerSize,
  .region=D2RL::SharedEvents::ItemTooltipRegion::Attributes,
  .position=D2RL::SharedEvents::ItemTooltipPosition::Top,.callback=Tooltip};
 D2RL::SharedEvents::ListenerHandle h{};
 return events->registerItemTooltipListener(c,&listener,&h)==D2RL::SharedEvents::Result::Success;
}
}
