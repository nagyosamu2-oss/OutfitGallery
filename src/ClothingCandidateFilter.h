#pragma once
#include <algorithm>
#include <cctype>
#include <string>
#include <vector>
namespace Gallery {
inline bool OfficialClothingPlugin(std::string name) {
    std::transform(name.begin(),name.end(),name.begin(),[](unsigned char c){return static_cast<char>(std::tolower(c));});
    return name=="skyrim.esm" || name=="update.esm" || name=="dawnguard.esm" || name=="hearthfires.esm" || name=="dragonborn.esm";
}
constexpr bool ShowClothingCandidate(bool selected,bool compatible,bool raceOnly,bool sameSources,bool official,bool excludeOfficial) {
    return selected || ((!raceOnly || compatible) && !(sameSources && excludeOfficial && official));
}
// Row IDs are assigned once as items enter the editing session. Keep this
// order through toggles; only changing the catalog/filter changes membership.
template<class Owner>
std::vector<std::size_t> ClothingCandidateRows(const std::vector<std::size_t>& candidates,
        const std::vector<bool>& selected,const std::vector<bool>& compatible,std::size_t count,
        bool raceOnly,bool sameSources,bool excludeOfficial,Owner owner,
        const std::vector<bool>& seen={}) {
    std::vector<bool> inCatalog(count);
    for(auto n:candidates)if(n<count)inCatalog[n]=true;
    std::vector<std::size_t> result;
    for(std::size_t n=0;n<count;++n) {
        const bool retained=(n<selected.size() && selected[n]) || (n<seen.size() && seen[n]);
        if(retained || (inCatalog[n] && ShowClothingCandidate(false,n>=compatible.size() || compatible[n],raceOnly,sameSources,OfficialClothingPlugin(owner(n)),excludeOfficial)))result.push_back(n);
    }
    return result;
}
}
