#pragma once
#include <array>
#include <algorithm>
#include <cstdint>
namespace DeathRecap {
constexpr unsigned Window=125,Types=9;
using Totals=std::array<std::int64_t,Types>;
struct Bucket {unsigned frame=~0u;Totals values{};};
struct History {
 std::array<Bucket,Window> buckets{};std::uint64_t recorded=0;
 void add(unsigned now,std::int64_t loss,const Totals& weights){
  if(loss<=0)return;auto& b=buckets[now%Window];if(b.frame!=now)b={now,{}};
  std::int64_t sum=0;for(auto x:weights)sum+=std::max<std::int64_t>(0,x);
  if(!sum){b.values[8]+=loss;recorded+=loss;return;}
  std::int64_t left=loss;int last=-1;
  for(unsigned i=0;i<Types;++i)if(weights[i]>0){auto n=loss*weights[i]/sum;b.values[i]+=n;left-=n;last=int(i);}
  b.values[last]+=left;recorded+=loss;
 }
 Totals total(unsigned now)const{Totals out{};for(const auto& b:buckets)if(b.frame<=now&&now-b.frame<Window)for(unsigned i=0;i<Types;++i)out[i]+=b.values[i];return out;}
};
inline bool HintEligible(int level,bool sigil){return level>=1&&level<=5&&!sigil;}
}
