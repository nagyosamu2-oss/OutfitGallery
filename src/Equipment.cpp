#include "ClothingEditOpeningPolicy.h"
#include "EquipmentRemoval.h"
#include "AccessoryToggle.h"
#include "ItemIdentity.h"
#include "Presets.h"
#include "Diagnostics.h"
#include "ModelRefreshBatch.h"
#include "ManagedItems.h"
#include "UpgradeReproduction.h"
#include "MissingUpgradePolicy.h"
#include "AvailableEquipment.h"
#include "MissingEnchantmentPolicy.h"
#include "FollowerOutfits.h"
#include "EnchantmentSignature.h"
#include "PortableEnchantment.h"
#include <map>
#undef GetObject
namespace Gallery {
namespace {
std::string Kind(RE::TESBoundObject* o) {
    if (o->As<RE::TESObjectARMO>()) return "armor";
    if (o->As<RE::TESObjectWEAP>()) return "weapon";
    if (o->As<RE::TESAmmo>()) return "ammo";
    return {};
}
const RE::BGSEquipSlot* Slot(const std::string& hand) {
    if (hand.empty()) return nullptr;
    return RE::BGSDefaultObjectManager::GetSingleton()->GetObject<RE::BGSEquipSlot>(
        hand == "left" ? RE::DEFAULT_OBJECT::kLeftHandEquip : RE::DEFAULT_OBJECT::kRightHandEquip);
}
Item Encode(RE::TESBoundObject* obj, const std::string& hand) {
    auto* file = ItemOwner(obj);
    if (!file || (obj->GetFormID() >> 24) == 0xFF) throw std::runtime_error("Cannot save a dynamically generated item");
    // Strip the load index, including the ESL light-plugin index.
    const auto id = LocalFormID(obj->GetFormID());
    return {std::string(file->GetFilename()),id,obj->GetName() ? obj->GetName() : "",Kind(obj),hand};
}
}
std::vector<std::string> ResolvePresetDisplayNames(const Preset& p,std::vector<bool>* enchanted) {
    std::vector<std::string> result;result.reserve(p.items.size());
    if(enchanted) {enchanted->clear();enchanted->reserve(p.items.size());}
    for(const auto& item:p.items) {
        std::string name=item.name;
        auto* form=item.kind=="armor"?ResolveItem(item):nullptr;
        auto* object=form?form->As<RE::TESObjectARMO>():nullptr;
        if(enchanted)enchanted->push_back(!item.enchantment.empty() || item.preferred.custom || (object && object->formEnchanting));
        if(object && ValidSmithing(item.smithing.health)) {
            // Temporary display data: never mutate a live inventory extra list.
            RE::ExtraTextDisplayData display;
            const auto* text=display.GetDisplayName(object,item.smithing.health);
            if(text && *text)name=text;
        }
        result.push_back(std::move(name));
    }
    return result;
}
Preset AvailableEnchantmentPreset(RE::Actor* actor,const Preset& source,bool prefer,std::string* omitted) {
    if(!prefer || !RestoreSavedUpgrades())return source;
    if(!actor || !RE::TESDataHandler::GetSingleton())throw std::runtime_error("Equipment manager unavailable");
    return WithoutMissingEnchantments(source,[&](const Item& item) {
        auto* form=ResolveItem(item);auto* object=form?form->As<RE::TESBoundObject>():nullptr;
        // A usable identified original/retained reproduction needs no factory.
        if(object && FindSmithingInstance(actor,object,item.smithing,item.enchantment))return;
        try{ValidatePortableEnchantmentReferences(item.enchantment);}
        catch(const MissingEnchantmentReference& e) {
            SKSE::log::warn("OG-ENCHANT fallback without saved enchantment item={} plugin={} reason={}",item.name,item.plugin,e.what());throw;
        }
    },omitted);
}
Preset AvailableEquipmentPreset(const Preset& source,std::string* skipped) {
    if(!RE::TESDataHandler::GetSingleton())throw std::runtime_error("Equipment manager unavailable");
    return FilterUnavailableEquipment(source,[&](const Item& item)->std::optional<std::uint32_t> {
        auto* form=ResolveItem(item);
        if(!form) {
            // ResolveItem also rejects changed record types; do not silently
            // classify an existing incompatible record as a removed item.
            if(RE::TESDataHandler::GetSingleton()->LookupForm(item.localID,item.plugin))
                throw std::runtime_error("Missing or changed mod item: "+item.plugin+" / "+item.name);
            SKSE::log::info("OG-MISSING skip plugin={} localID={:06X} name={}",item.plugin,item.localID,item.name);return std::nullopt;
        }
        auto* armor=form->As<RE::TESObjectARMO>();
        if(!armor)throw std::runtime_error("Missing or changed mod item: "+item.plugin+" / "+item.name);
        const auto mask=armor->GetSlotMask().underlying();
        if((source.slotMask || source.accessories) && !(source.accessories && !mask) && !SlotFits(mask,source.slotMask))
            throw std::runtime_error("Item uses unselected slots: "+item.name);
        return mask;
    },skipped);
}
std::vector<std::uint32_t> ResolvePresetSlotsForEditing(const Preset& p,std::vector<bool>* missing) {
    if(p.weapons)throw std::runtime_error("Editing requires a full outfit preset.");
    if(p.slotMask || p.accessories) {
        auto masks=ResolvePresetSlots(p);if(missing)missing->assign(masks.size(),false);return masks;
    }
    auto* handler=RE::TESDataHandler::GetSingleton();
    if(!handler)throw std::runtime_error("Equipment manager unavailable");
    std::vector<std::uint32_t> masks;if(missing)missing->clear();
    for(const auto& item:p.items) {
        if(item.kind!="armor") {masks.push_back(0);if(missing)missing->push_back(false);continue;}
        auto* form=ResolveItem(item);auto* armor=form?form->As<RE::TESObjectARMO>():nullptr;
        if(!armor && handler->LookupForm(item.localID,item.plugin))
            throw std::runtime_error("Missing or changed mod item: "+item.plugin+" / "+item.name);
        masks.push_back(armor?armor->GetSlotMask().underlying():0);
        if(missing)missing->push_back(!armor);
    }
    return masks; // unknown masks stay unmodified in the saved full preset
}
std::vector<std::uint32_t> ResolvePresetSlots(const Preset& p) {
    auto* handler=RE::TESDataHandler::GetSingleton();
    if(!handler) throw std::runtime_error("Equipment manager unavailable");
    std::vector<std::uint32_t> masks;
    for(const auto& i:p.items) {
        if(i.kind!="armor") {masks.push_back(0); continue;} // Legacy weapon/ammo entries are never applied.
        auto* form=ResolveItem(i);
        auto* armor=form?form->As<RE::TESObjectARMO>():nullptr;
        if(!armor) throw std::runtime_error("Missing or changed mod item: "+i.plugin+" / "+i.name);
        const auto mask=armor->GetSlotMask().underlying();
        if((p.slotMask || p.accessories) && !(p.accessories && !mask) && !SlotFits(mask,p.slotMask)) throw std::runtime_error("Item uses unselected slots: "+i.name);
        masks.push_back(mask);
    }
    return masks;
}
Preset SnapshotEquipment(RE::Actor* actor, std::uint32_t slotMask, bool rememberEnchanted, bool rememberNames, bool allowBathingNude) {
    if (!actor) throw std::runtime_error("Target unavailable");
    Preset p;
    p.slotMask=slotMask;
    for (const auto& [obj, data] : actor->GetInventory()) {
        const auto& [count, entry] = data;
        if (!obj || count <= 0 || !entry || !entry->IsWorn() || !obj->As<RE::TESObjectARMO>()) continue;
        if(!slotMask && obj->As<RE::TESObjectARMO>()->IsShield())continue;
        if(slotMask) {
            const auto* armor=obj->As<RE::TESObjectARMO>();
            if(!armor || !SlotIntersects(armor->GetSlotMask().underlying(),slotMask)) continue;
            if(!SlotFits(armor->GetSlotMask().underlying(),slotMask)) throw std::runtime_error("Item uses unselected slots: "+std::string(obj->GetName()));
        }
        p.items.push_back(Encode(obj,""));
        if(rememberNames && cleanupCompatibility.load()) p.items.back().registeredName=CaptureRegisteredName(obj,data.second.get());
        if(rememberEnchanted && entry->extraLists) {
            RE::ExtraDataList* worn=nullptr; unsigned countWorn=0;
            for(auto* e:*entry->extraLists) if(e && (e->HasType<RE::ExtraWorn>() || e->HasType<RE::ExtraWornLeft>())) {worn=e; ++countWorn;}
            if(countWorn==1) {p.items.back().preferred=RememberEnchanted(actor,worn);p.items.back().smithing=RememberSmithing(actor,worn);p.items.back().enchantment=CapturePortableEnchantment(worn,obj);}
        }
    }
    if(p.items.empty()) {
        if(!allowBathingNude || slotMask) throw std::runtime_error("No equipped armor or clothing to save");
        p.bathingNude=true;
    }
    return p;
}
Preset SnapshotAccessories(RE::Actor* actor, bool rememberEnchanted, bool rememberNames) {
    if(!actor) throw std::runtime_error("Target unavailable");
    Preset p; p.accessories=true;
    for(const auto& [obj,data]:actor->GetInventory()) {
        if(!obj || data.first<=0 || !data.second || !data.second->IsWorn()) continue;
        const auto* armor=obj->As<RE::TESObjectARMO>();
        if(!armor) continue;
        const auto mask=armor->GetSlotMask().underlying();
        p.slotMask|=mask; p.items.push_back(Encode(obj,""));
        if(rememberNames && cleanupCompatibility.load()) p.items.back().registeredName=CaptureRegisteredName(obj,data.second.get());
        if(rememberEnchanted && data.second->extraLists) {
            RE::ExtraDataList* worn=nullptr; unsigned countWorn=0;
            for(auto* e:*data.second->extraLists) if(e && (e->HasType<RE::ExtraWorn>() || e->HasType<RE::ExtraWornLeft>())) {worn=e; ++countWorn;}
            if(countWorn==1) {p.items.back().preferred=RememberEnchanted(actor,worn);p.items.back().smithing=RememberSmithing(actor,worn);p.items.back().enchantment=CapturePortableEnchantment(worn,obj);}
        }
    }
    if(p.items.empty()) throw std::runtime_error("No equipped accessories to save.");
    return p;
}
Preset SnapshotForVerification(RE::Actor* actor,const Preset& target) {
    const bool wantsShield=std::any_of(target.items.begin(),target.items.end(),[](const auto& item){
        if(item.kind!="armor")return false;
        auto* form=ResolveItem(item);auto* armor=form?form->As<RE::TESObjectARMO>():nullptr;return armor && armor->IsShield();
    });
    const bool separateShield=wantsShield && (!target.slotMask || target.accessories);
    auto actual=SnapshotEquipment(actor,target.accessories?0:target.slotMask,false,false,separateShield);
    if(separateShield) {
        actual.bathingNude=false;
        if(auto* form=actor->GetEquippedObject(true))if(auto* armor=form->As<RE::TESObjectARMO>();armor && armor->IsShield())actual.items.push_back(Encode(armor,{}));
    }
    if(!target.accessories)return actual;
    const auto masks=ResolvePresetSlots(actual);
    Preset selected=target;selected.items.clear();
    for(std::size_t n=0;n<actual.items.size();++n) {
        const auto& item=actual.items[n];
        bool registered=false;
        for(const auto& expected:target.items) {
            Preset a,b;a.items={item};b.items={expected};
            if(SameEquipment(a,b)) {registered=true;break;}
        }
        if(AccessoryItemInScope(masks[n],target.slotMask,registered)) selected.items.push_back(item);
    }
    return selected;
}
namespace {
std::vector<std::uint32_t> AccessoryIDs(const Preset& p) {
    std::vector<std::uint32_t> ids;
    if(p.items.empty()) return ids;
    for(const auto& item:p.items) {
        auto* form=ResolveItem(item);
        auto* armor=form?form->As<RE::TESObjectARMO>():nullptr;
        if(!armor) throw std::runtime_error("Missing or changed mod item: "+item.plugin+" / "+item.name);
        ids.push_back(armor->GetFormID());
    }
    return ids;
}
std::vector<std::uint32_t> WornArmorIDs(RE::Actor* actor) {
    std::vector<std::uint32_t> ids;
    if(!actor) throw std::runtime_error("Target unavailable");
    for(const auto& [obj,data]:actor->GetInventory())
        if(obj && obj->As<RE::TESObjectARMO>() && data.first>0 && data.second && data.second->IsWorn()) ids.push_back(obj->GetFormID());
    return ids;
}
}
bool AccessoriesRemoved(RE::Actor* actor,const Preset& p) {
    const auto wanted=AccessoryIDs(AvailableEquipmentPreset(p)), worn=WornArmorIDs(actor);
    return std::none_of(wanted.begin(),wanted.end(),[&](auto id){return std::find(worn.begin(),worn.end(),id)!=worn.end();});
}
std::vector<RemovalItem> SnapshotRemovalEquipment(RE::Actor* actor) {
    std::vector<RemovalItem> rows;
    if(!actor) throw std::runtime_error("Target unavailable");
    for(const auto& [obj,data]:actor->GetInventory()) {
        auto* armor=obj?obj->As<RE::TESObjectARMO>():nullptr;
        if(armor && data.first>0 && data.second && data.second->IsWorn())
            rows.push_back({armor->GetFormID(),armor->GetSlotMask().underlying(),armor->GetName()?armor->GetName():""});
    }
    return rows;
}
namespace {
struct RemovalIdentity {std::uint16_t unique{};std::uint32_t base{};bool enchanted{};std::string signature;};
std::map<std::uint32_t,RemovalIdentity> removalIdentities;
std::uint32_t removalIdentityActor{};
}
void BeginRemovalEquipment(RE::Actor* actor) {
    removalIdentities.clear();removalIdentityActor=actor?actor->GetFormID():0;
    if(!actor) return;
    for(const auto& [obj,data]:actor->GetInventory()) {
        if(!obj || !obj->As<RE::TESObjectARMO>() || !data.second || !data.second->IsWorn()) continue;
        RemovalIdentity identity;
        if(data.second->extraLists) for(auto* e:*data.second->extraLists)
            if(e && (e->HasType<RE::ExtraWorn>() || e->HasType<RE::ExtraWornLeft>())) {
                if(auto* uid=e->GetByType<RE::ExtraUniqueID>()) {identity.unique=uid->uniqueID;identity.base=uid->baseID;}
                identity.enchanted=e->HasType<RE::ExtraEnchantment>();
                if(identity.enchanted) identity.signature=EnchantmentSignature(e);
                break;
            }
        removalIdentities[obj->GetFormID()]=std::move(identity);
    }
}
bool RestoreRemovalEquipment(RE::Actor* actor,std::uint32_t id) {
    if(!actor || actor->GetFormID()!=removalIdentityActor || !removalIdentities.contains(id)) return false;
    auto* armor=RE::TESForm::LookupByID<RE::TESObjectARMO>(id);
    auto* manager=RE::ActorEquipManager::GetSingleton();
    if(!armor || !manager) return false;
    const auto inventory=actor->GetInventory();const auto found=inventory.find(armor);
    if(found==inventory.end() || found->second.first<=0 || !found->second.second) return false;
    const auto& original=removalIdentities.at(id);
    RE::ExtraDataList* selected=nullptr;bool matched=false;int listed=0;
    if(found->second.second->extraLists) for(auto* e:*found->second.second->extraLists) if(e) {
        listed+=e->GetCount();
        auto* uid=e->GetByType<RE::ExtraUniqueID>();
        if(original.unique && (!uid || uid->uniqueID!=original.unique || uid->baseID!=original.base)) continue;
        if(e->HasType<RE::ExtraEnchantment>()!=original.enchanted) continue;
        if(original.enchanted && EnchantmentSignature(e)!=original.signature) continue;
        selected=e;matched=true;break;
    }
    if(!matched && (original.unique || original.enchanted || listed>=found->second.first)) return false;
    // Reject a new conflicting piece rather than displacing equipment added elsewhere.
    for(const auto& row:SnapshotRemovalEquipment(actor))
        if(row.id!=id && (row.slots&armor->GetSlotMask().underlying())) return false;
    manager->EquipObject(actor,armor,selected,1,nullptr,false,false,false,true);
    actor->Update3DModel();return true;
}
bool EquipmentIDsRemoved(RE::Actor* actor,const std::vector<std::uint32_t>& ids) {
    const auto worn=WornArmorIDs(actor);
    return std::none_of(ids.begin(),ids.end(),[&](auto id){return std::find(worn.begin(),worn.end(),id)!=worn.end();});
}
bool RemoveEquippedAccessories(RE::Actor* actor,const Preset& p) {
    return RemoveEquipmentIDs(actor,AccessoryIDs(AvailableEquipmentPreset(p)));
}
bool RemoveEquipmentIDs(RE::Actor* actor,const std::vector<std::uint32_t>& wanted) {

    if(!AccessoryToggle::Complete(wanted,WornArmorIDs(actor))) return false;
    auto* manager=RE::ActorEquipManager::GetSingleton();
    if(!manager) throw std::runtime_error("Equipment manager unavailable");
    // Fresh inventory per mutation: never reuse or traverse a destroyed extra list.
    for(auto id:wanted) {
        auto* armor=RE::TESForm::LookupByID<RE::TESObjectARMO>(id);
        if(!armor) throw std::runtime_error("Target unavailable");
        auto inventory=actor->GetInventory();
        const auto found=inventory.find(armor);
        if(found==inventory.end() || !found->second.second || !found->second.second->IsWorn()) continue;
        RE::ExtraDataList* worn=nullptr;
        if(found->second.second->extraLists)
            for(auto* extra:*found->second.second->extraLists)
                if(extra && (extra->HasType<RE::ExtraWorn>() || extra->HasType<RE::ExtraWornLeft>())) {worn=extra;break;}
        manager->UnequipObject(actor,armor,worn,1,nullptr,false,false,false,true);
    }
    actor->Update3DModel();
    return true;
}
void RefreshFollowerAfterAccessoryRemoval(RE::Actor* actor) {
    if(WornArmorIDs(actor).empty()) ReleaseFollowerOutfit(actor);
    else RefreshFollowerOutfit(actor);
}
std::string VerifyPreferredEquipment(RE::Actor* actor,const Preset& p) {
    if(!RestoreSavedUpgrades())return {};
    if(!actor || actor->GetFormID()!=0x14 || !std::any_of(p.items.begin(),p.items.end(),[](const Item& i){return i.preferred.custom;})) return {};
    const auto inventory=actor->GetInventory(); std::string missing;
    for(const auto& item:p.items) {
        if(!item.preferred.custom) continue;
        if(!item.enchantment.empty()) {
            auto* form=ResolveItem(item);auto* obj=form?form->As<RE::TESBoundObject>():nullptr;
            const auto id=FindSmithingInstance(actor,obj,item.smithing,item.enchantment);
            const auto found=inventory.find(obj);bool worn=false;
            if(id && found!=inventory.end() && found->second.second && found->second.second->extraLists)
                for(auto* extra:*found->second.second->extraLists)if(extra)if(const auto* uid=extra->GetByType<RE::ExtraUniqueID>())
                    if(uid->baseID==actor->GetFormID() && uid->uniqueID==id && (extra->HasType<RE::ExtraWorn>() || extra->HasType<RE::ExtraWornLeft>()))worn=true;
            if(!worn){if(!missing.empty())missing+=", ";missing+=item.name;}
            continue;
        }
        auto* form=ResolveItem(item);
        auto* obj=form?form->As<RE::TESBoundObject>():nullptr;
        const auto found=inventory.find(obj);
        std::vector<PreferredCandidate> candidates; std::vector<bool> worn;
        if(found!=inventory.end() && found->second.first>0 && found->second.second && found->second.second->extraLists)
            for(auto* e:*found->second.second->extraLists) if(e) {
                auto* uid=e->GetByType<RE::ExtraUniqueID>();
                candidates.push_back({uid?uid->uniqueID:std::uint16_t{},uid && uid->baseID==0x14,e->HasType<RE::ExtraEnchantment>(),e->GetCount(),item.preferred.signature.empty()?std::string{}:EnchantmentSignature(e)});
                worn.push_back(e->HasType<RE::ExtraWorn>() || e->HasType<RE::ExtraWornLeft>());
            }
        const auto index=FindPreferred(item.preferred,PreferredScope(item.preferred.id),candidates);
        const bool equipped=index>=0 && worn[index];
        if(!equipped) {if(!missing.empty()) missing+=", "; missing+=item.name;}
    }
    return missing.empty()?std::string{}:" Registered enchantment not restored: "+missing;
}
std::string ApplyEquipment(RE::Actor* actor, const Preset& source, bool addMissing, bool preferEnchanted,
    const std::function<bool()>& mayMutate,bool removeUnspecifiedShield,bool editableClothingOnly) {
    if(actor && actor->GetFormID()!=0x14)
        GALLERY_DIAG("OG-ARRIVAL-DIAG og-apply-enter tick={} actor={:08X} photo={} preset={}",GetTickCount64(),actor->GetFormID(),source.photo,source.name);
    if(source.weapons)throw std::runtime_error("Use weapon-set equipment path");
    if(source.bathingNude) throw std::runtime_error("This undressed preset is for the Bathing appearance slot only.");
    const auto checkDeadline=[&] {
        if(mayMutate && !mayMutate())
            throw std::runtime_error("Crafting menu or scene started during equipment preparation; stopped until next use");
    };
    checkDeadline();
    const bool compatibility=cleanupCompatibility.load(); // snapshot for the whole transaction
    CleanupTiming timing{"apply"};
    EquipTiming performance{"apply-equipment"};
    GALLERY_DIAG("OG-DIAG apply preset={} photo={} actor={:08X} compatibility={} addMissing={} preferEnchanted={}",source.name,source.photo,actor?actor->GetFormID():0,compatibility,addMissing,preferEnchanted);
    if(source.exchangeSlots && !*source.exchangeSlots && source.exchangeSlotless.empty()) return "No exchange slots selected. Equipment unchanged.";
    std::string skipped;
    auto p=editableClothingOnly && source.items.empty()?ClothingPreset(source):AvailableEquipmentPreset(source,&skipped);
    const bool reproduce=RestoreSavedUpgrades();
    if(p.items.empty() && !(editableClothingOnly && source.items.empty())) throw std::runtime_error("No equipped armor or clothing to save");
    BeginManagedAddition(actor);
    auto* manager = RE::ActorEquipManager::GetSingleton();
    auto* handler = RE::TESDataHandler::GetSingleton();
    if (!actor || !manager || !handler) throw std::runtime_error("Equipment manager unavailable");
    std::string omitted;
    p=AvailableEnchantmentPreset(actor,p,preferEnchanted,&omitted);
    if(!reproduce)for(auto& item:p.items)if(ValidSmithing(item.smithing.health) || !item.enchantment.empty()) {
        auto* form=ResolveItem(item);auto* object=form?form->As<RE::TESBoundObject>():nullptr;
        // Preserve a known owned original or retained/generated copy. Only a
        // missing recipe is replaced with base-property generation in this local copy.
        const auto existing=FindSmithingInstance(actor,object,item.smithing,preferEnchanted?item.enchantment:std::string{});
        UseBasePropertiesIfMissing(item,existing!=0);
    }
    std::vector<std::pair<RE::TESBoundObject*,const RE::BGSEquipSlot*>> resolved;
    std::map<RE::TESBoundObject*,int> needed;
    std::uint32_t resolvedMask=0;
    // Resolve every item before changing inventory or removing any equipment.
    for (const auto& i : p.items) {
        auto* form = ResolveItem(i);
        auto* obj = form ? form->As<RE::TESBoundObject>() : nullptr;
        if (!obj || Kind(obj) != i.kind) throw std::runtime_error("Missing or changed mod item: " + i.plugin + " / " + i.name);
        if(editableClothingOnly && (!obj->As<RE::TESObjectARMO>() || !ClothingEditOpeningVisualMask(obj->As<RE::TESObjectARMO>()->GetSlotMask().underlying()))) throw std::runtime_error("Item is outside editable clothing scope");
        if(p.slotMask || p.accessories) {
            const auto* armor=obj->As<RE::TESObjectARMO>();
            if(!armor || (!(p.accessories && !armor->GetSlotMask().underlying()) && !SlotFits(armor->GetSlotMask().underlying(),p.slotMask))) throw std::runtime_error("Item uses unselected slots: "+i.name);
            resolvedMask|=armor->GetSlotMask().underlying();
        }
        auto* slot = Slot(i.hand);
        if (!i.hand.empty() && !slot) throw std::runtime_error("Hand equip slot unavailable");
        GALLERY_DIAG("OG-DIAG resolve plugin={} localID={:06X} form={:08X} name={}",i.plugin,i.localID,obj->GetFormID(),i.name);
        resolved.emplace_back(obj,slot); ++needed[obj];
    }
    if(p.accessories && resolvedMask!=p.slotMask) throw std::runtime_error("Accessory slots changed. Register this set again.");
    auto inventory = actor->GetInventory();
    const bool hasSmithing=std::any_of(p.items.begin(),p.items.end(),[&](const Item& i){return ValidSmithing(i.smithing.health) || (preferEnchanted && !i.enchantment.empty());});
    std::map<RE::TESBoundObject*,std::uint16_t> smithingIDs;
    std::set<RE::TESBoundObject*> smithingForms;
    if(hasSmithing) for(std::size_t n=0;n<p.items.size();++n) if(ValidSmithing(p.items[n].smithing.health) || (preferEnchanted && !p.items[n].enchantment.empty())) {
        smithingForms.insert(resolved[n].first);
        const auto id=FindSmithingInstance(actor,resolved[n].first,p.items[n].smithing,preferEnchanted?p.items[n].enchantment:std::string{});
        if(id) smithingIDs[resolved[n].first]=id;
        if(!id && !addMissing) throw std::runtime_error(preferEnchanted && !p.items[n].enchantment.empty()?
            "Registered enchanted item is missing; enable Add missing base items to reproduce it":
            "Registered smithing item is missing; enable Add missing base items to reproduce it");
    }
    // The selected preset wins slot conflicts. An overlapping worn armor piece
    // is removed as a whole, even when it also occupies slots outside this scope.
    // Incoming items still must fit the saved scope (validated above).
    for (const auto& [obj, count] : needed) {
        const auto found = inventory.find(obj);
        const auto owned = found == inventory.end() ? 0 : std::max(0,found->second.first);
        if (owned < count && !addMissing) throw std::runtime_error("Not owned: " + std::string(obj->GetName()) + ". Enable Add missing base items for a new game.");
    }
    for (const auto& [obj, count] : needed) {
        const auto found = inventory.find(obj);
        const auto owned = found == inventory.end() ? 0 : std::max(0,found->second.first);
        GALLERY_DIAG("OG-DIAG inventory form={:08X} owned={} needed={}",obj->GetFormID(),owned,count);
        const bool smithing=hasSmithing && smithingForms.contains(obj);
        if(owned<count && !smithing) {
            checkDeadline();
            if(mayMutate) SKSE::log::info("OG-CRAFT generate form={:08X} count={} name={}",obj->GetFormID(),count-owned,obj->GetName());
            RegisteredName name;
            if(compatibility && owned==0 && count==1) {
                for(std::size_t n=0;n<resolved.size();++n) if(resolved[n].first==obj) name=p.items[n].registeredName;
            }
            AddManagedItems(actor,obj,count-owned,owned==0,name);
        }
    }
    if(hasSmithing) for(std::size_t n=0;n<p.items.size();++n) if(ValidSmithing(p.items[n].smithing.health) || (preferEnchanted && !p.items[n].enchantment.empty())) {
        checkDeadline();
        if(!smithingIDs.contains(resolved[n].first)) smithingIDs[resolved[n].first]=PrepareSmithingInstance(actor,resolved[n].first,p.items[n].smithing,addMissing && reproduce,preferEnchanted?p.items[n].enchantment:std::string{});
    }
    checkDeadline();
    if(compatibility) ObserveGeneratedItems(actor);
    // Crafting can now generate items. Do not reuse pre-add extra-list pointers.
    if(mayMutate || hasSmithing) inventory=actor->GetInventory();
    checkDeadline();
    performance.Mark("resolve-and-generate");
    // Use each worn instance when unequipping; never destroy inventory items.
    for (const auto& [obj,data] : inventory) {
        const auto& entry = data.second;
        if (!obj || !entry || !entry->extraLists || !obj->As<RE::TESObjectARMO>()) continue;
        if(editableClothingOnly && !ClothingEditOpeningVisualMask(obj->As<RE::TESObjectARMO>()->GetSlotMask().underlying()))continue;
        if(obj->As<RE::TESObjectARMO>()->IsShield() && !p.slotMask && !p.accessories) {
            // Only the explicit manual full-outfit caller opts in. No inventory
            // removal: the existing worn-instance unequip and model refresh suffice.
            if(!removeUnspecifiedShield || actor->GetFormID()!=0x14 || p.exchangeSlots || needed.contains(obj))continue;
            SKSE::log::info("OG-WEAPON manual outfit unequips unspecified shield form={:08X}",obj->GetFormID());
        }
        if(p.slotMask || p.accessories) {
            const auto* armor=obj->As<RE::TESObjectARMO>();
            if(!armor || !(p.accessories?AccessoryItemInScope(armor->GetSlotMask().underlying(),p.slotMask,needed.contains(obj)):ReplaceWornForScope(armor->GetSlotMask().underlying(),p.slotMask))) continue;
        }
        for (auto* extra : *entry->extraLists) {
            if (!extra) continue;
            const bool right = extra->HasType<RE::ExtraWorn>();
            const bool left = extra->HasType<RE::ExtraWornLeft>();
            if(right || left) checkDeadline();
            if (right) manager->UnequipObject(actor,obj,extra,1,obj->As<RE::TESObjectWEAP>() ? Slot("right") : nullptr,false,false,false,true);
            // The first unequip may destroy its extra list; do not reuse that
            // pointer if an instance happened to carry both worn markers.
            if (left) {
                checkDeadline();
                manager->UnequipObject(actor,obj,right ? nullptr : extra,1,obj->As<RE::TESObjectWEAP>() ? Slot("left") : nullptr,false,false,false,true);
            }
        }
    }
    performance.Mark("unequip");
    const bool search=preferEnchanted && actor->GetFormID()==0x14 && std::any_of(p.items.begin(),p.items.end(),[](const Item& i){return i.preferred.custom;});
    // Unequip may destroy/rebuild extra lists. Obtain fresh entries only AFTER
    // all unequips; never carry an ExtraDataList pointer across those mutations.
    std::string missing;
    if(search || hasSmithing) {
        auto fresh=actor->GetInventory();
        for(std::size_t n=0;n<resolved.size();++n) {
            const auto [obj,slot]=resolved[n]; auto* selected=static_cast<RE::ExtraDataList*>(nullptr);
            const auto& pref=p.items[n].preferred;
            if(smithingIDs.contains(obj)) {
                // Each earlier equip may rebuild extra lists; reacquire only this form.
                auto smithingInventory=actor->GetInventory([obj](RE::TESBoundObject& candidate){return &candidate==obj;});
                const auto found=smithingInventory.find(obj);unsigned matches{};
                if(found!=smithingInventory.end() && found->second.first>0 && found->second.second && found->second.second->extraLists)
                    for(auto* extra:*found->second.second->extraLists) if(extra) {
                        const auto* uid=extra->GetByType<RE::ExtraUniqueID>();
                        if(uid && uid->baseID==actor->GetFormID() && uid->uniqueID==smithingIDs.at(obj)) {selected=extra;++matches;}
                    }
                if(matches!=1 || !selected || selected->GetCount()!=1) throw std::runtime_error("Smithing identity changed while equipping; stopped");
            } else if(search && pref.custom) {
                std::vector<PreferredCandidate> candidates; std::vector<RE::ExtraDataList*> lists;
                const auto found=fresh.find(obj);
                if(found!=fresh.end() && found->second.first>0 && found->second.second && found->second.second->extraLists) {
                    for(auto* e:*found->second.second->extraLists) if(e) {
                        auto* uid=e->GetByType<RE::ExtraUniqueID>();
                        candidates.push_back({uid?uid->uniqueID:std::uint16_t{},uid && uid->baseID==0x14,e->HasType<RE::ExtraEnchantment>(),e->GetCount(),pref.signature.empty()?std::string{}:EnchantmentSignature(e)}); lists.push_back(e);
                    }
                }
                const auto index=FindPreferred(pref,PreferredScope(pref.id),candidates);
                if(index>=0) {selected=lists[index];}
                else {if(!missing.empty()) missing+=", "; missing+=p.items[n].name;}
            }
            checkDeadline();
            manager->EquipObject(actor,obj,selected,1,slot,false,false,false,true);
        }
    } else {
        for (const auto& [obj,slot] : resolved) {
            checkDeadline();
            manager->EquipObject(actor,obj,nullptr,1,slot,false,false,false,true);
        }
    }
    performance.Mark("equip");
    TrackNewManagedItems(actor,compatibility);
    performance.Mark("track-generated");
    // Keep immediate refresh for ordinary outfits. A manual full outfit with
    // a linked shield completes the same refresh after its shield delta instead.
    const bool deferred=ModelRefreshBatch::Request(actor,[&]{actor->Update3DModel();});
    GALLERY_DIAG("OG-PERF outfit-model-refresh deferred={}",deferred);
    performance.Mark(deferred?"model-refresh-deferred":"model-refresh");
    if(actor->GetFormID()!=0x14)
        GALLERY_DIAG("OG-ARRIVAL-DIAG og-apply-return tick={} actor={:08X}",GetTickCount64(),actor->GetFormID());
    return "Equip requests sent: " + p.name + ". Check the preview."+(missing.empty()?std::string{}:" Registered enchantment not restored: "+missing)+(skipped.empty()?std::string{}:" Skipped unavailable equipment: "+skipped)+(omitted.empty()?std::string{}:" Saved enchantment omitted: "+omitted);
}
}

namespace Gallery {
void RememberSelectedEnchanted(RE::Actor* actor,Preset& selected,bool remember) {
    if(!actor) throw std::runtime_error("Target unavailable");
    const auto inventory=actor->GetInventory();
    for(auto& item:selected.items) {
        auto* form=ResolveItem(item);
        auto* object=form?form->As<RE::TESObjectARMO>():nullptr;
        const auto found=object?inventory.find(object):inventory.end();
        if(found==inventory.end() || found->second.first<=0 || !found->second.second || !found->second.second->IsWorn())
            throw std::runtime_error("Worn equipment changed. Reopen the editor.");
        auto* entry=found->second.second.get();
        item.preferred={};item.smithing={};item.enchantment.clear();
        if(entry->extraLists) {
            RE::ExtraDataList* worn=nullptr;unsigned count=0;
            for(auto* extra:*entry->extraLists) if(extra && (extra->HasType<RE::ExtraWorn>() || extra->HasType<RE::ExtraWornLeft>())) {worn=extra;++count;}
            if(count!=1) throw std::runtime_error("Worn equipment identity is ambiguous.");
            if(remember) {item.preferred=RememberEnchanted(actor,worn);item.smithing=RememberSmithing(actor,worn);item.enchantment=CapturePortableEnchantment(worn,object);}
            else if(worn->HasType<RE::ExtraEnchantment>()) {item.preferred.custom=true;item.preferred.signature=EnchantmentSignature(worn);}
        }
    }
}
}
