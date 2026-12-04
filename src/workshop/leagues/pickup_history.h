#pragma once
#include <unordered_map>
// Session-local, conservative first-observation history. Never re-arm an ID
// after storage, manual handling or deposit, including native ID reuse.
class PickupHistory {
 struct Entry { unsigned code; bool eligible; };
 std::unordered_map<unsigned,Entry> entries;
 public:
 bool observe(unsigned id,unsigned code,bool ground) {
  auto it=entries.find(id);
  if(it!=entries.end()) {
   if(it->second.code!=code)it->second.eligible=false;
   return ground&&it->second.eligible;
  }
  if(entries.size()>=65536)return false; // Preserve ordinary pickups if saturated.
  entries.emplace(id,Entry{code,ground});return ground;
 }
 void finish(unsigned id) { auto it=entries.find(id);if(it!=entries.end())it->second.eligible=false; }
 void clear(){entries.clear();}
};
