#pragma once
namespace Gallery {
struct GalleryToolbarNavigation {
    static constexpr unsigned Shoulders=256u|512u|0x10000u|0x20000u;
    unsigned session{};
    bool toolbar{},transition{},entered{},returned{},shoulderReturn{},takeFocus{},popupOpen{};
    float savedScroll{};
    void Update(unsigned serial,bool owns,bool canSwitch,bool r3,bool shoulder,bool back=false) {
        if(session!=serial){*this={};session=serial;}
        transition=entered=returned=shoulderReturn=false;
        if(!owns){returned=toolbar;transition=returned;toolbar=takeFocus=popupOpen=false;return;}
        if(!canSwitch)return;
        if(r3 || (toolbar && (shoulder || back))) {
            toolbar=!toolbar;transition=true;entered=toolbar;returned=!toolbar;
            shoulderReturn=returned && !r3 && !back && shoulder;takeFocus=entered;
        }
    }
    unsigned PhotoFrame(unsigned bits) const {return transition?(shoulderReturn?bits&Shoulders:0u):bits;}
    bool PhotosEnabled() const {return !toolbar && (!transition || shoulderReturn);}
};
}
