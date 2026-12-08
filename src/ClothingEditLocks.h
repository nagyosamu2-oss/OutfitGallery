#pragma once
#include "ClothingEditHistory.h"
namespace Gallery {
inline bool ClothingPartLocked(const std::vector<bool>& locks,const std::vector<bool>& selected,std::size_t row) {
    return row<locks.size() && row<selected.size() && locks[row] && selected[row];
}
inline bool ToggleClothingPartLock(std::vector<bool>& locks,const std::vector<bool>& selected,std::size_t row) {
    if(row>=selected.size())throw std::runtime_error("Invalid clothing lock.");
    locks.resize(selected.size());
    if(!selected[row])return false;
    locks[row]=!locks[row];return true;
}
inline void ReconcileClothingLocks(std::vector<bool>& locks,const std::vector<bool>& selected) {
    locks.resize(selected.size());for(std::size_t n=0;n<locks.size();++n)if(!selected[n])locks[n]=false;
}
inline std::vector<bool> ProtectClothingLocks(const std::vector<bool>& selected,const std::vector<std::uint32_t>& slots,const std::vector<bool>& locks,const std::vector<bool>& requested) {
    auto result=requested;result.resize(slots.size());std::uint32_t protectedSlots{};
    for(std::size_t n=0;n<slots.size();++n)if(ClothingPartLocked(locks,selected,n))protectedSlots|=slots[n];
    for(std::size_t n=0;n<slots.size();++n) {
        if(ClothingPartLocked(locks,selected,n))result[n]=true;
        else if((slots[n]&protectedSlots) && (n>=selected.size() || !selected[n]))result[n]=false;
    }
    return result;
}
// Locks are editor-session controls, separate from Undo frames. Explicit OFF
// bypasses protection; Undo/Redo/Reset navigate history while respecting locks.
inline bool GuardClothingEditLocks(const ClothingEditHistory& before,ClothingEditHistory& next,const std::vector<bool>& locks,bool explicitOff,bool navigatingHistory) {
    if(explicitOff)return false;
    const auto requested=next.current.selected;
    next.current.selected=ProtectClothingLocks(before.current.selected,before.slots,locks,requested);
    const bool protectedChange=next.current.selected!=requested;
    if(!navigatingHistory && next.current.selected==before.current.selected)next=before; // No empty Undo step for a blocked click.
    return protectedChange;
}
enum class ClothingLockGestureResult {Locked,Unlocked,Blocked};
// Commit UI history/locks only after the existing preview transaction succeeds.
template<class Apply> ClothingLockGestureResult ApplyClothingLockGesture(ClothingEditHistory& history,std::vector<bool>& locks,std::size_t row,Apply apply) {
    if(row>=history.slots.size() || row>=history.current.selected.size())throw std::runtime_error("Invalid clothing selection.");
    auto next=history;auto nextLocks=locks;
    if(history.current.selected[row]) {
        apply(next);
        ToggleClothingPartLock(nextLocks,next.current.selected,row);
    } else {
        next.SetEnabled(row,true);
        GuardClothingEditLocks(history,next,locks,false,false);
        apply(next);
        ReconcileClothingLocks(nextLocks,next.current.selected);
        if(next.current.selected[row])nextLocks[row]=true;
    }
    const auto result=!next.current.selected[row]?ClothingLockGestureResult::Blocked:
        ClothingPartLocked(nextLocks,next.current.selected,row)?ClothingLockGestureResult::Locked:ClothingLockGestureResult::Unlocked;
    history=std::move(next);locks=std::move(nextLocks);return result;
}

}
