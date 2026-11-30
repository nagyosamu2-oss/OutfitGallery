#pragma once
#include <cstdint>
#include <random>
namespace Gallery::RandomTryOn {
// Existing standard head-registration slots: head, hair, long hair, circlet.
constexpr std::uint32_t headEquipmentSlots=0x1803u;
constexpr bool KeepHeadEquipment(std::uint32_t slots,bool includeHead) {
    return includeHead || !(slots&headEquipmentSlots) || (slots&4u); // preserve integrated body pieces
}
template<class RNG> bool IncludeHeadEquipment(bool randomHead,RNG& rng) {
    return !randomHead || std::bernoulli_distribution(.5)(rng);
}
}
