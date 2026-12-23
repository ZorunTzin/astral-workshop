#pragma once
// Only the new Astral stat channels opt into these modifiers.
namespace TreeEffects {
#include "tree_splash_bindings.h"
inline bool SplashSkill(int skill){for(auto& group:SplashSkills)for(int s:group)if(s==skill)return true;return false;}
// Item proc layers encode skill ID in the upper bits and skill level in six bits.
constexpr int CharmStats[]={363,379,380,381,383};
constexpr int CharmDamage[]={50,50,75,100,100};
inline int CharmPercent(void* unit){
 int result=0;if(!unit||!Ramp::GetUnit)return 0;
 for(int i=0;i<5;++i)if(Ramp::GetUnit(unit,CharmStats[i],((430+i)<<6)|1)>0)result=std::max(result,CharmDamage[i]);
 return result;
}
inline int TotalPercent(void* unit){return CharmPercent(unit)+TreeStats::Value(unit,TreeStats::Splash);}
inline int RadiusHalfYards(void* unit){return TotalPercent(unit)>0?int(ParagonBridge::Radius(8+TreeStats::Value(unit,TreeStats::SplashRadius),unit)):0;}
inline bool Filter(void*,void*) noexcept {return true;}
inline void Created(void*,void* raw,void* missile) noexcept {
 auto* p=static_cast<Pulse::Params*>(raw);
 if(!p||!missile||!Curses::Player(p->owner)||!SplashSkill(p->skill))return;
 int base=0;for(int i=0;i<5;++i)for(int s:SplashSkills[i])if(p->skill==s)base=CharmDamage[i];
 if(!base)return;
 // Convert the native 50/75/100% payload to additive percentage points.
 // With no charm, the private trigger starts from 50% and scales down/up to Tree.
 const int total=(CharmPercent(p->owner)>0?base:0)+TreeStats::Value(p->owner,TreeStats::Splash);
 for(int stat:Amazon::DamageStats){if(stat==56||stat==59)continue;int n=Ramp::GetUnit(missile,stat,0);if(n>0)Ramp::SetUnit(missile,stat,int(std::min<std::int64_t>(0x1fffffff,std::int64_t(n)*total*(100+ParagonBridge::Bonus(p->owner,18))/(100LL*base))),0);}
}
inline bool StandaloneHit(void* attacker,void* packet){
 if(Curses::ProcDepth||!Curses::Player(attacker)||!packet||Amazon::CurrentHitMissile)return false;
 unsigned short flags=0;std::memcpy(&flags,static_cast<unsigned char*>(packet)+4,2);
 return (flags&1)&&!(flags&0x4020)&&!(Barbarian::ReadDamage(packet,0)&2)&&Barbarian::ReadDamage(packet,0x134)>0&&CharmPercent(attacker)==0&&TreeStats::Value(attacker,TreeStats::Splash)>0;
}
inline void Hit(void*,void* attacker,void* defender,void* packet){
 if(!Curses::Cast||!Curses::Monster(defender)||!StandaloneHit(attacker,packet))return;
 ++Curses::ProcDepth;Curses::Cast(attacker,430,1,defender,0);--Curses::ProcDepth;
}
// Trap damage is calculated at the skill/missile source, before resistance and
// dummy sampling. Do not multiply the final damage packet a second time.
inline void Incoming(void*,void*,void*,void*){}
inline Curses::EvalFn NativeEvaluate=nullptr;
inline int __fastcall Evaluate(unsigned char version,void* unit,int formula,int skill,int level){
 // Hidden clc4 rows are zero unless this player has selected that F9 node.
 if(unsigned(skill)-Evolved::firstFormula<std::size(Evolved::formulaOwners)){
  const unsigned sid=Evolved::formulaOwners[unsigned(skill)-Evolved::firstFormula];
  if(!Curses::Player(unit))return Assassin::SentryStats::Read(unit,sid);
  return Evolved::enabled(unit,sid)?1:0;
 }
 if(skill==SplashRadiusSkill)return Curses::Player(unit)?int(ParagonBridge::Radius(8+TreeStats::Value(unit,TreeStats::SplashRadius),unit))-8:0;
 if(skill==TrapBonusSkill){
  return Curses::Player(unit)?TreeStats::Value(unit,TreeStats::Trap):Assassin::SentryStats::Read(unit);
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
