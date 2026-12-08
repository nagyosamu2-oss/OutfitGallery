#pragma once
#include "Presets.h"
#include "AppearanceSuspend.h"
namespace Gallery {
// Appearance state is saved per actor in the existing SKSE co-save section.
void SaveTransmog(SKSE::SerializationInterface*);
bool LoadTransmog(SKSE::SerializationInterface*,std::uint32_t,std::uint32_t,std::uint32_t);
void ResetTransmogPersistence();
void StartTransmogRestore();
bool PlayerTransmogMode();
bool PlayerTransmogAutoOwned();
void RestorePlayerTransmogMode(bool,bool);
bool InstallTransmog();
bool TransmogAvailable();
std::string TransmogUnavailableReason(bool japanese);
bool TransmogActive(std::uint32_t id=0x14);
bool FollowerTransmogMode(std::uint32_t);
bool FollowerTransmogModeForBackup(std::uint32_t); // includes co-save mode awaiting actor restore
void SetFollowerTransmogMode(RE::Actor*,bool);
void SetTransmogAutoOwned(RE::Actor*,bool);
std::vector<std::uint32_t> TransmogAutoOwnedActors();
void ClearActorTransmog(RE::Actor*,bool refresh=true);
void ClearAllTransmog();
bool BodyEquipmentPauseRequested(RE::Actor*,bool preview=false); // game-thread actual slot32, optional setting
bool BathingBlocksEquipment(RE::Actor*); // game-thread only, includes settling delay
void ResetBathingRecovery();
void SetActorAppearancePaused(RE::Actor*,AppearancePauseReason,bool);
bool TransmogMaintenanceDue();
// Transient full-body appearance, never equipment or serialized logical look.
void SetBathingTransmog(const Preset*,RE::Actor*);
void ApplyTransmog(const Preset&,RE::Actor* actor=nullptr,bool tryOn=false);
bool EndTransmogTryOn(RE::Actor*);
bool TransmogTryOnActive(std::uint32_t actorID);
std::optional<Preset> GetTransmogTryOnPreset(RE::Actor*);
// Game-thread editor transaction. Cancel restores the exact logical look,
// including partial scopes and an existing random try-on's original snapshot.
Preset BeginClothingEdit(RE::Actor*);
void ApplyClothingEdit(const Preset&,RE::Actor*);
// No argument resolves the original transaction actor's handle, never the player.
void CancelClothingEdit(RE::Actor* actor=nullptr);
void CommitClothingEdit(RE::Actor*,bool appearanceOnly=true);
bool ClothingEditActive();
std::optional<Preset> GetEditedClothingPreset(RE::Actor*);
// nullopt: body is not controlled by appearance; 0: body was explicitly removed.
std::optional<std::uint32_t> AppearanceBodyArmorID(RE::Actor*);
bool RemoveEquippedAccessoryAppearance(const Preset&,RE::Actor*);
// Game-thread read only. Copy numeric identities; never expose armor pointers to UI.
std::vector<std::uint32_t> VisibleAccessoryArmorIDs(RE::Actor*);
void ClearTransmog(bool refresh=true);
void BeginTransmogDiagnostic(const Preset&,bool transmog);
void TickTransmogDiagnostic();
}
