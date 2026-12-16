#pragma once
// The five Class values in hireling.txt, including both Act V variants.
inline constexpr bool MercenaryClass(unsigned cls) noexcept {
 return cls==271||cls==338||cls==359||cls==560||cls==561;
}
