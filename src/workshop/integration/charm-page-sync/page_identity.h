#pragma once
#include <array>
#include <cstddef>
#include <cstdint>

namespace PageSync {
using Identity = std::array<uint8_t, 32>;
// Extended-v6 envelope: flags32, version8, hasOwner1, ownerHash256 (LSB first).
// Only the bounded owner envelope is read here; Core validates the item itself.
inline bool ReadOwner(const uint8_t* data, size_t size, Identity& owner) noexcept {
    if (!data || size < 38 || !(data[2] & 8) || data[4] != 6 || !(data[5] & 1)) return false;
    for (size_t i = 0; i < owner.size(); ++i)
        owner[i] = static_cast<uint8_t>((data[5 + i] >> 1) | (data[6 + i] << 7));
    return true;
}
// Layout verified in the unpacked 3.4.95032 ReadItemHeader implementation.
struct ItemHeader {
    int32_t classId;
    uint16_t x, y;
    uint8_t mode, padding[3];
    uint32_t flags;
    uint8_t page, bodyLocation, padding2[2];
    int32_t socketCount;
};
static_assert(sizeof(ItemHeader) == 24);
static_assert(offsetof(ItemHeader, page) == 0x10);
using ResolvePage = bool(__cdecl*)(const uint8_t*, uint8_t*);
inline bool Remap(int result, int checkHeader, const uint8_t* data, size_t size,
                  ItemHeader* header, ResolvePage resolve) noexcept {
    if (result != 1 || checkHeader || !header || header->mode != 0 || header->page != 6 || !resolve) return false;
    Identity owner{};
    uint8_t page = 0;
    if (!ReadOwner(data, size, owner) || !resolve(owner.data(), &page) || page < 6 || page >= 253 || page == header->page) return false;
    header->page = page;
    return true;
}
}
