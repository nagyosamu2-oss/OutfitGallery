#pragma once
#include <algorithm>
#include <cstdint>
#include <stdexcept>
#include <vector>

namespace Gallery {
// Rows keep stable indices while catalogs change. Removing a trial part returns
// to the opening outfit in that scope, without displacing unrelated newer choices.
struct ClothingEditHistory {
    struct Frame {
        std::vector<bool> selected;
        // Explicitly removed opening pieces stay absent from automatic fallback.
        // This intent follows Undo/Redo along with the selected combination.
        std::vector<bool> suppressedOpening;
    };
    std::vector<std::uint32_t> slots;
    Frame current, opening;
    std::vector<Frame> undo, redo;
    void Normalize(Frame& f) const { f.selected.resize(slots.size());f.suppressedOpening.resize(slots.size()); }
    void Checkpoint() {
        if (undo.size() == 128) undo.erase(undo.begin());
        undo.push_back(current); redo.clear();
    }
    // One removal = one undo step. The opening snapshot never changes when
    // catalogs grow or when intermediate alternatives are selected.
    void RemoveToOpening(const std::vector<std::size_t>& indices,std::uint32_t scope=0) {
        for(auto n:indices)if(n>=slots.size())throw std::runtime_error("Invalid clothing selection.");
        Normalize(current);Checkpoint();
        for(auto n:indices){scope|=slots[n];current.selected[n]=false;if(n<opening.selected.size() && opening.selected[n])current.suppressedOpening[n]=true;}
        std::uint32_t occupied{};
        for(std::size_t n=0;n<slots.size();++n)if(current.selected[n])occupied|=slots[n];
        for(std::size_t n=0;n<opening.selected.size() && n<slots.size();++n) {
            if(!opening.selected[n] || current.suppressedOpening[n] || !(slots[n]&scope) || (slots[n]&occupied) ||
               std::find(indices.begin(),indices.end(),n)!=indices.end())continue;
            // Opening pieces can intentionally overlap each other; only the
            // pieces that survived this removal block their restoration.
            current.selected[n]=true;
        }
    }
    void Toggle(std::size_t index) {
        Normalize(current);
        if(index>=slots.size())throw std::runtime_error("Invalid clothing selection.");
        if(current.selected[index]){RemoveToOpening({index});return;}
        Checkpoint();
        for(std::size_t n=0;n<slots.size();++n)
            if(current.selected[n] && (slots[n]&slots[index]))current.selected[n]=false;
        current.selected[index]=true;current.suppressedOpening[index]=false;
    }
    void Undo() { if(undo.empty())return; redo.push_back(current);current=undo.back();undo.pop_back();Normalize(current); }
    // Checkbox OFF is literal removal, without restoring any earlier/base
    // item. Only repeat selection via Toggle/ToggleSet compares to opening.
    void SetEnabled(std::size_t index,bool enabled) {
        Normalize(current);
        if(index>=slots.size())throw std::runtime_error("Invalid clothing selection.");
        if(current.selected[index]==enabled)return;
        if(enabled){Toggle(index);return;}
        Checkpoint();current.selected[index]=false;
        if(index<opening.selected.size() && opening.selected[index])current.suppressedOpening[index]=true;
    }
    // A head/accessory photo is one undoable operation, even with many parts.
    void Replace(const std::vector<std::size_t>& indices,std::uint32_t scope) {
        for(auto n:indices)if(n>=slots.size())throw std::runtime_error("Invalid clothing selection.");
        Normalize(current);Checkpoint();
        for(auto n:indices)scope|=slots[n];
        for(std::size_t n=0;n<slots.size();++n)if(current.selected[n] && (slots[n]&scope))current.selected[n]=false;
        for(auto n:indices) {
            // Retain overlapping parts within the saved set, matching normal
            // preset transmog. The engine chooses their visible partitions.
            current.selected[n]=true;current.suppressedOpening[n]=false;
        }
    }
    bool AllSelected(const std::vector<std::size_t>& indices) const {
        return !indices.empty() && std::all_of(indices.begin(),indices.end(),[&](auto n){return n<slots.size() && n<current.selected.size() && current.selected[n];});
    }
    // A repeated photo removes its own parts and restores the opening pieces
    // in its replacement scope. One click = one undo step.
    void ToggleSet(const std::vector<std::size_t>& indices,std::uint32_t scope) {
        if(indices.empty())throw std::runtime_error("No clothing selected in this set.");
        for(auto n:indices)if(n>=slots.size())throw std::runtime_error("Invalid clothing selection.");
        if(!AllSelected(indices)){Replace(indices,scope);return;}
        RemoveToOpening(indices,scope);
    }
    void Redo() { if(redo.empty())return; undo.push_back(current);current=redo.back();redo.pop_back();Normalize(current); }
    void Reset() { Checkpoint();current=opening;Normalize(current); }
};
}
