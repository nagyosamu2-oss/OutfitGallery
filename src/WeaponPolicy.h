#pragma once
#include <string>
#include <string_view>
#include <cstdint>
#include <vector>
#include <set>
#include <stdexcept>
namespace Gallery::WeaponPolicy {
// Keep manual toggle semantics separate from the lower-level combat safety gate.
constexpr bool UseCombatTargetChecks(bool automaticCombat,bool manualSelection,bool inCombat) {
    return automaticCombat || (manualSelection && inCombat);
}
struct HeldState {std::uint32_t right{},left{},ammo{};};
inline bool RestorationMatches(HeldState wanted,HeldState actual,bool twoHanded) {
    return actual.right==wanted.right && actual.ammo==wanted.ammo &&
        (twoHanded ? actual.left==0 || actual.left==wanted.right : actual.left==wanted.left);
}
constexpr bool ClearForUnlinkedOutfit(bool enabled,bool manualNormal,bool player,bool fullOutfit,bool linked) {
    return enabled && manualNormal && player && fullOutfit && !linked;
}
inline bool CanToggleOff(bool manual,bool automatic,bool missing,std::size_t entries,bool sameInstances,
                         HeldState wanted,HeldState actual,bool twoHanded) {
    return manual && !automatic && !missing && entries && sameInstances && RestorationMatches(wanted,actual,twoHanded);
}
inline bool DrawOwnerMatches(std::string_view weaponOwner,std::string_view clothingOwner,std::string_view clothingWinner) {
    return !weaponOwner.empty() && (weaponOwner==clothingOwner || weaponOwner==clothingWinner);
}
// Conditions which can safely opt into associated weapons. Combat styles,
// sleep, swimming, crafting and bathing never replace the player's hands.
constexpr bool AutomaticLinkAllowed(bool enabled,unsigned condition,bool appearanceOnly) {
    return enabled && !appearanceOnly && condition!=4 && !(condition>=18 && condition<=21) &&
        !(condition>=23 && condition<=25) && condition!=27 && condition!=30 && condition!=10;
}
struct CombatWeaponOnce {
    bool active{},attempted{};
    void Observe(bool fighting) {if(active!=fighting){active=fighting;attempted=false;}}
    bool Ready(bool enabled,bool combatEnabled,bool appearanceOnly,bool manual) const {
        return active && !attempted && enabled && combatEnabled && !appearanceOnly && !manual;
    }
    void Consume() {attempted=true;}
};
enum class RegisteredChoice { Exact, SoleOwned, Reject };
enum class HeldChange { Keep, Equip, Remove, ReplaceInstance };
inline HeldChange HeldTransition(std::uint32_t current,std::uint32_t wanted,bool sameInstance) {
    if(!wanted)return current?HeldChange::Remove:HeldChange::Keep;
    if(current!=wanted)return HeldChange::Equip;
    return sameInstance?HeldChange::Keep:HeldChange::ReplaceInstance;
}
template<class Remove,class Equip> void ApplyHeldTransition(HeldChange change,Remove remove,Equip equip) {
    if(change==HeldChange::Remove || change==HeldChange::ReplaceInstance)remove();
    if(change==HeldChange::Equip || change==HeldChange::ReplaceInstance)equip();
}
inline RegisteredChoice ChooseRegistered(bool scopeMatches,unsigned exactMatches,int owned,unsigned uses,bool duplicate,bool allowSoleOwned) {
    if(scopeMatches && exactMatches==1 && !duplicate)return RegisteredChoice::Exact;
    if(allowSoleOwned && !duplicate && exactMatches<=1 && owned==1 && uses==1)return RegisteredChoice::SoleOwned;
    return RegisteredChoice::Reject;
}
struct Slot {std::string hand;bool twoHanded{},ammo{},shield{};};
inline void Validate(const std::vector<Slot>& slots) {
    std::set<std::string> hands;bool two=false;
    for(const auto& slot:slots) {
        const auto key=slot.ammo?"ammo":slot.hand;
        if((slot.ammo && !slot.hand.empty()) || (!slot.ammo && slot.hand!="left" && slot.hand!="right") ||
           (slot.shield && slot.hand!="left") || (slot.twoHanded && slot.hand!="right") || !hands.insert(key).second)
            throw std::runtime_error("Invalid weapon hand configuration");
        two|=slot.twoHanded;
    }
    if(two && hands.contains("left"))throw std::runtime_error("Two-handed weapon conflicts with left hand");
}
enum class Action {ManualOutfit,WeaponPhoto,TryOn,Automatic,Crafting,Bathing,Transmog};
constexpr bool MayApplyLink(Action action) {return action==Action::ManualOutfit;}
}
