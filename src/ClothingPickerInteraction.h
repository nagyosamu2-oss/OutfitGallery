#pragma once
#include <algorithm>
namespace Gallery {
struct ClothingPickerBounds {
    float left{},top{},right{},bottom{};
    bool Contains(float x,float y) const {return x>=left && x<right && y>=top && y<bottom;}
};
// The toolbar opening click starts outside the photo region. Arm only after
// entering it; a parked mouse must not dismiss a controller-operated picker.
struct ClothingPickerMouseExit {
    bool entered{},tracking{};float x{},y{},outsideAge{};int outsideSide{};
    void Reset(){*this={};}
    bool UpdateVertical(bool active,bool opening,const ClothingPickerBounds& photos,float mouseX,float mouseY,bool padInput=false,bool previewOrDrag=false,float dt=0.f) {
        if(!active){Reset();return false;}
        const bool moved=tracking && (x!=mouseX || y!=mouseY);
        x=mouseX;y=mouseY;tracking=true;
        const auto cancel=[&]{outsideAge=0;outsideSide=0;};
        if(opening || padInput){entered=false;cancel();return false;}
        if(photos.Contains(mouseX,mouseY)){entered=true;cancel();return false;}
        const bool vertical=mouseX>=photos.left && mouseX<photos.right && (mouseY<photos.top || mouseY>=photos.bottom);
        if(!entered || !vertical || previewOrDrag){cancel();return false;}
        // Start on a deliberate crossing, then keep timing even if stationary.
        // Returning inside, moving sideways/into preview, or using the pad cancels.
        const int side=mouseY<photos.top?-1:1;
        if(side!=outsideSide){cancel();if(!moved)return false;outsideSide=side;}
        outsideAge=std::min(.3f,outsideAge+std::clamp(dt,0.f,.1f));
        if(outsideAge<.3f)return false;
        entered=false;cancel();return true;
    }
    bool Update(bool active,bool opening,bool inside,float mouseX,float mouseY,bool padInput=false) {
        if(!active){Reset();return false;}
        const bool moved=tracking && (x!=mouseX || y!=mouseY);
        x=mouseX;y=mouseY;tracking=true;
        if(opening || padInput){entered=false;return false;}
        if(inside)entered=true;
        else if(entered && moved){entered=false;return true;}
        return false;
    }
};
}
