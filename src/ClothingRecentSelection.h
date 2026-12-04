#pragma once
#include <algorithm>
#include <cstddef>
#include <vector>
namespace Gallery {
// UI-only MRU of explicitly operated parts. Stable session row IDs survive
// catalog/filter changes; opening gear and hover previews never populate it.
struct ClothingRecentSelection {
    std::vector<std::size_t> rows;
    std::vector<std::size_t> Visible(const std::vector<bool>& selected) const {
        std::vector<std::size_t> visible;
        for(auto n:rows)if(n<selected.size() && !selected[n])visible.push_back(n);
        return visible;
    }
    void Reset(){rows.clear();}
    void Touch(std::size_t row){std::erase(rows,row);rows.insert(rows.begin(),row);}
};
}
