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
struct LauncherPage {std::string name;std::vector<std::string> photos;};
struct WeaponLauncherSettings {
    unsigned key{},modifiers{},pad{},keySub{},padSub{};float hold{.8f};
    bool portrait{},closeAfter{true};int columns{4};float opacity{.75f};
    int catalogColumns{5};bool optionsOpen{true},showWeaponNames{true},addMissing{true},replenishAmmo{};
    std::array<float,4> rect{.60f,.15f,.38f,.60f};
    std::vector<std::string> photos; // Page 1, retained for lossless legacy migration
    std::string firstPageName{"Page 1"};std::vector<LauncherPage> pages;unsigned activePage{};
};
constexpr unsigned launcherMaxPages=16;
constexpr std::size_t launcherMaxSettingsBytes=1024*1024;
inline unsigned LauncherPageCount(const WeaponLauncherSettings& s){return 1u+static_cast<unsigned>(s.pages.size());}
inline std::vector<std::string>& LauncherPhotos(WeaponLauncherSettings& s){return s.activePage?s.pages.at(s.activePage-1).photos:s.photos;}
inline const std::vector<std::string>& LauncherPhotos(const WeaponLauncherSettings& s){return s.activePage?s.pages.at(s.activePage-1).photos:s.photos;}
inline const std::string& LauncherPageName(const WeaponLauncherSettings& s,unsigned page){return page?s.pages.at(page-1).name:s.firstPageName;}
inline bool LauncherPageNameValid(const std::string& name) {
    return !name.empty() && name.size()<=96 && name.find_first_not_of(" ")!=std::string::npos &&
        std::none_of(name.begin(),name.end(),[](unsigned char c){return c<32 || c==127;});
}
inline bool LauncherSelectPage(WeaponLauncherSettings& s,unsigned page) {
    if(page>=LauncherPageCount(s) || page==s.activePage)return false;s.activePage=page;return true;
}
inline bool LauncherStepPage(WeaponLauncherSettings& s,int delta) {
    const auto count=LauncherPageCount(s);if(count<2 || !delta)return false;
    const auto page=static_cast<unsigned>((static_cast<int>(s.activePage)+delta%static_cast<int>(count)+static_cast<int>(count))%static_cast<int>(count));
    return LauncherSelectPage(s,page);
}
inline bool LauncherCreatePage(WeaponLauncherSettings& s) {
    if(LauncherPageCount(s)>=launcherMaxPages)return false;
    unsigned number=LauncherPageCount(s)+1;std::string name;
    do {name="Page "+std::to_string(number++);}while([&]{for(unsigned i=0;i<LauncherPageCount(s);++i)if(LauncherPageName(s,i)==name)return true;return false;}());
    s.pages.push_back({name,{}});s.activePage=LauncherPageCount(s)-1;return true;
}
inline bool LauncherRenamePage(WeaponLauncherSettings& s,unsigned page,const std::string& name) {
    if(page>=LauncherPageCount(s) || !LauncherPageNameValid(name) || LauncherPageName(s,page)==name)return false;
    (page?s.pages[page-1].name:s.firstPageName)=name;return true;
}
inline bool LauncherDeletePage(WeaponLauncherSettings& s,unsigned page) {
    if(LauncherPageCount(s)<2 || page>=LauncherPageCount(s))return false;
    if(!page){s.photos=std::move(s.pages.front().photos);s.firstPageName=std::move(s.pages.front().name);s.pages.erase(s.pages.begin());}
    else s.pages.erase(s.pages.begin()+page-1);
    if(s.activePage>page)--s.activePage;else if(s.activePage==page)s.activePage=std::min(page,LauncherPageCount(s)-1);
    return true;
}
constexpr int LauncherPageDelta(unsigned edges){return ((edges&512)?1:0)-((edges&256)?1:0);}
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
    if((s.keySub && (s.keySub<2 || s.keySub>255 || s.keySub==s.key)) || !LauncherPadValid(s.padSub) || (s.padSub && s.padSub==s.pad))throw std::runtime_error("Invalid shortcut subkey");
    for(float v:s.rect)if(!std::isfinite(v))throw std::runtime_error("Invalid launcher position");
    if(s.rect[0]<0 || s.rect[1]<0 || s.rect[0]>.95f || s.rect[1]>.95f ||
       s.rect[2]<.15f || s.rect[3]<.15f || s.rect[2]>1 || s.rect[3]>1)
        throw std::runtime_error("Invalid launcher size");
    if(LauncherPageCount(s)>launcherMaxPages || s.activePage>=LauncherPageCount(s))throw std::runtime_error("Invalid launcher page");
    for(unsigned page=0;page<LauncherPageCount(s);++page) {
        if(!LauncherPageNameValid(LauncherPageName(s,page)))throw std::runtime_error("Invalid launcher page name");
        const auto& photos=page?s.pages[page-1].photos:s.photos;
        if(photos.size()>128)throw std::runtime_error("Invalid launcher photo count");
        std::set<std::string> seen;
        for(const auto& photo:photos)if(!LauncherPhotoValid(photo) || !seen.insert(photo).second)throw std::runtime_error("Invalid launcher photo");
    }
}
inline std::string EncodeLauncherSettings(const WeaponLauncherSettings& s) {
    ValidateLauncherSettings(s);
    nlohmann::json pages=nlohmann::json::array();
    for(const auto& p:s.pages)pages.push_back({{"name",p.name},{"photos",p.photos}});
    const auto bytes=nlohmann::json{{"schema",2},{"firstPageName",s.firstPageName},{"pages",pages},{"activePage",s.activePage},{"keySub",s.keySub},{"padSub",s.padSub},{"key",s.key},{"modifiers",s.modifiers},{"pad",s.pad},{"hold",s.hold},
        {"portrait",s.portrait},{"closeAfter",s.closeAfter},{"columns",s.columns},{"opacity",s.opacity},
        {"rect",s.rect},{"photos",s.photos},{"catalogColumns",s.catalogColumns},{"optionsOpen",s.optionsOpen},{"showWeaponNames",s.showWeaponNames},{"addMissing",s.addMissing},{"replenishAmmo",s.replenishAmmo}}.dump(2);
    if(bytes.size()>launcherMaxSettingsBytes)throw std::runtime_error("Launcher settings too large");return bytes;
}
inline WeaponLauncherSettings DecodeLauncherSettings(const std::string& bytes) {
    if(bytes.size()>launcherMaxSettingsBytes)throw std::runtime_error("Launcher settings too large");
    const auto j=nlohmann::json::parse(bytes);if(j.at("schema")!=1 && j.at("schema")!=2)throw std::runtime_error("Unsupported launcher settings");
    WeaponLauncherSettings s;
    const auto number=[&](const char* name,unsigned max){const auto& v=j.at(name);
        if((!v.is_number_unsigned() && !v.is_number_integer()) || v.get<std::int64_t>()<0 || v.get<std::uint64_t>()>max)
            throw std::runtime_error("Invalid launcher key");return v.get<unsigned>();};
    if(j.contains("keySub"))s.keySub=number("keySub",255);if(j.contains("padSub"))s.padSub=number("padSub",65535);
    s.key=number("key",255);s.modifiers=number("modifiers",7);s.pad=number("pad",65535);
    s.hold=j.at("hold").get<float>();s.portrait=j.at("portrait").get<bool>();s.closeAfter=j.at("closeAfter").get<bool>();
    if(!j.at("columns").is_number_integer())throw std::runtime_error("Invalid launcher columns");
    s.columns=static_cast<int>(number("columns",8));s.opacity=j.at("opacity").get<float>();s.rect=j.at("rect").get<std::array<float,4>>();
    if(j.contains("catalogColumns"))s.catalogColumns=static_cast<int>(number("catalogColumns",10));
    if(j.contains("optionsOpen"))s.optionsOpen=j.at("optionsOpen").get<bool>();
    if(j.contains("showWeaponNames"))s.showWeaponNames=j.at("showWeaponNames").get<bool>();
    if(j.contains("addMissing"))s.addMissing=j.at("addMissing").get<bool>();
    if(j.contains("replenishAmmo"))s.replenishAmmo=j.at("replenishAmmo").get<bool>();
    s.photos=j.at("photos").get<std::vector<std::string>>();
    if(j.at("schema")==2) {
        s.firstPageName=j.at("firstPageName").get<std::string>();s.activePage=number("activePage",launcherMaxPages-1);
        const auto& pages=j.at("pages");if(!pages.is_array() || pages.size()>=launcherMaxPages)throw std::runtime_error("Invalid launcher pages");
        for(const auto& page:pages)s.pages.push_back({page.at("name").get<std::string>(),page.at("photos").get<std::vector<std::string>>()});
    }
    ValidateLauncherSettings(s);return s;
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
    auto& photos=LauncherPhotos(s);auto next=photos;std::erase(next,photo);
    if(next.size()>=128)return false;
    const auto at=before.empty()?next.end():std::find(next.begin(),next.end(),before);
    next.insert(at,photo);if(next==photos)return false;photos=std::move(next);return true;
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
