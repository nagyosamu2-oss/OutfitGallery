#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <set>
#include <string>
#include <utility>
#include <vector>
namespace Gallery {
inline std::string ClothingSourceKey(std::string value) {
    for(auto& c:value)if(c>='A' && c<='Z')c=static_cast<char>(c-'A'+'a');
    return value;
}
// Verified 3BBB collision/control armors, including its aa-prefixed copies.
// Match defining plugin/local ID: names can be translated, and EditorIDs need
// not be retained at runtime. Never exclude bodies by name, slot or missing model.
inline bool ClothingPhysicsHelper(const std::string& plugin,std::uint32_t localID) {
    if(ClothingSourceKey(plugin)!="3bbb.esp")return false;
    static constexpr std::array<std::uint32_t,40> ids{
        0x801,0x803,0x805,0x80B,0x80C,0x81B,0x81C,0x81D,0x81E,0x81F,
        0x82A,0x82B,0x82C,0x82D,0x82E,0x82F,0x830,0x831,0x832,0x833,
        0x834,0x835,0x836,0x837,0x838,0x839,0x83A,0x83B,0x83C,0x83D,
        0x83E,0x83F,0x840,0x841,0x842,0x843,0x844,0x845,0x846,0x847};
    return std::binary_search(ids.begin(),ids.end(),localID);
}
inline std::vector<std::string> ClothingSourcePlugins(const std::vector<std::pair<std::string,std::string>>& references) {
    std::vector<std::string> result;std::set<std::string> seen;
    for(const auto& [owner,winner]:references)for(const auto* name:{&owner,&winner})
        if(!name->empty() && seen.insert(ClothingSourceKey(*name)).second)result.push_back(*name);
    return result;
}
// Keep the defining plugin/local ID even when a conversion patch supplies the
// winning model. Union source catalogs without name/family guessing or duplicates.
template<class Item,class Scan>
std::vector<Item> ClothingCandidatesFromSources(const std::vector<std::string>& sources,Scan scan) {
    std::vector<Item> result;std::set<std::pair<std::string,std::uint32_t>> seen;
    for(const auto& source:sources)for(auto&& item:scan(source))
        if(seen.emplace(ClothingSourceKey(item.plugin),item.localID).second)result.push_back(std::move(item));
    return result;
}
}
