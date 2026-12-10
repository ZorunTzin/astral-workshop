#pragma once
#include <windows.h>
#include <cstring>
#include <cstdint>
namespace MercPageFilter {
// Filter foreign pages BEFORE FMMP validates its own charm type whitelist.
// Page 6 and all non-custom items retain the exact original path.
inline bool Apply(unsigned char* base) noexcept {
 constexpr unsigned char expected[]={0x48,0x8b,0x05,0xfb,0x3a,0x02,0};
 if(!base||memcmp(base+0x9046,expected,7)||memcmp(base+0x97dd,"\x33\xc0\xeb\x2c",4))return false;
 unsigned char* stub=nullptr;auto origin=reinterpret_cast<uintptr_t>(base)&~uintptr_t(0xffff);
 for(uintptr_t delta=0x10000;delta<0x70000000&&!stub;delta+=0x10000)
  stub=static_cast<unsigned char*>(VirtualAlloc(reinterpret_cast<void*>(origin+delta),4096,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE));
 if(!stub)return false;
 unsigned char code[]={
  0x41,0x83,0x7d,0x1c,0x09,0x75,0x16,
  0x41,0x83,0x7d,0x20,0x06,0x76,0x0f,
  0x41,0x81,0x7d,0x20,0xfd,0,0,0,0x73,0x05,
  0xe9,0,0,0,0,
  0x48,0x8b,0x05,0,0,0,0,
  0xe9,0,0,0,0};
 auto rel=[](unsigned char* at,const unsigned char* target,const unsigned char* next){int32_t d=static_cast<int32_t>(reinterpret_cast<intptr_t>(target)-reinterpret_cast<intptr_t>(next));memcpy(at,&d,4);};
 rel(code+25,base+0x97dd,stub+29);rel(code+32,base+0x2cb48,stub+36);rel(code+37,base+0x904d,stub+41);
 memcpy(stub,code,sizeof(code));DWORD old=0;
 if(!VirtualProtect(stub,4096,PAGE_EXECUTE_READ,&old)){VirtualFree(stub,0,MEM_RELEASE);return false;}
 FlushInstructionCache(GetCurrentProcess(),stub,sizeof(code));
 unsigned char jump[]={0xe9,0,0,0,0,0x90,0x90};rel(jump+1,stub,base+0x904b);
 if(!VirtualProtect(base+0x9046,7,PAGE_EXECUTE_READWRITE,&old)){VirtualFree(stub,0,MEM_RELEASE);return false;}
 memcpy(base+0x9046,jump,7);FlushInstructionCache(GetCurrentProcess(),base+0x9046,7);
 DWORD ignored;VirtualProtect(base+0x9046,7,old,&ignored);
 // Stub contains only native branch targets and must remain for the process lifetime.
 return true;
}
}
