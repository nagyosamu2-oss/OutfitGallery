#pragma once
#include "Presets.h"
#include "WeaponSnapshotPolicy.h"
namespace SKSE {class SerializationInterface;}
namespace Gallery {
Preset SnapshotWeapons(RE::Actor*,bool allowEmpty=false,bool automaticCombat=false,bool includeMagic=false,bool includeVoice=false,WeaponSnapshotPolicy::Purpose purpose=WeaponSnapshotPolicy::Purpose::RecoverableOriginal);
void ValidateOwnedWeapons(RE::Actor*,const Preset&);
void ValidateWeaponSelection(RE::Actor*,const Preset&,bool allowGeneration,bool automaticCombat=false,bool replenishAmmo=false);
bool WeaponPreviewProtectsItem(std::uint32_t owner,std::uint32_t form,std::uint16_t id);
void PreserveAutomaticHeldItems(Preset&);
Preset PrepareLinkedWeapons(Preset& clothing,const Preset& weapons);
void ApplyWeaponSet(RE::Actor*,const Preset&,bool allowGeneration=false,bool automaticCombat=false,bool* manualRemoval=nullptr,bool manualOutfitCombat=false,bool replenishAmmo=false); // non-null opts manual photo selection into exact-set toggle
void CancelOutfitWeaponReturn();
void BeginOutfitWeaponReturn(RE::Actor*,bool linked,bool enabled,bool combatTarget=false);
void FinishOutfitWeaponReturn(RE::Actor*,bool combatTarget=false);
std::string RestoreOutfitWeaponReturn(RE::Actor*,bool combatTarget=false);
void ClearHeldWeapons(RE::Actor*); // explicit manual normal full outfit without linked weapons
void LogWeaponModels(RE::Actor*,const char* phase);
std::optional<Preset> DrawTryOnWeapons(RE::Actor*,const std::string&,const std::string&);
void BeginWeaponPreview(RE::Actor*,const Preset&);
void PrepareWeaponPreview(RE::Actor*);
void UpdateWeaponPreviewModels(RE::Actor*);
void RestoreWeaponPreview(RE::Actor*);
void CommitWeaponPreview();
bool WeaponPreviewActive();
void ResetWeaponPreview();
void TickWeaponRecovery();
bool WeaponRecoveryDue();
void SaveWeaponPreview(SKSE::SerializationInterface*);
bool LoadWeaponPreview(SKSE::SerializationInterface*,std::uint32_t,std::uint32_t,std::uint32_t);
}
