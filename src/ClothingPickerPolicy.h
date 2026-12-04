#pragma once
#include "Presets.h"
namespace Gallery {
inline Preset PrepareClothingPickerPreset(Preset preset,const Library& library) {
    const auto it=library.labels.find(preset.photo);
    if(it!=library.labels.end()) {
        preset.exchangeSlots=it->second.exchangeSlots;
        preset.exchangeSlotless=it->second.exchangeSlotless;
        preset.outfitItems=it->second.outfitItems;
        if(!it->second.name.empty())preset.name=it->second.name;
    }
    return preset;
}
inline std::vector<Category> ClothingPickerTabs(const Library& library) {
    auto tabs=CollectionTabs(library);
    std::erase_if(tabs,[](const auto& c){return c.weapons || c.id=="#weapons" || c.id=="#trash";});
    return tabs;
}
inline std::vector<Preset> ClothingPickerCatalog(std::vector<Preset> presets,const Library& library,const std::string& category) {
    std::erase_if(presets,[&](const auto& p) {
        const auto meta=library.labels.find(p.photo);
        if(p.weapons || p.bathingNude || (meta!=library.labels.end() && meta->second.deleted))return true;
        if(!CollectionFits(p.slotMask,category,p.accessories,library,p.weapons))return true;
        return !category.empty() && !category.starts_with("#") &&
            (meta==library.labels.end() || std::find(meta->second.categories.begin(),meta->second.categories.end(),category)==meta->second.categories.end());
    });
    std::map<std::string,int> ranks;
    for(std::size_t n=0;n<library.order.size();++n)ranks[library.order[n]]=static_cast<int>(n);
    const auto rank=[&](const auto& p){const auto it=ranks.find(p.photo);return it==ranks.end()?-1:it->second;};
    std::stable_sort(presets.begin(),presets.end(),[&](const auto& a,const auto& b){return rank(a)<rank(b);});
    for(auto& p:presets)p=PrepareClothingPickerPreset(std::move(p),library);
    return presets;
}
}
