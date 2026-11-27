#pragma once
namespace Gallery::AmmunitionPolicy {
constexpr int targetStock=20;
constexpr bool Compatible(bool bow,bool crossbow,bool bolt) {
    return (bow && !bolt) || (crossbow && bolt);
}
constexpr int TopUp(bool enabled,bool compatible,bool ordinary,int owned) {
    return enabled && compatible && ordinary && owned>=0 && owned<targetStock?targetStock-owned:0;
}
}
