#pragma once
// The Crown's roll uses the previously unassigned ws-tree layer 15. This
// item stat is saved and replicated, but has no native description string.
namespace ThroneTooltip {
constexpr int CrownId=1584, RollStat=251, RollLayer=15;
inline int Roll(const D2RL::PluginContext* c,D2RL::ItemHandle handle,const D2RL::Items::ItemInfo& info,int layer) noexcept {
 auto items=PoeMythicals::Items;
 if(D2RL::HasItemServiceField(items,D2RL::ItemServiceDetailsFieldEnd)&&items->getItemDetails){
  D2RL::Items::ItemDetails details{.structSize=D2RL::Items::ItemDetailsSize};
  std::array<D2RL::Items::ItemStatValue,128> stats{};
  if(items->getItemDetails(c,handle,&details,stats.data(),unsigned(stats.size()))==D2RL::Items::Result::Success)
   for(unsigned i=0;i<std::min<unsigned>(details.statCount,unsigned(stats.size()));++i)
    if(stats[i].statId==RollStat&&stats[i].layer==layer)return stats[i].value;
 }
 if(!WorkshopPlayer::Find||!Ramp::GetUnit)return 0;
 auto u=static_cast<unsigned*>(WorkshopPlayer::Find(info.runtimeId,4));
 if(!u||u[0]!=4||u[1]!=info.classId||u[2]!=info.runtimeId)return 0;
 return Ramp::GetUnit(u,RollStat,layer);
}
inline void __cdecl Tooltip(const D2RL::PluginContext* c,D2RL::SharedEvents::ItemTooltipEvent* e,void*) noexcept {
 auto items=PoeMythicals::Items;
 if(!e||!e->text||!items||!items->getItemInfo)return;
 D2RL::Items::ItemInfo info{.structSize=D2RL::Items::ItemInfoSize};
 if(items->getItemInfo(c,e->item,&info)!=D2RL::Items::Result::Success||
    info.quality!=D2RL::Items::Quality::Unique)return;
 std::string text;
 if(info.code==D2RL::Items::MakeItemCode("Y96")&&info.qualityRecordId==1585){
  int amount=Roll(c,e->item,info,SC2Items::FrostmourneLayer);
  text=SC2Items::GoldLines("+"+(amount>=200&&amount<=400?std::to_string(amount):"200-400")+" Life after each Kill");
 }else if(info.code==D2RL::Items::MakeItemCode("cm2")&&info.qualityRecordId==1586){
  auto range=[&](int layer,int low,int high){
   int value=Roll(c,e->item,info,layer);
   return value>=low&&value<=high?std::to_string(value):std::to_string(low)+"-"+std::to_string(high);
  };
  text=SC2Items::GoldLines("+"+range(13,13,20)+"% Total Damage\n"+
   range(15,7,13)+"% Total Damage Reduction\n+"+range(0,7,10)+"% Cooldown Recovery");
 }else if(info.code==D2RL::Items::MakeItemCode("cm1")&&info.qualityRecordId==CrownId){
  int roll=Roll(c,e->item,info,RollLayer);
  std::string amount=roll>=5&&roll<=10?std::to_string(roll):"5-10";
  text=SC2Items::GoldLines("Congratulations!\n"+amount+"% Total Damage Reduction");
 }else return;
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
