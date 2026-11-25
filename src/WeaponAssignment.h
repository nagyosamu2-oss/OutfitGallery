#pragma once
#include "Presets.h"
#include "RandomTryOnNames.h"
#include <set>
namespace Gallery::WeaponAssignmentPolicy {
inline bool Visible(const Preset& p,const Library& library) {
    const auto label=library.labels.find(p.photo);
    return !p.photo.empty() && (label==library.labels.end() || !label->second.deleted);
}
inline bool Outfit(const Preset& p) {
    return !p.weapons && !p.slotMask && !p.accessories && !p.bathingNude;
}
inline std::string Linked(const Preset& p,const Library& library) {
    const auto label=library.labels.find(p.photo);
    return label!=library.labels.end() && label->second.weaponPhoto ? *label->second.weaponPhoto : p.weaponPhoto;
}
inline void SortRegisteredFirst(std::vector<Preset>& outfits,const Library& library,bool enabled) {
    if(enabled)std::stable_partition(outfits.begin(),outfits.end(),[&](const auto& p){return !Linked(p,library).empty();});
}
// Metadata-only hints: a shared defining plugin is a candidate, never proof
// of the original clothing series. Item names and edited preset names are ignored.
inline bool RelatedSource(const Preset& outfit,const Preset& weapon) {
    if(!Outfit(outfit) || !weapon.weapons)return false;
    for(const auto& held:weapon.items) {
        if((held.kind!="weapon" && held.kind!="armor") || held.plugin.empty())continue;
        const auto origin=RandomTryOn::LowerAscii(held.plugin);
        for(const auto& worn:outfit.items)if(worn.kind=="armor" && RandomTryOn::LowerAscii(worn.plugin)==origin)return true;
    }
    return false;
}
inline std::set<std::string> RelatedPhotos(const std::vector<Preset>& catalog,const Preset& weapon,const Library& library) {
    std::set<std::string> photos;
    for(const auto& p:catalog)if(Visible(p,library) && RelatedSource(p,weapon))photos.insert(p.photo);
    return photos;
}
inline void SortRelatedFirst(std::vector<Preset>& outfits,const std::set<std::string>& photos) {
    if(!photos.empty())std::stable_partition(outfits.begin(),outfits.end(),[&](const auto& p){return photos.contains(p.photo);});
}
// Validate against the current catalog before making a copy for CommitLibrary.
// An empty override deliberately suppresses a link embedded in the preset.
inline bool Assign(Library& library,const std::vector<Preset>& catalog,const std::string& outfit,const std::string& weapon) {
    const auto target=std::find_if(catalog.begin(),catalog.end(),[&](const auto& p){return p.photo==outfit;});
    if(target==catalog.end() || !Outfit(*target) || !Visible(*target,library))return false;
    if(!weapon.empty()) {
        const auto source=std::find_if(catalog.begin(),catalog.end(),[&](const auto& p){return p.photo==weapon;});
        if(source==catalog.end() || !source->weapons || !Visible(*source,library))return false;
    }
    library.labels[outfit].weaponPhoto=weapon;
    return true;
}
}
