#include "pickup_history.h"
#include <cassert>
#include <cstdio>
int main(){
 PickupHistory h;
 assert(h.observe(1,100,true));assert(h.observe(1,100,true));
 assert(!h.observe(1,100,false)); // Retry remains eligible after ordinary pickup.
 h.finish(1);assert(!h.observe(1,100,true)); // Withdraw and re-drop.
 assert(!h.observe(2,100,false));assert(!h.observe(2,100,true)); // Inventory-born.
 assert(h.observe(3,100,true));h.finish(3);assert(!h.observe(3,100,true)); // Manual cursor/stash.
 assert(h.observe(4,100,true));assert(!h.observe(4,200,true)); // Reused ID.
 assert(!h.observe(4,100,true));
 h.clear();assert(h.observe(1,100,true));
 for(unsigned i=2;i<=65536;++i)h.observe(i,100,false);
 assert(!h.observe(65537,100,true));
 std::puts("PASS: pickup history, withdrawals, re-drops, manual handling, ID reuse, session reset and saturation");
}
