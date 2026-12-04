#pragma once
#include "WorldModelProjection.h"
#include <cstdint>
#include <cstddef>
namespace Gallery {
struct WorldModelPixels {std::uint64_t changed{};std::optional<ModelCrop> bounds;};
// The capture was cleared to (.025,.025,.025). Inspect RGB only: inventory
// shaders may write alpha=0. Pitch is bytes, not width*4 (GPU staging alignment).
inline WorldModelPixels FindWorldModelPixels(const unsigned char* data,unsigned width,unsigned height,std::size_t pitch) {
    WorldModelPixels result;
    if(!data || !width || !height || pitch<std::size_t(width)*4)return result;
    unsigned x0=width,y0=height,x1=0,y1=0;
    for(unsigned y=0;y<height;++y)for(unsigned x=0;x<width;++x) {
        const auto* pixel=data+y*pitch+x*4;
        const bool background=pixel[0]<=9 && pixel[1]<=9 && pixel[2]<=9;
        if(background)continue;
        ++result.changed;x0=std::min(x0,x);y0=std::min(y0,y);x1=std::max(x1,x);y1=std::max(y1,y);
    }
    if(result.changed)result.bounds=ModelCrop{x0,y0,x1-x0+1,y1-y0+1};
    return result;
}
}
