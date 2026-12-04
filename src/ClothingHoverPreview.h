#pragma once
#include "ClothingEditLocks.h"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <vector>
namespace Gallery {
// Independent pointer-zone dwell. Passing through a zone never opens the
// right panel or restores the character unless the pointer remains briefly.
struct ClothingAreaDwell {
    float age{},lastDelay{};
    void Reset(){age=lastDelay=0;}
    bool Update(bool inside,float dt,float delay=.2f) {
        if(!inside){Reset();return false;}
        if(lastDelay!=delay){age=0;lastDelay=delay;}
        age=std::min(delay,age+std::clamp(dt,0.f,.1f));return age>=delay;
    }
};
struct ClothingHoverPreview {
    bool enabled{},padSelection{};unsigned revision{};
    std::optional<std::size_t> target,sent;float age{};
    void Invalidate(){target.reset();sent.reset();age=0;}
    void Reset(){*this={};}
    void Input(bool mouseMoved,bool padInput){if(mouseMoved)padSelection=false;if(padInput)padSelection=true;}
    std::optional<std::size_t> Update(std::optional<std::size_t> row,float dt,unsigned serial) {
        if(revision!=serial){Invalidate();revision=serial;}
        if(!enabled){Invalidate();return {};}
        if(!row){target.reset();age=0;return {};}
        if(target!=row){target=row;age=0;}
        age+=std::clamp(dt,0.f,.1f);
        if(age>=.3f && sent!=row){sent=row;return row;}
        return {};
    }
};
inline std::vector<bool> ClothingPreviewSelection(const std::vector<bool>& confirmed,const std::vector<std::uint32_t>& slots,std::size_t row,const std::vector<bool>& locks={}) {
    if(row>=slots.size())throw std::runtime_error("Invalid clothing preview.");
    auto selected=confirmed;selected.resize(slots.size());
    if(selected[row])return selected;
    for(std::size_t n=0;n<slots.size();++n)if(slots[n]&slots[row])selected[n]=false;
    selected[row]=true;return ProtectClothingLocks(confirmed,slots,locks,selected);
}
// All callbacks execute on the existing customization game-thread dispatcher.
// A temporary appearance is never the confirmed transaction state. Verify the
// expected owner first, skip duplicate rebuilds and restore confirmed on failure.
template<class Preset,class Apply,class Read,class Same>
void ApplyClothingPreview(const Preset& target,const Preset& confirmed,std::optional<Preset>& temporary,Apply apply,Read read,Same same) {
    auto actual=read();const auto& expected=temporary?*temporary:confirmed;
    if(!actual || !same(*actual,expected))throw std::runtime_error("Appearance changed. Cancel and reopen the editor.");
    if(!same(*actual,target)) {
        try {
            apply(target);actual=read();
            if(!actual || !same(*actual,target))throw std::runtime_error("Some clothing could not be previewed. Previous combination restored.");
        } catch(...) {
            apply(confirmed);actual=read();
            if(!actual || !same(*actual,confirmed))throw std::runtime_error("Could not restore the confirmed outfit. Cancel and reopen the editor.");
            temporary.reset();throw;
        }
    }
    if(same(target,confirmed))temporary.reset();else temporary=target;
}
}
