#pragma once
#include <algorithm>
#include <vector>
namespace Gallery {
// Only release flags this plugin owns. Preserve retained nodes continuously;
// never clear every flag before discovering which nodes still need hiding.
template<class Nodes,class Hidden,class Set>
void ReconcileHiddenNodes(Nodes& owned,const Nodes& wanted,Hidden hidden,Set set) {
    for(const auto& node:wanted) {
        const bool ours=std::find(owned.begin(),owned.end(),node)!=owned.end();
        if(ours || !hidden(node)) {
            set(node,true);
            if(!ours)owned.push_back(node);
        }
    }
    std::erase_if(owned,[&](const auto& node){
        if(std::find(wanted.begin(),wanted.end(),node)!=wanted.end())return false;
        set(node,false);return true;
    });
}
}
