#pragma once
#include <cstdint>
namespace Gallery {
// The editor snapshots appearance only. Slotless functional equipment stays
// actually equipped and must not enter the visual replay completeness check.
constexpr bool ClothingEditOpeningVisualMask(std::uint32_t slots) {
    return slots!=0 && (slots&(1u<<9))==0;
}
}
