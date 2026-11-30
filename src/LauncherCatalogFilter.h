#pragma once
#include "Presets.h"
namespace Gallery {
inline std::vector<Category> LauncherCatalogTabs(const Library& library) {
    std::vector<Category> tabs{{"#weapons","Weapons",false,true}};
    for(const auto& tab:library.categories)if(tab.weapons)tabs.push_back(tab);
    return tabs;
}
inline bool LauncherCatalogContains(const Library& library,const std::string& category,const Preset& preset) {
    const auto label=library.labels.find(preset.photo);
    if(!preset.weapons || (label!=library.labels.end() && label->second.deleted))return false;
    if(category=="#weapons")return true;
    return IsWeaponCollection(library,category) && label!=library.labels.end() &&
        std::find(label->second.categories.begin(),label->second.categories.end(),category)!=label->second.categories.end();
}
inline std::string LauncherCatalogStep(const std::vector<Category>& tabs,const std::string& current,int direction) {
    if(tabs.empty())return "#weapons";
    const auto found=std::find_if(tabs.begin(),tabs.end(),[&](const auto& tab){return tab.id==current;});
    const auto index=found==tabs.end()?0:static_cast<int>(found-tabs.begin());
    return tabs[(index+(direction<0?-1:1)+static_cast<int>(tabs.size()))%tabs.size()].id;
}
}
