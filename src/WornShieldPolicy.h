#pragma once
#include <span>
namespace Gallery::WornShieldPolicy {
// No item name, author, plugin or FormID list is used. The caller supplies all
// worn native shields, including ones which do not meet the fallback criteria.
struct Candidate {
    bool missingEquipType{},shieldOnlySlot{},shieldKeyword{},stableForm{},exactWornInstance{};
};
constexpr bool Eligible(const Candidate& shield) {
    return shield.missingEquipType && shield.shieldOnlySlot && shield.shieldKeyword && shield.stableForm;
}
inline bool CanSupplement(bool nativeLeft,bool rightBlocksLeft,std::span<const Candidate> worn) {
    if(nativeLeft || rightBlocksLeft || worn.size()!=1)return false;
    return Eligible(worn.front()) && worn.front().exactWornInstance;
}
}
