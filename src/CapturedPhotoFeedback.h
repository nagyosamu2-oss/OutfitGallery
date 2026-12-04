#pragma once
#include "GalleryLayout.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace Gallery {
struct CapturedPhotoFeedbackTimer {
    unsigned session{};std::uint64_t started{};bool shown{};
    static constexpr std::uint64_t duration=2500,fade=300;
    void Show(unsigned serial,std::uint64_t now){session=serial;started=now;shown=true;}
    void Reset(){shown=false;}
    bool Visible(unsigned serial,std::uint64_t now)const{return shown && session==serial && now>=started && now-started<duration;}
    float Alpha(std::uint64_t now)const {
        if(!Visible(session,now))return 0;
        return std::min(1.f,float(duration-(now-started))/float(fade));
    }
};
struct CapturedPhotoFeedbackRect {float x{},y{},width{},height{},uvLeft{},uvRight{1};};
inline CapturedPhotoFeedbackRect FitCapturedPhotoFeedback(float screenWidth,float screenHeight,int columns,bool portrait,float scale=1.f) {
    if(!(screenWidth>0) || !(screenHeight>0) || !std::isfinite(screenWidth) || !std::isfinite(screenHeight))return {};
    // Match the gallery card's current aspect and central portrait crop.
    const auto thumbnail=MakeThumbnailLayout(screenWidth*.50f,screenWidth,screenHeight,columns,portrait,scale);
    const float aspect=thumbnail.width/thumbnail.height;
    const float width=std::min(screenWidth*.21f,screenHeight*.36f*aspect),height=width/aspect;
    return {screenWidth*.40f-width*.5f,screenHeight*.19f,width,height,thumbnail.uvLeft,thumbnail.uvRight};
}
}
