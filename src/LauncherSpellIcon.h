#pragma once
#include "Presets.h"
#include <string_view>
namespace Gallery {
enum class LauncherSpellSchool {Unknown,Alteration,Illusion,Destruction,Conjuration,Restoration};
enum class LauncherSpellElement {Unknown,Fire,Frost,Shock};
enum class LauncherSpellIcon {None,Alteration,Illusion,Destruction,Conjuration,Restoration,Generic,Fire,Frost,Shock,Shout};
struct LauncherSpellIconInfo {LauncherSpellIcon icon{LauncherSpellIcon::None};bool twoHanded{};};
inline LauncherSpellIcon LauncherChooseSpellIcon(LauncherSpellSchool school,LauncherSpellElement element) {
    using S=LauncherSpellSchool;using E=LauncherSpellElement;using I=LauncherSpellIcon;
    switch(school) {
    case S::Alteration:return I::Alteration;
    case S::Illusion:return I::Illusion;
    case S::Conjuration:return I::Conjuration;
    case S::Restoration:return I::Restoration;
    case S::Destruction:
        switch(element){case E::Fire:return I::Fire;case E::Frost:return I::Frost;case E::Shock:return I::Shock;default:return I::Destruction;}
    default:return I::Generic;
    }
}
inline std::string_view LauncherSpellIconFile(LauncherSpellIcon icon) {
    using I=LauncherSpellIcon;
    switch(icon) {
    case I::Alteration:return "default_alteration.png";
    case I::Illusion:return "default_illusion.png";
    case I::Destruction:return "default_destruction.png";
    case I::Conjuration:return "default_conjuration.png";
    case I::Restoration:return "default_restoration.png";
    case I::Generic:return "default_power.png";
    case I::Fire:return "magic_fire.png";
    case I::Frost:return "magic_frost.png";
    case I::Shock:return "magic_shock.png";
    case I::Shout:return "default_shout.png";
    default:return {};
    }
}
// Standard assets only, accessed through MO2's game-visible Data path.
// No PNGII DLL/API calls and no redistributed artwork are required.
template<class Exists> std::string PNGIIStandardIconPath(LauncherSpellIcon icon,Exists exists) {
    auto file=std::string(LauncherSpellIconFile(icon));if(file.empty())return {};
    const auto stem=file.substr(0,file.size()-4);
    const auto base=std::string("Data/Interface/PNGIconInjector/base/")+stem;
    for(const auto* extension:{".svg",".png"})if(exists(base+extension))return base+extension;
    return {};
}
inline LauncherSpellIcon LauncherVoiceIcon(const Preset& preset) {
    if(!preset.weapons || !preset.shout)return LauncherSpellIcon::None;
    return preset.shout->kind=="shout"?LauncherSpellIcon::Shout:preset.shout->kind=="power"?LauncherSpellIcon::Generic:LauncherSpellIcon::None;
}
inline std::uint32_t LauncherSpellIconColor(LauncherSpellIcon icon) {
    // ImGui uses packed ABGR. These match I4's standard elemental RGB colors.
    using I=LauncherSpellIcon;
    switch(icon){case I::Fire:return 0xFF3636C7;case I::Frost:return 0xFFFFFB1F;case I::Shock:return 0xFF00ABEA;default:return 0xFFFFFFFF;}
}
template<class Resolve> std::array<LauncherSpellIcon,2> LauncherSpellHands(const Preset& preset,Resolve resolve) {
    std::array<LauncherSpellIcon,2> hands{}; // left, right
    if(!preset.weapons)return hands;
    for(const auto& item:preset.items) {
        if(item.kind!="spell" || (item.hand!="left" && item.hand!="right"))continue;
        const auto info=resolve(item);
        if(info.icon==LauncherSpellIcon::None)continue;
        if(info.twoHanded)hands={info.icon,info.icon};
        else hands[item.hand=="right"?1:0]=info.icon;
    }
    return hands;
}
}
