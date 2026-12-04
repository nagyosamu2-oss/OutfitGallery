#pragma once
#include <array>
#include <algorithm>
namespace Gallery {
inline int MoveFirstUseSelection(int selected,int direction) {
    // Existing choices keep their IDs: upgrades 0, outfits only 1, skip 2.
    constexpr std::array order{3,4,2,0,1}; // English, Japanese, skip, answers
    auto found=std::find(order.begin(),order.end(),selected);
    int index=found==order.end()?3:static_cast<int>(found-order.begin());
    return order[(index+(direction<0?4:1))%5];
}
}
