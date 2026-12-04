#pragma once
#include "Presets.h"
#include "ClothingEditOpeningPolicy.h"
#include <exception>
#include <stdexcept>
namespace Gallery {
constexpr bool IsClothingCapture(unsigned command) {return command==3 || command==5 || command==6;}
// Registration reads the accepted visual selection, never the actor's hidden gear.
template<class Mask> Preset ClothingCapturePreset(const Preset& source,unsigned command,std::uint32_t scope,Mask mask) {
    Preset result;result.name=source.name;result.slotMask=command==5?scope:0;result.accessories=command==6;
    if(command==5 && !scope)throw std::runtime_error("Select at least one slot.");
    for(const auto& item:source.items) {
        const auto slots=mask(item);
        if(!ClothingEditOpeningVisualMask(slots))continue;
        if(command==5) {
            if(!(slots&scope))continue;
            if(slots&~scope)throw std::runtime_error("Select all slots used by each item.");
        }
        result.items.push_back(item);
        if(command==6)result.slotMask|=slots;
    }
    if(result.items.empty())throw std::runtime_error("No equipped armor or clothing to save");
    return result;
}
// Leave the temporary visual selection intact until actual equipment is verified.
// If the equipment request fails, restore the captured actual equipment before
// reporting failure; the editor remains open and its Undo state is untouched.
template<class Apply,class Verify,class Rollback,class Commit>
void CommitClothingEquipment(Apply apply,Verify verify,Rollback rollback,Commit commit) {
    try {apply();if(!verify())throw std::runtime_error("Equipment change could not be confirmed.");}
    catch(...) {
        auto original=std::current_exception();
        try {rollback();}catch(...) {throw std::runtime_error("Equipment apply and restore failed. Check actual equipment before continuing.");}
        std::rethrow_exception(original);
    }
    commit();
}
}
