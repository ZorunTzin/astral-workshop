#pragma once
#include "core_compatibility.h"
// Exact Workshop combat build only. Its state-57 stacking hook forwards state
// 0x36 (the only Deposit query) unchanged. Validate the hook AND trampoline.
namespace WorkshopStateCompatibility {
inline bool Read(uintptr_t p,void* out,size_t n) noexcept {
 SIZE_T got=0;return p&&ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<const void*>(p),out,n,&got)&&got==n;
}
inline uintptr_t Jump(uintptr_t p) noexcept {
 unsigned char b[6]{};if(!Read(p,b,6))return 0;
 if(b[0]==0xe9){int32_t d;memcpy(&d,b+1,4);return p+5+d;}
 if(b[0]==0xff&&b[1]==0x25){int32_t d;uintptr_t target=0;memcpy(&d,b+2,4);return Read(p+6+d,&target,8)?target:0;}
 return 0;
}
inline bool MatchesRouting(uintptr_t base,uintptr_t m,const unsigned char* expected,size_t size) noexcept {
 if(!base||!m||size<15||size>128)return false;
 constexpr unsigned char body[]={0x48,0x83,0xec,0x28,0x83,0xfa,0x39,0x75,0x36,0x44,0x8b,0x05,0xa8,0x8f,0x47,0x00,0x65,0x48,0x8b,0x04,0x25,0x58,0x00,0x00,0x00,0x41,0xb9,0x28,0x00,0x00,0x00,0x4a,0x8b,0x04,0xc0,0x4d,0x8b,0x04,0x01,0x4d,0x85,0xc0,0x74,0x13,0x41,0x80,0x78,0x0c,0x00,0x74,0x0c,0x49,0x39,0x08,0x75,0x07,0x33,0xc0,0x48,0x83,0xc4,0x28,0xc3,0x48,0x8b,0x05,0xc2,0xcf,0x3b,0x00,0xff,0xd0,0x90,0x48,0x83,0xc4,0x28,0xc3};
 unsigned char actual[128]{};
 if(!Read(m+0x6ae40,actual,sizeof(body))||memcmp(actual,body,sizeof(body)))return false;
 const auto entry=base+0x3351b0;
 auto target=Jump(entry);if(target!=m+0x6ae40)target=Jump(target);
 if(target!=m+0x6ae40)return false;
 // MinHook replaces the first complete five-byte instruction. Everything
 // after it, and the copied instruction in its trampoline, must be stock.
 if(!Read(entry+5,actual,size-5)||memcmp(actual,expected+5,size-5))return false;
 uintptr_t trampoline=0;
 if(!Read(m+0x427e48,&trampoline,8)||!Read(trampoline,actual,5)||memcmp(actual,expected,5))return false;
 return Jump(trampoline+5)==entry+5;
}
inline bool Matches(uintptr_t base,const unsigned char* expected,size_t size) noexcept {
 auto module=GetModuleHandleW(L"d2rl-workshop-combat.dll");if(!module||size<15||size>128)return false;
 constexpr unsigned char hash[32]={0x80,0x9b,0x9a,0xc9,0x86,0xdd,0x82,0x8e,0x9d,0x0d,0x88,0xe1,0xb9,0x72,0x1d,0xad,0xa5,0xbb,0xef,0xeb,0x7b,0xa4,0xa2,0x89,0xae,0x5a,0x0a,0x9a,0xb7,0x2b,0x57,0x2a};
 static HMODULE verified=nullptr;
 if(module!=verified){if(!QolCore::VerifyFileHash(module,hash))return false;verified=module;}
 return MatchesRouting(base,reinterpret_cast<uintptr_t>(module),expected,size);
}


}
