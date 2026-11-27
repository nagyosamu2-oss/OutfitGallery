#pragma once
#include <nlohmann/json.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <set>
#include <string>
#include <vector>
#include <stdexcept>
#include "HoldButton.h"
namespace Gallery {
struct WeaponLauncherSettings {
    unsigned key{},modifiers{},pad{};float hold{.8f};
    bool portrait{},closeAfter{true};int columns{4};float opacity{.75f};
    int catalogColumns{5};bool optionsOpen{true},showWeaponNames{true},addMissing{true},replenishAmmo{};
    std::array<float,4> rect{.60f,.15f,.38f,.60f};
    std::vector<std::string> photos;
};
inline bool LauncherPhotoValid(const std::string& photo) {
    return !photo.empty() && photo.size()<=240 && photo!="." && photo!=".." &&
        photo.find_first_of("/\\:")==std::string::npos && photo.find('\0')==std::string::npos;
}
inline bool LauncherPadValid(unsigned pad) {
    for(unsigned value:{0u,1u,2u,4u,8u,9u,10u,16u,32u,64u,128u,256u,512u,4096u,8192u,16384u,32768u})if(pad==value)return true;
    return false;
}
inline void ValidateLauncherSettings(const WeaponLauncherSettings& s) {
    if(s.key>255 || s.key==1 || s.key==28 || s.key==200 || s.key==208 || s.key==203 || s.key==205 || s.modifiers>7 || !LauncherPadValid(s.pad) ||
       !std::isfinite(s.hold) || s.hold<0.f || s.hold>3.f || s.columns<2 || s.columns>8 ||
       !std::isfinite(s.opacity) || s.opacity<0 || s.opacity>1 || s.photos.size()>128 || s.catalogColumns<2 || s.catalogColumns>10)
        throw std::runtime_error("Invalid weapon launcher settings");
    for(float v:s.rect)if(!std::isfinite(v))throw std::runtime_error("Invalid launcher position");
    if(s.rect[0]<0 || s.rect[1]<0 || s.rect[0]>.95f || s.rect[1]>.95f ||
       s.rect[2]<.15f || s.rect[3]<.15f || s.rect[2]>1 || s.rect[3]>1)
        throw std::runtime_error("Invalid launcher size");
    std::set<std::string> seen;
    for(const auto& photo:s.photos)if(!LauncherPhotoValid(photo) || !seen.insert(photo).second)
        throw std::runtime_error("Invalid launcher photo");
}
inline std::string EncodeLauncherSettings(const WeaponLauncherSettings& s) {
    ValidateLauncherSettings(s);
    return nlohmann::json{{"schema",1},{"key",s.key},{"modifiers",s.modifiers},{"pad",s.pad},{"hold",s.hold},
        {"portrait",s.portrait},{"closeAfter",s.closeAfter},{"columns",s.columns},{"opacity",s.opacity},
        {"rect",s.rect},{"photos",s.photos},{"catalogColumns",s.catalogColumns},{"optionsOpen",s.optionsOpen},{"showWeaponNames",s.showWeaponNames},{"addMissing",s.addMissing},{"replenishAmmo",s.replenishAmmo}}.dump(2);
}
inline WeaponLauncherSettings DecodeLauncherSettings(const std::string& bytes) {
    if(bytes.size()>65536)throw std::runtime_error("Launcher settings too large");
    const auto j=nlohmann::json::parse(bytes);if(j.at("schema")!=1)throw std::runtime_error("Unsupported launcher settings");
    WeaponLauncherSettings s;
    const auto number=[&](const char* name,unsigned max){const auto& v=j.at(name);
        if((!v.is_number_unsigned() && !v.is_number_integer()) || v.get<std::int64_t>()<0 || v.get<std::uint64_t>()>max)
            throw std::runtime_error("Invalid launcher key");return v.get<unsigned>();};
    s.key=number("key",255);s.modifiers=number("modifiers",7);s.pad=number("pad",65535);
    s.hold=j.at("hold").get<float>();s.portrait=j.at("portrait").get<bool>();s.closeAfter=j.at("closeAfter").get<bool>();
    if(!j.at("columns").is_number_integer())throw std::runtime_error("Invalid launcher columns");
    s.columns=static_cast<int>(number("columns",8));s.opacity=j.at("opacity").get<float>();s.rect=j.at("rect").get<std::array<float,4>>();
    if(j.contains("catalogColumns"))s.catalogColumns=static_cast<int>(number("catalogColumns",10));
    if(j.contains("optionsOpen"))s.optionsOpen=j.at("optionsOpen").get<bool>();
    if(j.contains("showWeaponNames"))s.showWeaponNames=j.at("showWeaponNames").get<bool>();
    if(j.contains("addMissing"))s.addMissing=j.at("addMissing").get<bool>();
    if(j.contains("replenishAmmo"))s.replenishAmmo=j.at("replenishAmmo").get<bool>();
    s.photos=j.at("photos").get<std::vector<std::string>>();ValidateLauncherSettings(s);return s;
}
// A launcher-bound A/B/direction can still serve as a short-tap UI action.
// Its hold gesture is reserved for opening/closing; opening-release is blocked
// separately so the newly opened window never confirms/cancels itself.
struct LauncherPadGesture {
    enum class Event {None,Toggle,Tap};HoldButton hold;
    Event Update(bool down,bool pressed,float duration,float threshold,bool open) {
        const bool tap=!pressed && open && hold.armed && !hold.fired;
        if(hold.Update(down,pressed,duration,threshold))return Event::Toggle;
        return tap?Event::Tap:Event::None;
    }
};
inline bool LauncherConsumePad(bool open,LauncherPadGesture::Event event) {
    return open || event==LauncherPadGesture::Event::Toggle;
}
// Mouse events must reach the framework's TranslateInputEvent before its
// input-blocking window removes them from the game's input queue.
inline bool LauncherConsumesOpenInput(bool mouse){return !mouse;}
inline bool LauncherInsert(WeaponLauncherSettings& s,const std::string& photo,const std::string& before={}) {
    if(!LauncherPhotoValid(photo) || photo==before)return false;
    auto next=s.photos;std::erase(next,photo);
    if(next.size()>=128)return false;
    const auto at=before.empty()?next.end():std::find(next.begin(),next.end(),before);
    next.insert(at,photo);if(next==s.photos)return false;s.photos=std::move(next);return true;
}
// Game-thread state. A selection made during an attack waits until the window
// closes and the engine can advance again. Never spin/requeue inside AddTask.
struct LauncherSelection {
    enum class Action {None,Wait,Apply,Expired};
    std::string photo;std::uint64_t deadline{};
    void Choose(std::string value){photo=std::move(value);deadline=0;}
    void Clear(){photo.clear();deadline=0;}
    Action Poll(std::uint64_t now,bool open,bool stable) {
        if(photo.empty())return Action::None;
        if(!open && deadline && now>=deadline){Clear();return Action::Expired;}
        if(stable)return Action::Apply;
        if(open)return Action::Wait;
        if(!deadline)deadline=now+5000;
        if(now>=deadline){Clear();return Action::Expired;}
        return Action::Wait;
    }
};
}
