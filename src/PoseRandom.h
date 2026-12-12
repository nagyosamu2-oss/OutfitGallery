#pragma once
#include "PosePresetData.h"
#include <map>
#include <set>
#include <random>
namespace Gallery::PosePresets {
using RandomPools=std::map<std::string,std::vector<Entry>>;
// Basic format alone does not identify a semantic pose pack. Nonempty source
// restricts browsing; empty source explicitly means all eligible lists.
template<class Exists> RandomPools BuildRandomPools(const std::vector<Entry>& catalog,Exists exists) {
    std::map<std::string,std::set<std::string>> eventPaths,pathBindings;
    for(const auto& e:catalog){eventPaths[e.event].insert(e.path);pathBindings[e.path].insert(nlohmann::json::array({e.event,e.source}).dump());}
    RandomPools pools;std::set<std::string> seen;
    for(const auto& e:catalog){
        if(!ValidEvent(e.event) || !ValidPath(e.path) || !e.path.ends_with(".hkx") || !ValidPath(e.source) || eventPaths[e.event].size()!=1 || pathBindings[e.path].size()!=1 || !exists(e))continue;
        const auto key=nlohmann::json::array({e.event,e.path,e.source}).dump();
        if(seen.insert(key).second)pools[e.source].push_back(e);
    }return pools;
}
// Keep each FNIS source list's order. All-source browsing uses source-path order,
// followed by that source's original list order, rather than filename sorting.
inline std::vector<const Entry*> BrowseRows(const RandomPools& pools,const std::string& source){
    std::vector<const Entry*> rows;
    if(source.empty()){for(const auto& [id,entries]:pools)for(const auto& e:entries)rows.push_back(&e);}
    else {auto found=pools.find(source);if(found!=pools.end())for(const auto& e:found->second)rows.push_back(&e);}
    if(rows.empty())throw std::runtime_error("No supported poses in the selected mod.");
    return rows;
}
template<class Engine> Entry PickRandom(const RandomPools& pools,const std::string& source,const std::optional<Entry>& previous,Engine& engine){
    const auto rows=BrowseRows(pools,source);std::vector<std::size_t> eligible;
    for(std::size_t i=0;i<rows.size();++i)if(rows.size()==1 || !previous || !SamePose(*rows[i],*previous))eligible.push_back(i);
    if(eligible.empty())throw std::runtime_error("No supported poses in the selected mod.");
    std::uniform_int_distribution<std::size_t> choose(0,eligible.size()-1);return *rows[eligible[choose(engine)]];
}
inline Entry PickSequential(const RandomPools& pools,const std::string& source,const std::optional<Entry>& current,int direction){
    if(direction!=1 && direction!=-1)throw std::invalid_argument("Invalid pose browse direction");
    const auto rows=BrowseRows(pools,source);std::size_t index=direction>0?0:rows.size()-1;
    if(current)for(std::size_t i=0;i<rows.size();++i)if(SamePose(*rows[i],*current)){
        index=direction>0?(i+1)%rows.size():(i+rows.size()-1)%rows.size();break;
    }
    return *rows[index];
}
}
