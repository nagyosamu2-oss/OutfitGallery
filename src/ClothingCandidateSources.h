#pragma once
#include <algorithm>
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
