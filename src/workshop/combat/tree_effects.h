#pragma once
// Only the new Astral stat channels opt into these modifiers.
namespace TreeEffects {
#include "tree_splash_bindings.h"
inline bool SplashSkill(int skill){for(auto& group:SplashSkills)for(int s:group)if(s==skill)return true;return false;}
inline bool Filter(void*,void* raw) noexcept {
 auto* p=static_cast<Pulse::Params*>(raw);if(!p||!Curses::Player(p->owner))return true;
 const int rank=std::clamp(TreeStats::Value(p->owner,TreeStats::SplashRadius),0,4);
 if(rank)for(auto& group:SplashSkills)if(p->skill==group[0]){p->skill=group[rank];break;}
 return true;
}
inline void Created(void*,void* raw,void* missile) noexcept {
 auto* p=static_cast<Pulse::Params*>(raw);
 if(!p||!missile||!Curses::Player(p->owner)||!SplashSkill(p->skill))return;
 const int bonus=TreeStats::Value(p->owner,TreeStats::Splash);if(!bonus)return;
 for(int stat:Amazon::DamageStats){if(stat==56||stat==59)continue;int n=Ramp::GetUnit(missile,stat,0);if(n>0)Ramp::SetUnit(missile,stat,TreeStats::Increase(n,bonus),0);}
}
// Trap damage is calculated at the skill/missile source, before resistance and
// dummy sampling. Do not multiply the final damage packet a second time.
inline void Incoming(void*,void*,void*,void*){}
inline Curses::EvalFn NativeEvaluate=nullptr;
inline int __fastcall Evaluate(unsigned char version,void* unit,int formula,int skill,int level){
 if(skill==TrapBonusSkill){
  void* owner=Curses::Player(unit)?unit:Curses::Monster(unit)&&Assassin::NativeSentry(static_cast<unsigned*>(unit)[1])&&Curses::MinionOwner?Curses::MinionOwner(unit):nullptr;
  return Curses::Player(owner)?TreeStats::Value(owner,TreeStats::Trap):0;
 }
 return NativeEvaluate(version,unit,formula,skill,level);
}
inline bool Install(const D2RL::PluginContext* context){
 const unsigned char guard[]={0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x6c,0x24,0x10,0x48,0x89,0x74,0x24,0x20};
 auto hook=D2RL::MakeInlineHook(CurseNative::EvalRva,guard,sizeof(guard),reinterpret_cast<void*>(Evaluate),reinterpret_cast<void**>(&NativeEvaluate));
 if(!context->api->installInlineHook(context,&hook))return false;
 context->LogInfo("Astral trap formula bridge enabled: native spell damage, tooltips and character sheet share saved trap bonus");return true;
}
}
