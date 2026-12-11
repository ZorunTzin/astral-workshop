#define NOMINMAX
#include <windows.h>
#include <cassert>
#include <cstdio>
#include <cstring>
#include "bounds.h"
int main(){
 using namespace TrialBounds;
 auto* code=static_cast<unsigned char*>(VirtualAlloc(nullptr,0x1040000,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE));assert(code);
 // Executable harness preserves Windows x64 nonvolatile registers. Arguments:
 // RCX=index, RDX=count. It executes the exact native compare/branch and patch.
 const unsigned char prefix[]={0x57,0x55,0x48,0x81,0xec,0x20,0x04,0,0,0x48,0x89,0xe5,0x48,0x89,0x95,0xa8,0x03,0,0,0x48,0x89,0xcf};
 std::memcpy(code,prefix,sizeof(prefix));
 auto jump=[&](size_t source,size_t target){code[source]=0xe9;int32_t d=int32_t(target-source-5);std::memcpy(code+source+1,&d,4);};
 const unsigned char epilogue[]={0x48,0x81,0xc4,0x20,0x04,0,0,0x5d,0x5f,0xc3};std::memcpy(code+0x100,epilogue,sizeof(epilogue));
 for(auto start:{FirstRva,SecondRva}){
  DWORD old=0;assert(VirtualProtect(code,0x1040000,PAGE_READWRITE,&old));
  jump(sizeof(prefix),size_t(start));std::memcpy(code+start,start==FirstRva?FirstBytes:SecondBytes,48);auto patch=Jump(start+14);std::memcpy(code+start+14,patch.data(),patch.size());
  // Valid branch returns 1; skip branch returns 0. No out-of-bounds read.
  const unsigned char success[]={0xb8,1,0,0,0};std::memcpy(code+start+48,success,5);jump(size_t(start)+53,0x100);
  code[SkipRva]=0x31;code[SkipRva+1]=0xc0;jump(size_t(SkipRva)+2,0x100);
  assert(VirtualProtect(code,0x1040000,PAGE_EXECUTE_READ,&old));FlushInstructionCache(GetCurrentProcess(),code,0x1040000);
  auto run=reinterpret_cast<int(__fastcall*)(uint64_t,uint64_t)>(code);
  assert(run(0,1)==1&&run(515,516)==1&&run(0,0)==0&&run(516,516)==0&&run(534,516)==0&&run(UINT64_MAX,516)==0);
 }
 VirtualFree(code,0,MEM_RELEASE);puts("PASS exact x64 bounds branches: valid, empty, boundary, reported overflow and unsigned negative; existing skip continuation.");
}
