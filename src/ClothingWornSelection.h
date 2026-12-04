#pragma once
#include <vector>
#include <algorithm>
#include <cstddef>
namespace Gallery {
// Both sections belong to one opening. Only check marks update until it closes;
// applying a history item must not move its row, grow the other section or reflow.
struct ClothingWornSelection {
    bool open{};unsigned session{};
    std::vector<std::size_t> rows,historyRows;
    void Reset(){open=false;rows.clear();historyRows.clear();}
    void Update(bool visible,unsigned serial,const std::vector<bool>& selected,const std::vector<std::size_t>& recent={}) {
        if(!visible){Reset();return;}
        if(open && session==serial)return;
        Reset();open=true;session=serial;
        for(std::size_t n=0;n<selected.size();++n)if(selected[n])rows.push_back(n);
        for(auto n:recent)if(n<selected.size() && !selected[n] && std::find(historyRows.begin(),historyRows.end(),n)==historyRows.end())historyRows.push_back(n);
    }
};
}
