#pragma once
#include <algorithm>
#include <cmath>
namespace Gallery {
struct PreviewStickOrbit {
    bool armed{};
    struct Result {float orbit,height;bool changed;};
    void Reset(){armed=false;}
    Result Update(bool enabled,float x,float y,float dt,float orbit,float height) {
        const Result unchanged{orbit,height,false};
        if(!enabled || !std::isfinite(x) || !std::isfinite(y)){Reset();return unchanged;}
        x=std::clamp(x,-1.f,1.f);y=std::clamp(y,-1.f,1.f);
        const float magnitude=std::hypot(x,y);
        if(magnitude<=.10f){armed=true;return unchanged;}
        if(!armed || !std::isfinite(dt) || dt<=0)return unchanged;
        const float scale=(std::min(magnitude,1.f)-.10f)/(.90f*magnitude);
        dt=std::min(dt,.05f);
        const float nextOrbit=std::remainder(orbit+x*scale*90.f*dt,360.f);
        const float nextHeight=std::clamp(height-y*scale*60.f*dt,-20.f,180.f);
        return {nextOrbit,nextHeight,nextOrbit!=orbit || nextHeight!=height};
    }
};
}
