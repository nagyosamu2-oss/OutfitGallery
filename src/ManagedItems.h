#pragma once
#include "PreferredItem.h"
#include "Smithing.h"
#include "RegisteredName.h"
namespace Gallery {
float ReadSmithingQuality(RE::ExtraDataList*);
SmithingRecipe RememberSmithing(RE::Actor*,RE::ExtraDataList*);
std::uint16_t FindSmithingInstance(RE::Actor*,RE::TESBoundObject*,const SmithingRecipe&,const std::string& enchantment={});
std::uint16_t PrepareSmithingInstance(RE::Actor*,RE::TESBoundObject*,const SmithingRecipe&,bool allowGeneration,const std::string& enchantment={});
std::uint16_t PrepareWeaponSmithingInstance(RE::Actor*,RE::TESBoundObject*,float health);
std::uint16_t PrepareWeaponPairInstance(RE::Actor*,RE::TESBoundObject*,float health,int expectedOwned);
PreferredItem RememberOwnedInstance(RE::Actor*,RE::ExtraDataList*);
PreferredItem RememberEnchanted(RE::Actor*, RE::ExtraDataList*);
std::uint64_t PreferredScope(std::uint16_t id);
void InitializeManagedItems();
void RegisterManagedItemEvents();
void ResetTransferObservations(); // diagnostic session reset, no inventory mutation
void BeginManagedAddition(RE::Actor*);
void AddManagedItems(RE::Actor*, RE::TESBoundObject*, int count, bool previouslyAbsent, const RegisteredName& name={});
RegisteredName CaptureRegisteredName(RE::TESBoundObject*, RE::InventoryEntryData*);
void ObserveGeneratedItems(RE::Actor*); // game thread, once after additions, before equip
void TrackNewManagedItems(RE::Actor*, bool compatibility=false, bool weaponDiagnostics=false);
bool HasManagedItemClaim(RE::Actor*,RE::TESBoundObject*);
bool HasManagedInstanceClaim(RE::Actor*,RE::TESBoundObject*,std::uint16_t id);
void ReclaimManagedItems(RE::Actor*,bool reclaimShields=true); // game thread, only after a verified successful change
}
