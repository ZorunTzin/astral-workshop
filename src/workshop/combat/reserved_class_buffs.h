#pragma once
namespace ReservedClassBuffs {
inline bool Handles(int s){switch(s){case 40:case 46:case 50:case 52:case 57:case 58:case 60:case 68:case 117:case 138:case 149:case 155:case 235:case 249:case 250:return true;default:return false;}}
inline bool ColdArmor(int s){return s==40||s==50||s==60;}
inline int Pulse(void* g,void* u,unsigned i,int level){
 using namespace AuraBuffs;const auto& d=Definitions[i];if(!Handles(d.skill))return -1;
 auto player=Track(g,u);if(!player)return 0;bool first=player->next[i]==0;
 if(first&&ColdArmor(d.skill))for(unsigned k=0;k<Count;++k)if(k!=i&&ColdArmor(Definitions[k].skill)&&player->costs[k])Disable(g,u,*player,k);
 void* list=Ramp::OriginalList(u,d.state);
 if(!first&&(d.skill==68||d.skill==235)&&!list){Disable(g,u,*player,i);SyncReservation(g,u,*player);return 1;}
 // Renew the state without refilling absorption shields or restarting native events.
 if(!first&&list&&d.function!=68){int until=int(Ramp::Frame(g)+75);Ramp::SetExpiry(list,until);Ramp::Schedule(g,u,12,until,0,0,0);return 1;}
 auto old=d.skill==52?Assassin::GetTarget(g,u):nullptr;
 if(d.skill==52)Assassin::SetTarget(u,u);
 int result=(d.function==18?OriginalBuff:Native[i])(g,u,d.skill,level);
 if(d.skill==52)Assassin::SetTarget(u,old);
 if(result)if(auto active=Ramp::OriginalList(u,d.state)){int until=int(Ramp::Frame(g)+75);Ramp::SetExpiry(active,until);Ramp::Schedule(g,u,12,until,0,0,0);}
 if(first&&ColdArmor(d.skill))SyncReservation(g,u,*player);
 return result;
}
}
