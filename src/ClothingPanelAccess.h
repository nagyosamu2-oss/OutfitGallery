#pragma once
#include <algorithm>
namespace Gallery {
// Hover opens after a short dwell. A grace interval bridges the gap between
// the toolbar label and the panel; clicking the checkbox pins it open.
struct ClothingPanelAccess {
    bool open{};float dwell{},grace{};
    void Reset(){*this={};}
    bool Update(bool pinned,bool trigger,bool insidePanel,bool allowed,float dt) {
        if(!allowed){Reset();return false;}
        dt=std::clamp(dt,0.f,.1f);
        dwell=trigger?dwell+dt:0;
        if(pinned || (trigger && dwell>=.2f))open=true;
        if(open && (pinned || trigger || insidePanel))grace=.4f;
        else if(open){grace=std::max(0.f,grace-dt);if(!grace)open=false;}
        return open;
    }
};
}
