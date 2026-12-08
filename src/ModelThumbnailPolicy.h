#pragma once
#include <cstdint>
#include <cstddef>
#include <optional>
#include <span>
#include <vector>
#include "WorldModelThumbnailTypes.h"
namespace Gallery {
inline constexpr std::size_t ModelThumbnailLimit=1024,ModelThumbnailBytes=256*1024*1024,ModelThumbnailSingleBytes=8*1024*1024;
inline constexpr std::size_t ModelThumbnailPrefetchLimit=32;
inline constexpr std::uint64_t ModelThumbnailTimeoutMs=2000;
inline constexpr std::uint64_t ModelThumbnailFirstPassMs=250;

// Nearby rows only: never queue the entire catalogue. Closest rows first,
// alternating below/above so scrolling either way has a warm landing area.
inline std::vector<std::size_t> ModelThumbnailNearRows(std::size_t count,std::size_t first,std::size_t last,int columns) {
    std::vector<std::size_t> result;
    if(!count || first>last || last>=count || columns<3 || columns>8)return result;
    const auto width=static_cast<std::size_t>(columns),top=first/width,bottom=last/width,end=(count-1)/width;
    const auto append=[&](std::size_t row){for(auto n=row*width;n<count && n<(row+1)*width;++n)result.push_back(n);};
    for(std::size_t distance=1;distance<=2;++distance) {
        if(distance<=end-bottom)append(bottom+distance);
        if(distance<=top)append(top-distance);
    }
    return result;
}
enum class ModelThumbnailWait {Wait,Defer,Skip};
enum class ModelThumbnailPhase {Fresh,Retry,Done};
inline std::optional<std::size_t> NextModelThumbnail(std::span<const ModelThumbnailPhase> phases) {
    for(const auto pass:{ModelThumbnailPhase::Fresh,ModelThumbnailPhase::Retry})
        for(std::size_t i=0;i<phases.size();++i)if(phases[i]==pass)return i;
    return {};
}
constexpr bool ModelThumbnailOutsideReady(unsigned samples,std::uint64_t now,std::uint64_t started) {
    return samples>=2 && now>=started && now-started>=100;
}

constexpr ModelThumbnailWait ModelThumbnailNext(bool retry,std::uint64_t now,std::uint64_t started,ModelThumbnailOutcome outcome) {
    if(outcome!=ModelThumbnailOutcome::Pending)return ModelThumbnailWait::Skip;
    if(now<started)return ModelThumbnailWait::Wait;
    if(now-started>=(retry?ModelThumbnailTimeoutMs:ModelThumbnailFirstPassMs))return retry?ModelThumbnailWait::Skip:ModelThumbnailWait::Defer;
    return ModelThumbnailWait::Wait;
}

constexpr bool ModelThumbnailExpired(std::uint64_t now,std::uint64_t started){return now>=started && now-started>=ModelThumbnailTimeoutMs;}
constexpr bool ModelThumbnailBudget(std::size_t current,std::size_t next){return next<=ModelThumbnailSingleBytes && current<=ModelThumbnailBytes && next<=ModelThumbnailBytes-current;}
constexpr bool ClothingPanelHoverZone(bool enabled,bool alreadyOpen,float x,float y,float left,float top,float right,float bottom,float strip) {
    return x>=(enabled || alreadyOpen?left:right-strip) && x<right && y>=top && y<bottom;
}
}
