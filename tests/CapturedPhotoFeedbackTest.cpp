#include <utility>
#include "CapturedPhotoFeedback.h"
#include <cassert>
#include <limits>
using namespace Gallery;
int main() {
    CapturedPhotoFeedbackTimer timer;
    assert(!timer.Visible(1,0));timer.Show(1,100);
    assert(timer.Visible(1,100) && timer.Alpha(100)==1);
    assert(timer.Visible(1,2299) && timer.Alpha(2299)==1);
    assert(timer.Alpha(2450)==.5f && !timer.Visible(1,2600));
    assert(!timer.Visible(2,200) && !timer.Visible(1,99));
    timer.Show(1,2000);assert(timer.Visible(1,4499) && !timer.Visible(1,4500));
    timer.Reset();assert(!timer.Visible(1,2000) && timer.Alpha(2000)==0);
    for(auto size:{std::pair{1280.f,720.f},std::pair{2560.f,1440.f},std::pair{3440.f,1440.f}})for(int columns:{2,4,6})for(bool portrait:{false,true}) {
        auto p=FitCapturedPhotoFeedback(size.first,size.second,columns,portrait);
        const auto card=MakeThumbnailLayout(size.first*.50f,size.first,size.second,columns,portrait);
        assert(p.width>0 && p.height>0 && std::abs(p.width/p.height-card.width/card.height)<.0001f);
        assert(p.uvLeft==card.uvLeft && p.uvRight==card.uvRight);
        assert(p.x>size.first*.28f && p.x+p.width<size.first*.515f);
        assert(p.y>=size.second*.18f && p.y+p.height<=size.second*.56f);
        if(!portrait)assert(p.uvLeft==0 && p.uvRight==1);
        else assert(p.uvLeft>0 && p.uvRight<1);
    }
    auto normal=FitCapturedPhotoFeedback(2560,1440,4,false),portrait=FitCapturedPhotoFeedback(2560,1440,4,true);
    assert(portrait.width<normal.width && std::abs(portrait.height-normal.height)<.001f);
    assert(FitCapturedPhotoFeedback(0,720,4,false).width==0);
}
