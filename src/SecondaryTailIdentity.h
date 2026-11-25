#pragma once
#include <cstdint>
namespace Gallery {
// A combined armor may declare only its primary slot while its modeled addon
// also occupies tail40. Retain ONLY the engine-created secondary ARMA marker,
// never a real worn item, unrelated model, or primary tail armor identity.
constexpr bool PreserveSecondaryTailIdentity(unsigned slot,std::uint32_t scope,
    bool realItem,bool marker,bool modeled,unsigned owners,std::uint32_t ownerSlots,
    bool sharedPrimary) {
    return slot==10 && (scope&(1u<<10)) && !realItem && marker && modeled &&
        owners==1 && ownerSlots && !(ownerSlots&(1u<<10)) &&
        (ownerSlots&scope) && sharedPrimary;
}
}
