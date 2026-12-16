#pragma once
namespace SC2Items {
#include "sc2_bindings.h"
// Only Primal Ascension's on-kill summon is ignored. Both kinds share
// ownership, the native pet cap, damage protection and the 30 s lifetime.
constexpr int PrimalZerglingClass=1866;
inline bool ZerglingPet(void* u){
 if(!Curses::Monster(u))return false;
 const int cls=static_cast<int*>(u)[1];
 return cls==ZerglingClass||cls==PrimalZerglingClass;
}
inline bool EnemyCanTargetPet(void* game,void* u){
 return Curses::Monster(u)&&static_cast<int*>(u)[1]!=PrimalZerglingClass&&Curses::Player(Curses::SkeletonOwner(game,u));
}
}
