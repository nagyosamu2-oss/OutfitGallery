#pragma once
#include <limits>
namespace Gallery::WeaponPairPolicy {
enum class Decision {Reuse,CreatePair,Refuse};
constexpr Decision Decide(int owned,bool exactPair,bool allowed,bool ordinary,bool blocked) {
    if(owned<0 || owned>std::numeric_limits<int>::max()-2)return Decision::Refuse;
    if(exactPair && owned>=2)return Decision::Reuse;
    return allowed && ordinary && !blocked?Decision::CreatePair:Decision::Refuse;
}
constexpr bool CreationAllowed(bool player,bool ordinary,bool oneHanded,int owned,int expected) {
    return player && ordinary && oneHanded && expected>=0 && expected<std::numeric_limits<int>::max() && owned==expected;
}
}
