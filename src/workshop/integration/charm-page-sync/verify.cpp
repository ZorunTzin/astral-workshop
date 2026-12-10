#include "page_identity.h"
#include <cassert>
#include <cstdio>
#include <cstring>
static constexpr PageSync::Identity known{0x4d,0xe1,0x43,0x9f,0x42,0x14,0x74,0x75,0x14,0x5c,0xfe,0x69,0x43,0x6a,0xa3,0x4e,0xc6,0x02,0xb1,0x67,0xa1,0x17,0x4d,0xe5,0x14,0xa3,0x44,0x73,0x29,0xfc,0x54,0xb9};
static unsigned calls;
static uint8_t registeredPage=7;
static bool __cdecl Resolve(const uint8_t* owner, uint8_t* page) {
    ++calls;
    if (std::memcmp(owner, known.data(), 32)) return false;
    *page=registeredPage;return true;
}
int main(int argc, char** argv) {
    assert(argc==2);FILE* file{};assert(!fopen_s(&file,argv[1],"rb"));
    uint8_t envelope[38]{};assert(fread(envelope,1,sizeof(envelope),file)==sizeof(envelope));fclose(file);
    PageSync::Identity owner{};assert(PageSync::ReadOwner(envelope,sizeof(envelope),owner));assert(owner==known);
    for(size_t n=0;n<sizeof(envelope);++n)assert(!PageSync::ReadOwner(envelope,n,owner));
    PageSync::ItemHeader header{603,9,0,0,{0,0,0},0x10,6,0,{0,0},0};
    auto expected=header;expected.page=7;
    assert(PageSync::Remap(1,0,envelope,sizeof(envelope),&header,Resolve));assert(!memcmp(&header,&expected,sizeof(header)));assert(calls==1);
    // Already resolved pages, failed native reads, save reads, non-stored items do not change.
    assert(!PageSync::Remap(1,0,envelope,sizeof(envelope),&header,Resolve));assert(calls==1);
    header.page=6;
    assert(!PageSync::Remap(0,0,envelope,sizeof(envelope),&header,Resolve));
    assert(!PageSync::Remap(1,1,envelope,sizeof(envelope),&header,Resolve));
    header.mode=4;assert(!PageSync::Remap(1,0,envelope,sizeof(envelope),&header,Resolve));header.mode=0;
    assert(calls==1);
    auto original=header;
    for(unsigned i=0;i<32;++i){uint8_t changed[38];memcpy(changed,envelope,38);changed[5+i]^=2;assert(!PageSync::Remap(1,0,changed,38,&header,Resolve));assert(!memcmp(&header,&original,sizeof(header)));}
    for(uint8_t p: {uint8_t(0),uint8_t(5),uint8_t(6),uint8_t(253),uint8_t(255)}){registeredPage=p;assert(!PageSync::Remap(1,0,envelope,38,&header,Resolve));assert(!memcmp(&header,&original,sizeof(header)));}
    for(uint8_t p: {uint8_t(7),uint8_t(19),uint8_t(252)}){registeredPage=p;header.page=6;assert(PageSync::Remap(1,0,envelope,38,&header,Resolve));assert(header.page==p);}
    for(unsigned position: {2u,4u,5u}){uint8_t changed[38];memcpy(changed,envelope,38);changed[position]=0;assert(!PageSync::ReadOwner(changed,38,owner));}
    puts("PASS: actual saved Queen owner; truncated/invalid envelopes; exact identity; registered page mapping; only header page changes; save/read-failure/cursor guards.");
}
