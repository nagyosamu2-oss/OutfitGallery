#pragma once
#include <algorithm>
#include <cstddef>
#include <optional>
namespace Gallery {
inline constexpr int ModelColumnMinimum=3,ModelColumnMaximum=8;
// Navigation stays within the list; Cancel returns to the upper controls.
// Horizontal edges never wrap; the incomplete final row clamps to real items.
inline std::optional<std::size_t> MoveClothingModelCursor(std::size_t index,std::size_t count,int columns,int dx,int dy) {
    if(!count)return {};
    const auto width=static_cast<std::size_t>(std::clamp(columns,ModelColumnMinimum,ModelColumnMaximum));
    index=std::min(index,count-1);
    if(dy<0)return index<width?index:index-width;
    if(dy>0)return index+width<count?index+width:((index/width)==((count-1)/width)?index:count-1);
    if(dx<0)return index%width?index-1:index;
    if(dx>0)return index%width+1<width && index+1<count?index+1:index;
    return index;
}
}
