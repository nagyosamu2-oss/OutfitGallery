#pragma once
#include <filesystem>
#include <array>
#include <algorithm>
#include <fstream>
#include <stdexcept>
namespace Gallery {
struct WeaponAssignmentLayout {
    int outfits{5},weapons{5};
    bool registeredFirst{};
    bool showNames{true};
    bool outfitPortrait{},weaponPortrait{};
    bool autoRelated{};
    static bool Valid(int value){return value>=2 && value<=8;}
};
inline WeaponAssignmentLayout ReadWeaponAssignmentLayout(const std::filesystem::path& path,bool* modesLoaded=nullptr) {
    if(modesLoaded)*modesLoaded=false;
    WeaponAssignmentLayout value;
    std::ifstream input(path);int outfits{},weapons{};
    // A missing, incomplete or invalid preference never affects registered sets.
    if(input>>outfits>>weapons && WeaponAssignmentLayout::Valid(outfits) && WeaponAssignmentLayout::Valid(weapons))
        value={outfits,weapons};
    else return value;
    int registeredFirst{};
    if(input>>registeredFirst && (registeredFirst==0 || registeredFirst==1))value.registeredFirst=registeredFirst!=0;
    int showNames{};
    if(input>>showNames && (showNames==0 || showNames==1))value.showNames=showNames!=0;
    int outfitPortrait{},weaponPortrait{};
    if(input>>outfitPortrait>>weaponPortrait && (outfitPortrait==0 || outfitPortrait==1) && (weaponPortrait==0 || weaponPortrait==1)) {
        value.outfitPortrait=outfitPortrait!=0;value.weaponPortrait=weaponPortrait!=0;
        if(modesLoaded)*modesLoaded=true;
    }
    int autoRelated{};
    if(input>>autoRelated && (autoRelated==0 || autoRelated==1))value.autoRelated=autoRelated!=0;
    return value;
}
inline void WriteWeaponAssignmentLayout(const std::filesystem::path& path,const WeaponAssignmentLayout& value) {
    if(!WeaponAssignmentLayout::Valid(value.outfits) || !WeaponAssignmentLayout::Valid(value.weapons))
        throw std::runtime_error("Invalid assignment columns");
    if(!path.parent_path().empty())std::filesystem::create_directories(path.parent_path());
    std::ofstream output(path);output.exceptions(std::ios::badbit|std::ios::failbit);
    output<<value.outfits<<' '<<value.weapons<<' '<<value.registeredFirst<<' '<<value.showNames<<' '<<value.outfitPortrait<<' '<<value.weaponPortrait<<' '<<value.autoRelated<<'\n';output.close();
}
}

namespace Gallery {
// Center the whole source image in a fixed cell; never crop or stretch it.
inline std::array<float,4> FitAssignmentPhoto(float width,float height,float aspect,bool bottomRight=false) {
    if(width<=0 || height<=0 || aspect<=0)return {0,0,0,0};
    const float w=std::min(width,height*aspect),h=w/aspect;
    return {(width-w)*(bottomRight?1.f:.5f),(height-h)*(bottomRight?1.f:.5f),w,h};
}
}
