#pragma once
#include "PosePresetData.h"
#include <set>
namespace Gallery::PosePresets {
struct DeletePlan {std::vector<Entry> saved;std::vector<std::string> photos;};
// Consume exact approved entries, rather than indexes or newly added items.
// Photos are retired only if actually removed and no surviving entry uses them.
inline DeletePlan PlanDelete(const std::vector<Entry>& saved,const std::vector<Entry>& approved){
    DeletePlan plan;std::vector<bool> used(approved.size());std::set<std::string> removed;
    for(const auto& entry:saved){std::size_t i=0;while(i<approved.size() && (used[i] || approved[i]!=entry))++i;
        if(i==approved.size())plan.saved.push_back(entry);else {used[i]=true;if(ValidPhoto(entry.photo))removed.insert(entry.photo);}}
    for(const auto& photo:removed)if(std::none_of(plan.saved.begin(),plan.saved.end(),[&](const auto& e){return e.photo==photo;}))plan.photos.push_back(photo);
    return plan;
}
}
