#include "workshop_state_compatibility.h"
#include "materials_signatures.h"
#include <vector>
#include <cstdio>
#include <cstdlib>
void require(bool v){if(!v){puts("FAILED");exit(1);}}
int main(){
 std::vector<unsigned char> data(0x900000);auto b=reinterpret_cast<uintptr_t>(data.data());auto m=b+0x400000;
 constexpr unsigned char body[]={0x48,0x83,0xec,0x28,0x83,0xfa,0x39,0x75,0x36,0x44,0x8b,0x05,0x58,0x45,0x37,0x00,0x65,0x48,0x8b,0x04,0x25,0x58,0x00,0x00,0x00,0x41,0xb9,0x28,0x00,0x00,0x00,0x4a,0x8b,0x04,0xc0,0x4d,0x8b,0x04,0x01,0x4d,0x85,0xc0,0x74,0x13,0x41,0x80,0x78,0x0c,0x00,0x74,0x0c,0x49,0x39,0x08,0x75,0x07,0x33,0xc0,0x48,0x83,0xc4,0x28,0xc3,0x48,0x8b,0x05,0x12,0x9a,0x2b,0x00,0xff,0xd0,0x90,0x48,0x83,0xc4,0x28,0xc3};memcpy(reinterpret_cast<void*>(m+0x50980),body,sizeof(body));
 auto entry=b+0x3351b0;auto trampoline=b+0x800000;auto relay=b+0x810000;
 auto &expected=QolMaterials::Signatures::HasUnitState;
 memcpy(reinterpret_cast<void*>(entry),expected,sizeof(expected));
 auto rel=[](uintptr_t a,uintptr_t t){*reinterpret_cast<unsigned char*>(a)=0xe9;int32_t d=static_cast<int32_t>(t-a-5);memcpy(reinterpret_cast<void*>(a+1),&d,4);};
 auto abs=[](uintptr_t a,uintptr_t t){unsigned char code[]={0xff,0x25,0,0,0,0};memcpy(reinterpret_cast<void*>(a),code,6);memcpy(reinterpret_cast<void*>(a+6),&t,8);};
 rel(entry,relay);abs(relay,m+0x50980);memcpy(reinterpret_cast<void*>(trampoline),expected,5);abs(trampoline+5,entry+5);memcpy(reinterpret_cast<void*>(m+0x30a3d8),&trampoline,8);
 auto check=[&](){return WorkshopStateCompatibility::MatchesRouting(b,m,expected,sizeof(expected));};
 require(check());
 *reinterpret_cast<unsigned char*>(entry+6)^=1;require(!check());*reinterpret_cast<unsigned char*>(entry+6)^=1;
 *reinterpret_cast<unsigned char*>(m+0x50984)^=1;require(!check());*reinterpret_cast<unsigned char*>(m+0x50984)^=1;
 abs(relay,m+0x50981);require(!check());abs(relay,m+0x50980);
 *reinterpret_cast<unsigned char*>(trampoline)^=1;require(!check());*reinterpret_cast<unsigned char*>(trampoline)^=1;
 abs(trampoline+5,entry+6);require(!check());abs(trampoline+5,entry+5);
 require(check());require(!WorkshopStateCompatibility::MatchesRouting(1,m,expected,sizeof(expected)));
 puts("Workshop hook: valid chain accepted; altered body, continuation, trampoline and destination rejected.");
}
