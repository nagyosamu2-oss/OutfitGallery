#include "PreviewFocus.h"
#include "ClothingConfirmHold.h"
#include "ClothingModelNavigation.h"
#include "ClothingPanelAccess.h"
#include "SmoothCamHandshake.h"
#include "GallerySearch.h"
#include "ClothingCandidateFilter.h"
#include "ClothingSort.h"
#include "ClothingHoverPreview.h"
#include "ManualClothingPolicy.h"
#include "CapturedPhotoFeedback.h"
#include "PreviewStickOrbit.h"
#include "GalleryToolbarNavigation.h"
#include "ClothingPickerInteraction.h"
#include "FirstUseNavigation.h"
#include "ClothingCandidateSources.h"
#include "ClothingNameSearch.h"
#include "EditorPreferences.h"
#include "ClothingEditorPadState.h"
#include "ClothingEditorActions.h"
#include "ClothingWornSelection.h"
#include "ClothingRecentSelection.h"
#include "EditorMenuVisibility.h"
#include "WorldModelPreview.h"
#include "WorldModelThumbnails.h"
#include "ModelThumbnailPolicy.h"
#include "PointerPositionScope.h"
#include "EquipmentRemoval.h"
#include "AccessoryToggle.h"
#include "AccessoryPhotoFeedback.h"
#include "ItemIdentity.h"
#include "Transmog.h"
#include "Weapons.h"
#include "WeaponAssignment.h"
#include "WeaponAssignmentLayout.h"
#include <cstdio>
#include "WeaponPolicy.h"
#include "LauncherCatalogFilter.h"
#include "TransmogRuntime.h"
#include "TransmogIdentity.h"
#include <random>
#include <tuple>
#include "RandomTryOnNames.h"
#include "RandomTryOnColors.h"
#include "TryOnHeadPolicy.h"
#include "EquipmentPluginCatalog.h"
#include "TryOnCustomization.h"
#include "ClothingEditHistory.h"
#include "ClothingEditorState.h"
#include "ClothingPhotoCache.h"
#include "ClothingPickerPolicy.h"
#include "PresetNameLayout.h"
#include <d3d11.h>
#include <wrl/client.h>
#include "Capture.h"
#include "PhotoUpdate.h"
#include "ExternalTranslation.h"
#include "TranslationKeys.h"
#include "VariationGroups.h"
#include "VariationStripLayout.h"
#include <fstream>
#include "PreviewLayout.h"
#include "GalleryLayout.h"
#include "UiScale.h"
#include "MissingPresetCheck.h"
#include "Presets.h"
#include "LibraryReadCache.h"
#include "WeaponDisplaySettings.h"
#include "PoseDisplaySettings.h"
#include "PoseTabs.h"
#include "GalleryOrganize.h"
#include "PresetEditing.h"
#include "ManagedItems.h"
#include "Diagnostics.h"
#include "StudioDiagnosticState.h"
#include "ModelRefreshBatch.h"
#include "UpgradeReproduction.h"
#include "FollowerOutfits.h"
#include "FollowerAutoOutfits.h"
#include "FollowerAutoState.h"
#include "FollowerAutoAssignments.h"
#include "AutoOutfitPolicy.h"
#include "AutoRandom.h"
#include "SurvivalColdRegion.h"
#include "CraftSession.h"
#include "GuildLocationRules.h"
#include "SceneSuspendPolicy.h"
#include "ActivePluginLookup.h"
#include "StudioSafety.h"
#include "PhotoPause.h"
#include "PosePresets.h"
#include "PhotoLightingSession.h"
#include "PhotoBackdrop.h"
#include "PhotoScenePresets.h"
#include "PosePanelNotice.h"
#include "PhotoEffects.h"
#include "PhotoLightingLayout.h"
#include "PreviewPauseGesture.h"
#include "StudioMovement.h"
#include "HoldButton.h"
#include "WeaponLauncherSettings.h"
#include "LauncherSpellIcon.h"
#include "WeaponRegistrationPolicy.h"
#include "HotkeyChord.h"
#include "SubkeyChord.h"
#pragma warning(push)
#pragma warning(disable: 4099 5054)
#include "SKSEMenuFramework.h"
#include "SmoothCamAPI.h"
#pragma push_macro("GetModuleHandle")
#undef GetModuleHandle
#define GetModuleHandle GetModuleHandleA
#include "TrueDirectionalMovementAPI.h"
#pragma pop_macro("GetModuleHandle")
#pragma warning(pop)

using namespace REL::literals;
SKSEPluginInfo(
    .Version = "2.6.6.0"_v,
    .Name = "OutfitGallery",
    .Author = "Outfit Gallery contributors",
    // SKSE's final component is the store identifier: GOG is 1, not 0.
    // RuntimeVersion() retains it; the load guard below uses this same list.
    .RuntimeCompatibility = { "1.5.97.0"_v, "1.6.353.0"_v, "1.6.640.0"_v, "1.6.1130.0"_v, "1.6.1170.0"_v, "1.6.1179.1"_v, "1.7.104.0"_v, "0.0.0.0"_v }
)

namespace Gallery {
namespace UI = ImGuiMCP;
#include "UiScaleScope.inc"
#include "Localization.inc"
SKSEMenuFramework::Model::WindowInterface* window{};
SKSEMenuFramework::Model::WindowInterface* noticeWindow{};
std::atomic<ULONGLONG> noticeUntil{};
std::atomic<bool> noticeCompact{};
std::string noticeText; // protected by statusMutex; independent from later success-status updates
SmoothCamAPI::IVSmoothCam3* smooth{};
TDM_API::IVTDM2* tdm{};
std::atomic<bool> active{}, ready{}, pending{}, captureRequested{};
std::atomic<unsigned> command{}, epoch{};
std::atomic<unsigned> studioOpenSerial{};
std::atomic<bool> clothingEditorInput{},clothingEditorBackRequested{},clothingEditorKeyboardBackRequested{};
std::atomic<bool> upscalerCompatibility{}; // persisted option, applied on the next open
// Requests cross from render UI to the existing game-thread tick.
std::atomic<bool> photoPauseRequested{}, photoTimeFrozen{}, photoPauseOwned{};
std::atomic<bool> showPosePresets{};
PhotoPause photoPause; // game-thread only; never persisted
PhotoLighting::Session photoLighting;
PhotoBackdrop::Session photoBackdrop;
PhotoEffects::Session photoEffects;
PhotoLighting::CaptureGate photoBackdropCapture;
PhotoLighting::CaptureGate photoEffectsCapture;
PhotoLighting::CaptureGate photoLightingCapture;
std::atomic<bool> showPhotoLighting{};
std::atomic<bool> showPhotoEffects{}, focusPhotoEffects{};
unsigned captureDelay{}; // render-thread only, lets the last camera edit reach the game
const StudioSettings initialCamera{};
std::string startupTab=initialCamera.startupTab;
std::atomic<float> distance{initialCamera.distance}, height{initialCamera.height}, orbit{initialCamera.orbit}, pitch{initialCamera.pitch}, fov{initialCamera.fov}, lateral{initialCamera.lateral}, elevation{initialCamera.elevation};
bool showNames=true, showCounts=false;
int presetNameLines=0;bool editorShowNames=false,editorModelImages=false;int editorModelColumns=6,editorModelNameLines=2;
bool compactGallery{}, compactOrganizeRequested{};
bool showEquipmentTools{true};
// Manual and automatic player outfits share the per-save appearance mode.
float uiZoom=1.f;
float uiBackgroundOpacity=-1.f; // negative follows the framework theme
bool hoverVariations=false; // renderer preference: click to expand by default
bool addMissing{true}, showCameraSettings{}; std::atomic<bool> preferEnchanted{true}; std::string enchantNotice,weaponReturnNotice;
std::atomic<bool> fullOutfitToggle{};
std::atomic<bool> keepTransmogOnEquip{};
std::atomic<bool> removeUnspecifiedShield{true};
std::atomic<bool> clearUnlinkedWeapons{true};
std::atomic<bool> clearUnspecifiedSpells{true};
std::atomic<bool> replenishWeaponAmmo{};
bool tryOnFillSlots{},tryOnMixColors{},tryOnWithWeapons{},tryOnRandomHead{}; // renderer preferences, loaded at startup
std::atomic<bool> pauseForBathing{true},pauseWhenBodyUnequipped{};
bool invertPadY{},invertMouseY{true},editorIncludeWigs{},editorRaceOnly{true},editorExcludeOfficial{};
std::uint32_t editorWigSlots{DefaultEditorWigSlots};
std::vector<std::string> favoritePlugins;
std::atomic<float> bathingRecoverySeconds{1.5f};
std::atomic<bool> detachedPreview{}, cameraCentered{}, followerTargeting{true};
RE::ActorHandle studioActor, verificationActor; // game-thread only, never raw retained pointers
std::atomic<bool> followerMaintained{};
float targetHeading{}; // follower camera does not chase idle turning
std::string studioActorName; // statusMutex, copied for UI
std::atomic<bool> studioFollower{};
std::atomic<std::uint32_t> studioActorID{};
std::array<float,4> previewRect{.54f,.08f,.45f,.84f};
bool resetPreviewRect=true;
unsigned previewSettled{}; // render-thread only
std::atomic<std::uint32_t> partialSlots{0x1803};
std::optional<Preset> revealAfterSave; // guarded by presetsMutex
bool portraitThumbnails=false, thumbnailModeChanged=false, layoutButtonFocused=false;
float thumbnailVisibleWidth=1.f;
int gridColumns=3; // render thread after initialization
std::string galleryCategory;
WeaponDisplaySettings weaponDisplay,savedWeaponDisplay;
PoseDisplay::Settings poseDisplay{false,3},savedPoseDisplay{false,3};
bool poseDisplayLayoutChanged=true; // render thread, independent scroll/layout reset
const std::filesystem::path weaponDisplayFile="Data/SKSE/Plugins/OutfitGallery/WeaponDisplay.txt";
bool GalleryWeaponView();
bool& GalleryPortrait(){return showPosePresets?poseDisplay.portrait:(GalleryWeaponView()?weaponDisplay.portrait:portraitThumbnails);}
int& GalleryColumns(){return showPosePresets?poseDisplay.columns:(GalleryWeaponView()?weaponDisplay.columns:gridColumns);}
std::atomic<bool> allowFreeCamera{true}, allowCombatGallery{true};
CameraBank cameraBank;
int cameraSlot{};
bool cameraBankWritable=true;
const std::filesystem::path cameraBankFile="Data/SKSE/Plugins/OutfitGallery/CameraPresets.json";
ULONGLONG settingsChangedAt{};
const std::filesystem::path settingsFile="Data/SKSE/Plugins/OutfitGallery/StudioSettings.json";
void SaveSettingsIfDue(bool force=false) {
    if (!force && (!settingsChangedAt || GetTickCount64()-settingsChangedAt<600)) return;
    try { WriteStudioSettings({distance.load(),height.load(),orbit.load(),pitch.load(),fov.load(),gridColumns,showNames,showCounts,language,allowFreeCamera.load(),addMissing,lateral.load(),elevation.load(),partialSlots.load(),startupTab,detachedPreview.load(),previewRect,followerTargeting.load(),preferEnchanted.load(),portraitThumbnails,cleanupCompatibility.load(),allowCombatGallery.load(),compactGallery,reclaimRenamedGeneratedItems.load(),uiZoom,fullOutfitToggle.load(),upscalerCompatibility.load(),showEquipmentTools,hoverVariations,uiBackgroundOpacity,false,defaultUpgradeReproduction.load(),skipUpgradePrompt.load(),keepTransmogOnEquip.load(),pauseForBathing.load(),bathingRecoverySeconds.load(),removeUnspecifiedShield.load(),clearUnlinkedWeapons.load(),replenishWeaponAmmo.load(),tryOnFillSlots,tryOnMixColors,tryOnWithWeapons,tryOnRandomHead,clearUnspecifiedSpells.load(),presetNameLines,editorShowNames,pauseWhenBodyUnequipped.load(),invertPadY,invertMouseY,editorIncludeWigs,editorWigSlots,favoritePlugins,editorRaceOnly,editorExcludeOfficial,editorModelColumns,editorModelNameLines,editorModelImages},settingsFile);
        if(poseDisplay!=savedPoseDisplay){PoseDisplay::Write(poseDisplay);savedPoseDisplay=poseDisplay;poseDisplayLayoutChanged=true;}
        if(weaponDisplay!=savedWeaponDisplay){WriteWeaponDisplaySettings(weaponDisplay,weaponDisplayFile);savedWeaponDisplay=weaponDisplay;}
    }
    catch(const std::exception& e) { SKSE::log::error("Settings save: {}",e.what()); }
    settingsChangedAt=0;
}
std::mutex statusMutex;
std::string status = "Save equipment with F9; click a photo to apply a preset.";
std::string lastImage;
std::atomic<unsigned> keyboardModifiers{};
std::atomic<unsigned> hotkey{66}; // DIK_F8, configurable in the INI.
unsigned saveHotkey = 67; // legacy INI fallback
std::array<std::atomic<unsigned>,3> captureKeys{67,68,87}, capturePads{32768,16384,64};
std::atomic<unsigned> padEdges{}, padHeld{};
// Physical state also tracks the opening press while the gallery is closed.
std::atomic<unsigned> physicalPadHeld{}, openingPadBlock{};
std::atomic<unsigned> padResetSerial{};
// Physical input determines pointer ownership; a recentered stationary cursor is not mouse input.
std::atomic<bool> galleryPadPointer{};
std::atomic<bool> variationInputActive{},variationBackRequested{}; // render publishes, input requests
Variations::BackPressOwner variationBackPress; // input-thread only
void ResetGalleryPadInput(const char*) {
    variationInputActive=false;variationBackRequested=false;
    padHeld.exchange(0); padEdges.exchange(0);
    ++padResetSerial;
}
bool helpOpen{};
GalleryToolbarNavigation galleryToolbar;
std::atomic<bool> editPending{};
std::atomic<bool> captureAllowed{};
std::atomic<bool> organizerInputActive{};
std::atomic<unsigned> gamepadHotkey{32}; // View / Back; configurable, 0 disables.
std::atomic<float> padHoldSeconds{.8f};
std::atomic<unsigned> bindingMode{}, capturedBinding{};
std::atomic<ULONGLONG> bindingDeadline{};
HoldButton padHold, autoPadHold;
std::atomic<unsigned> autoKeyboard{},autoModifiers{},autoGamepad{};
std::array<std::atomic<unsigned>,2> keyboardSubkeys{},gamepadSubkeys{};
SubkeyState subkeyState; // input-thread only
std::atomic<unsigned> subkeyReset{},deferredBackTap{};unsigned seenSubkeyReset{};
bool KeyboardIsSubkey(unsigned);bool PadIsSubkey(unsigned);
bool SubkeyKeyboardPress(unsigned code,unsigned sub,bool down,bool pressed){return subkeyState.KeyPress(code,sub,down,pressed,KeyboardIsSubkey(code));}
unsigned SubkeyMods(unsigned code,unsigned current){return code<256 && subkeyState.pending[code]?subkeyState.mods[code]:current;}
bool SubkeyPadMatches(unsigned code,unsigned sub){return subkeyState.MatchPad(code,sub);}
std::atomic<float> autoHoldSeconds{.8f};
std::atomic<bool> autoToggleRequested{};
void ProcessAutoToggle();
const std::filesystem::path inputSettingsFile="Data/SKSE/Plugins/OutfitGallery/Hotkeys.json";
std::atomic<bool> saveBusy{},stagedPhotoForEditor{};
std::atomic<bool> photoRetakeActive{}, photoRetakeCaptureRequested{};
PhotoUpdate photoUpdate{"Data/SKSE/Plugins/OutfitGallery/Captures"}; // render-thread only
std::string photoRetakeName;
unsigned photoRetakeSerial{};
bool photoRetakeReveal{};
unsigned photoRetakeLayoutFrames{}; // render-only; settle scroll limits after a column change
std::mutex presetsMutex;
std::vector<Preset> presets;
Preset stagedPreset, requestedPreset;
std::optional<Preset> stagedWeapons;
// Registration command policy is shared with the non-game tests.
// Request/response values only; no game pointers cross to the renderer.
Preset scopeRequest;
std::vector<std::uint32_t> scopeMasks;
std::vector<std::string> scopeNames;
std::vector<bool> scopeEnchanted,scopeMissing;
std::string scopeError;
bool scopeReady{}; // guarded by presetsMutex

Preset verificationTarget;
std::atomic<unsigned> verificationTicks{}; // also read by the render-thread task scheduler
ULONGLONG verificationDue{}; bool verificationPrefer{};
std::string requestedName;


bool requestedAddMissing{};
const std::filesystem::path presetFolder = "Data/SKSE/Plugins/OutfitGallery/Presets";

std::atomic<unsigned> presetRevision{};
void ReloadPresets() {
    std::vector<Preset> found;
    if (std::filesystem::exists(presetFolder)) {
        for (const auto& f : std::filesystem::directory_iterator(presetFolder)) {
            if (f.path().extension() != ".json") continue;
            try { auto p=ReadPreset(f.path());
                found.push_back(std::move(p)); }
            catch (const std::exception& e) { SKSE::log::warn("Skipped preset {}: {}",f.path().string(),e.what()); }
        }
    }
    std::sort(found.begin(),found.end(),[](const auto& a,const auto& b){return a.photo > b.photo;});
    std::scoped_lock lock(presetsMutex); presets = std::move(found); ++presetRevision;
}
bool ownsSmooth{}, ownsDirection{}, ownsHead{};
struct Snapshot {
    bool valid{}, firstPerson{}, menusVisible{};
    float worldFov{}, thirdZoom{}, thirdTargetZoom{}, thirdSavedZoom{};
    RE::NiPoint2 thirdRotation{};
    RE::NiPoint3 freeTranslation{};
    RE::BSTPoint2<float> freeRotation{};
    bool wasFree{}, hidAllMenus{}, requestedCursorMenu{}, linkedCursorMenu{};
} saved;

struct HudVisibilitySnapshot {
    RE::GPtr<RE::HUDMenu> menu;
    RE::GFxValue root;
    bool visible;
};
std::optional<HudVisibilitySnapshot> savedHud; // game-thread only

bool HideStudioHud(RE::UI& ui) {
    auto menu = ui.GetMenu<RE::HUDMenu>();
    if (!menu || !menu->uiMovie) return false;

    const auto& root = menu->GetRuntimeData().root;
    RE::GFxValue::DisplayInfo previous;
    if (!root.IsDisplayObject() || !root.GetDisplayInfo(&previous)) return false;

    // Hold the specific HUD movie/object until Close; leave the game menu flag alone.
    savedHud.emplace(HudVisibilitySnapshot{std::move(menu), root, previous.GetVisible()});
    if (!savedHud->visible) return true;

    RE::GFxValue::DisplayInfo hidden;
    hidden.SetVisible(false);
    if (savedHud->root.SetDisplayInfo(hidden)) return true;
    savedHud.reset();
    return false;
}

void RestoreStudioHud() {
    if (!savedHud) return;
    if (savedHud->visible) {
        RE::GFxValue::DisplayInfo visible;
        visible.SetVisible(true);
        if (!savedHud->root.SetDisplayInfo(visible))
            SKSE::log::warn("HUD1: could not restore the original HUD movie");
    }
    savedHud.reset();
}

EditorMenuVisibility editorMenuVisibility;
bool editorOwnsHudSnapshot{};
bool UpdateEditorMenuVisibility(bool needed) {
    auto* ui=RE::UI::GetSingleton();
    if(!ui)return false;
    return editorMenuVisibility.Update(needed,
        [ui]{return ui->IsShowingMenus();},
        [ui](bool visible){ui->ShowMenus(visible);SKSE::log::info("OG-WORLD-MODEL editor menu visibility={}",visible);},
        [ui]{
            if(savedHud){editorOwnsHudSnapshot=false;return true;}
            editorOwnsHudSnapshot=HideStudioHud(*ui);return editorOwnsHudSnapshot;
        },
        []{if(editorOwnsHudSnapshot)RestoreStudioHud();editorOwnsHudSnapshot=false;});
}

struct CursorVisibilitySnapshot {
    RE::GPtr<RE::GFxMovieView> movie;
    bool visible;
};
std::optional<CursorVisibilitySnapshot> savedCursor; // game-thread only

void RestoreStudioCursor() {
    if (!savedCursor) return;
    savedCursor->movie->SetVisible(savedCursor->visible);
    savedCursor.reset();
}

void HideStudioCursor() {
    if (!saved.linkedCursorMenu) return;
    auto* ui = RE::UI::GetSingleton();
    auto menu = ui ? ui->GetMenu<RE::CursorMenu>() : nullptr;
    if (!menu || !menu->uiMovie) return;

    // The menu remains open for HUD listeners; only its Flash movie is hidden.
    if (!savedCursor || savedCursor->movie.get() != menu->uiMovie.get()) {
        RestoreStudioCursor();
        savedCursor.emplace(CursorVisibilitySnapshot{menu->uiMovie, menu->uiMovie->GetVisible()});
        SKSE::log::info("HUD3 Cursor Menu movie captured; originallyVisible={}", savedCursor->visible);
    }
    menu->uiMovie->SetVisible(false);
}

void SetStatus(std::string text) {
    SKSE::log::info("{}", text);
    std::scoped_lock lock(statusMutex);
    status = std::move(text);
}

// A non-blocking framework notice also works when the studio cannot open.
void ShowStatusNotice(const std::string& text,bool compact) {
    SetStatus(text);
    {std::scoped_lock lock(statusMutex);noticeText=text;}
    noticeCompact=compact;noticeUntil=GetTickCount64()+(compact?6000:8000);
    if(noticeWindow)noticeWindow->IsOpen=true;
}
void NotifySkippedMagic(const std::string& text){if(!text.empty())ShowStatusNotice(text,true);}
void Refuse(std::string reason){ShowStatusNotice("Cannot open studio: "+reason,false);}

void __stdcall RenderNotice() {
    if (GetTickCount64() >= noticeUntil) { noticeWindow->IsOpen = false; return; }
    UI::SetNextWindowPos({30.f, 60.f}, UI::ImGuiCond_Always);
    UI::SetNextWindowSize({620.f, 0.f}, UI::ImGuiCond_Always);
    if (UI::Begin("Outfit Gallery - Status", nullptr, UI::ImGuiWindowFlags_NoInputs | UI::ImGuiWindowFlags_NoCollapse | UI::ImGuiWindowFlags_NoResize)) {
        std::scoped_lock lock(statusMutex);
        UI::TextWrapped(Tr("%s"), StatusText(noticeText).c_str());
        if(!noticeCompact) UI::TextUnformatted(Tr("Details: Documents/My Games/Skyrim Special Edition/SKSE/OutfitGallery.log"));
    }
    UI::End();
}

#include "StudioDiagnostics.inc"

void Release() {
    const auto handle = SKSE::GetPluginHandle();
    if (ownsHead && tdm) { (void)tdm->ReleaseDisableHeadtracking(handle); ownsHead = false; }
    if(tdm)SKSE::log::info("OG-MOVEMENT-COMPAT1 phase=release self={} owner={} directional={} localOwned={}",handle,tdm->GetDisableDirectionalMovementOwner(),tdm->GetDirectionalMovementState(),ownsDirection);
    if (ownsDirection && tdm) { (void)tdm->ReleaseDisableDirectionalMovement(handle); ownsDirection = false; }
    if (ownsSmooth && smooth) {
        const bool diagnostics=DetailEnabled();
        const auto before=diagnostics?smooth->GetCameraOwner():static_cast<SKSE::PluginHandle>(-1);
        const auto result=smooth->ReleaseCameraControl(handle);
        if(diagnostics)GALLERY_DIAG("OG-SMOOTHCAM-OWNER1 release self={} ownerBefore={} result={} ownerAfter={}",handle,before,static_cast<unsigned>(result),smooth->GetCameraOwner());
        ownsSmooth = false;
    } else if(smooth) {
        GALLERY_DIAG("OG-SMOOTHCAM-OWNER1 release-skip self={} localOwned={} owner={}",handle,ownsSmooth,smooth->GetCameraOwner());
    }
}

// Game-thread only. Also called before a save is loaded so no previous-session
// camera snapshot is ever applied to the newly loaded game.
void ResetClothingEditorRequests();
void MaintainSharedFollowerAssignments(std::uint64_t,bool);
void Close() {
    PreviewFocus::Clear();
    PosePresets::Close();showPosePresets=false;
    LogStudioCamera("close-begin");
    LogStudioInputAggregate("close");
    if(DetailEnabled())studioInputDiagnostics.Reset();
    photoLighting.Reset();
    photoBackdrop.Reset();PhotoBackdrop::Stop();
    photoEffects.Reset();
    PhotoEffects::Stop();
    showPhotoEffects = false;
    focusPhotoEffects = false;
    PhotoLighting::Stop();
    showPhotoLighting=false;
    WorldModel::ClearRequest();
    UpdateEditorMenuVisibility(false);
    if(active)LogWeaponModels(RE::PlayerCharacter::GetSingleton(),"close-before-camera");
    photoPauseRequested=false;
    if(auto* main=RE::Main::GetSingleton()) photoPause.Release(main->GetRuntimeData().freezeTime);
    photoTimeFrozen=false; photoPauseOwned=false;
    openingPadBlock=0;
    ResetGalleryPadInput("close/preload");
    editPending=false;
    bindingMode=0;
    active = false;
    captureRequested = false;
    photoRetakeCaptureRequested = false;
    saveBusy = false;
    if (window) window->IsOpen = false;
    if (saved.valid) {
        auto* camera = RE::PlayerCamera::GetSingleton();
        if (camera) {
            if (!saved.wasFree && camera->IsInFreeCameraMode()) camera->ToggleFreeCameraMode(false);
            // Select the original normal view before restoring its numeric state.
            if (!saved.wasFree && (camera->IsInFirstPerson() || camera->IsInThirdPerson())) {
                if (saved.firstPerson) camera->ForceFirstPerson();
                else camera->ForceThirdPerson();
            }
            camera->GetRuntimeData2().worldFOV = saved.worldFov;
            auto* third = static_cast<RE::ThirdPersonState*>(camera->GetRuntimeData().cameraStates[RE::CameraState::kThirdPerson].get());
            if (third) {
                third->currentZoomOffset = saved.thirdZoom;
                third->targetZoomOffset = saved.thirdTargetZoom;
                third->savedZoomOffset = saved.thirdSavedZoom;
                third->freeRotation = saved.thirdRotation;
            }
            auto* free = static_cast<RE::FreeCameraState*>(camera->GetRuntimeData().cameraStates[RE::CameraState::kFree].get());
            if (free) { free->translation = saved.freeTranslation; free->rotation = saved.freeRotation; }
        }
        RestoreStudioHud();
        RestoreStudioCursor();
        if (saved.requestedCursorMenu) {
            if (auto* queue = RE::UIMessageQueue::GetSingleton()) {
                // Pair the queued show even if the engine has yet to process it.
                queue->AddMessage(RE::CursorMenu::MENU_NAME, RE::UI_MESSAGE_TYPE::kHide, nullptr);
                SKSE::log::info("HUD3 Cursor Menu hide queued");
            }
        }
        if (saved.hidAllMenus) {
            if (auto* ui = RE::UI::GetSingleton()) ui->ShowMenus(saved.menusVisible);
        }
        saved.valid = false;
    }
    clothingEditorInput=false;clothingEditorBackRequested=false;clothingEditorKeyboardBackRequested=false;
    CancelClothingEdit();
    ResetClothingEditorRequests();
    {const auto target=studioActor.get();EndTransmogTryOn(target.get());}
    LogWeaponModels(RE::PlayerCharacter::GetSingleton(),"close-after-camera");
    studioActor.reset(); studioFollower=false; studioActorID=0;
    Release();
    LogStudioCamera("close-complete");
}

bool AcquireStudioHeadtracking() {
    TDM_API::APIResult result{};
    const auto state = RequestStudioHeadtracking(*tdm, SKSE::GetPluginHandle(),
        static_cast<SKSE::PluginHandle>(-1), result);
    if (!active || state != StudioHeadtracking::External)
        SKSE::log::info("OG-HEADTRACK control={} result={} owner={}", static_cast<unsigned>(state),
            static_cast<unsigned>(result), tdm->GetDisableHeadtrackingOwner());
    if (state == StudioHeadtracking::Denied) {
        SetStatus("TDM did not grant head tracking control.");
        return false;
    }
    ownsHead = state == StudioHeadtracking::Owned;
    return true;
}

SmoothCamHandshake smoothHandshake;
bool RegisterSmoothCamListener() {
    return smoothHandshake.RegisterOnce([] {
        const bool registered=SmoothCamAPI::RegisterInterfaceLoaderCallback(SKSE::GetMessagingInterface(), [](void* api, SmoothCamAPI::InterfaceVersion v) {
            const bool accepted=api && v==SmoothCamAPI::InterfaceVersion::V3;
            if (accepted) smooth=static_cast<SmoothCamAPI::IVSmoothCam3*>(api);
            SKSE::log::info("OG-SMOOTHCAM-RETRY1 callback version={} nonnull={} accepted={}",static_cast<unsigned>(v),api!=nullptr,accepted);
        });
        SKSE::log::info("OG-SMOOTHCAM-RETRY1 listener registered={}",registered);
        return registered;
    });
}
bool EnsureSmoothCamAPI(const char* phase) {
    return smoothHandshake.Ensure(GetModuleHandleW(L"SmoothCam.dll")!=nullptr,GetTickCount64(),
        [] { return RegisterSmoothCamListener(); },
        [] { return SmoothCamAPI::RequestInterface(SKSE::GetMessagingInterface()); },
        [] { return smooth!=nullptr; },
        [phase](unsigned attempt,bool listening,bool dispatched,bool acquired) {
            SKSE::log::info("OG-SMOOTHCAM-RETRY1 phase={} attempt={} listening={} dispatched={} acquired={}",phase,attempt,listening,dispatched,acquired);
        });
}

bool Acquire() {
    const auto handle = SKSE::GetPluginHandle();
    if (GetModuleHandleW(L"SmoothCam.dll")) {
        if (!EnsureSmoothCamAPI("open")) { SetStatus("SmoothCam is installed but its API is unavailable."); return false; }
        const bool diagnostics=DetailEnabled();
        const auto ownerBefore=diagnostics?smooth->GetCameraOwner():static_cast<SKSE::PluginHandle>(-1);
        auto result = smooth->RequestCameraControl(handle);
        if(diagnostics)GALLERY_DIAG("OG-SMOOTHCAM-OWNER1 request self={} ownerBefore={} result={} ownerAfter={} localOwned={}",handle,ownerBefore,static_cast<unsigned>(result),smooth->GetCameraOwner(),ownsSmooth);
        if (result != SmoothCamAPI::APIResult::OK && result != SmoothCamAPI::APIResult::AlreadyGiven) {
            SetStatus(std::format("SmoothCam did not grant control ({})", static_cast<int>(result))); return false;
        }
        ownsSmooth = true;
    }
    if (GetModuleHandleW(L"TrueDirectionalMovement.dll")) {
        if (!tdm) { Release(); SetStatus("TDM is installed but its API is unavailable."); return false; }
        if (tdm->GetTargetLockState()) { Release(); SetStatus("Exit target lock before opening the studio."); return false; }
        TDM_API::APIResult result{};
        const bool directionBefore=tdm->GetDirectionalMovementState();
        const auto ownerBefore=tdm->GetDisableDirectionalMovementOwner();
        const auto movement = RequestStudioMovement(*tdm, handle, static_cast<SKSE::PluginHandle>(-1), result);
        const auto* player=RE::PlayerCharacter::GetSingleton();
        SKSE::log::info("OG-MOVEMENT-COMPAT1 phase=open self={} result={} ownerBefore={} ownerAfter={} directionalBefore={} directionalAfter={} mode={} weaponDrawn={}",
            handle,static_cast<unsigned>(result),ownerBefore,tdm->GetDisableDirectionalMovementOwner(),directionBefore,tdm->GetDirectionalMovementState(),static_cast<unsigned>(movement),player && player->AsActorState()->IsWeaponDrawn());
        if (movement == StudioMovement::Denied) {
            Release(); SetStatus("TDM did not grant movement control."); return false;
        }
        ownsDirection = movement == StudioMovement::Owned;
        if (movement == StudioMovement::External)
            SKSE::log::info("OG-MOVEMENT-COMPAT1 external movement owner retained; opening without an owned directional-disable grant. No external release.");
        if (!AcquireStudioHeadtracking()) {
            Release(); return false;
        }
    }
    return true;
}

// Game-thread only. An external owner can release its grant when the camera changes.
// Take a grant only if TDM now permits it; never release another plugin's grant.
bool MaintainStudioMovement() {
    if(!tdm || ownsDirection)return true;
    TDM_API::APIResult result{};
    const auto movement=RequestStudioMovement(*tdm,SKSE::GetPluginHandle(),static_cast<SKSE::PluginHandle>(-1),result);
    if(movement==StudioMovement::External)return true;
    ownsDirection=movement==StudioMovement::Owned;
    SKSE::log::info("OG-MOVEMENT-COMPAT1 phase=maintain self={} result={} owner={} directional={} mode={} localOwned={}",
        SKSE::GetPluginHandle(),static_cast<unsigned>(result),tdm->GetDisableDirectionalMovementOwner(),tdm->GetDirectionalMovementState(),static_cast<unsigned>(movement),ownsDirection);
    return ownsDirection;
}

bool StudioActorUnsafe(RE::Actor* actor) {
    if(!actor || !actor->Get3D() || actor->IsDisabled() || actor->IsDead()) return true;
    const auto* state=actor->AsActorState();
    return actor->IsInKillMove() || actor->IsInRagdollState() || state->IsUnconscious() || state->IsStaggered() ||
        actor->IsOnMount() || state->IsSwimming() || state->GetSitSleepState()!=RE::SIT_SLEEP_STATE::kNormal;
}
void Open() {
    if (!ready || active || !window) return;
    auto* player = RE::PlayerCharacter::GetSingleton();
    auto* camera = RE::PlayerCamera::GetSingleton();
    auto* ui = RE::UI::GetSingleton();
    if (!player || !player->Get3D() || !camera || !ui) { SetStatus("Load a game before opening the studio."); return; }
    const bool paused = ui->GameIsPaused(), dead = player->IsDead(), combat = player->IsInCombat();
    // ActorState moved from 0xB8 to 0xC0 in AE 1.6.629+. An inherited
    // ActorState call uses the compile-time base offset in this multi-runtime
    // build; use CommonLib's version-aware base accessor instead.
    const auto* actorState = player->AsActorState();
    const bool mounted = player->IsOnMount(), swimming = actorState->IsSwimming();
    const auto sitting = actorState->GetSitSleepState();
    SKSE::log::info("ActorState runtime offset: {:#x}", reinterpret_cast<std::uintptr_t>(actorState) - reinterpret_cast<std::uintptr_t>(player));
    SKSE::log::info("Open request: paused={}, pauseCount={}, dead={}, combat={}, mounted={}, swimming={}, sitSleep={}, firstPerson={}, thirdPerson={}",
        paused, ui->numPausesGame, dead, combat, mounted, swimming, static_cast<unsigned>(sitting), camera->IsInFirstPerson(), camera->IsInThirdPerson());
    if (paused || dead || !StudioCombatAllowed(combat,combat,allowCombatGallery.load()) || mounted || swimming || sitting != RE::SIT_SLEEP_STATE::kNormal) {
        std::string reason;
        if (paused) reason += "Game paused. ";
        if (dead) reason += "Player dead. ";
        if (combat && !allowCombatGallery.load()) reason += "Player in combat. ";
        if (mounted) reason += "Player mounted. ";
        if (swimming) reason += "Player swimming. ";
        if (sitting != RE::SIT_SLEEP_STATE::kNormal) reason += std::format("Sit/sleep state {}. ", static_cast<unsigned>(sitting));
        Refuse(reason); return;
    }
    if(StudioActorUnsafe(player)) {Refuse("Player is in an unsafe animation or unavailable.");return;}
    RE::NiPointer<RE::Actor> target{player};
    if(followerTargeting) {
        auto* pick=RE::CrosshairPickData::GetSingleton();
        auto reference=pick?pick->GetActiveTarget().get():RE::NiPointer<RE::TESObjectREFR>{};
        if(reference) if(auto* actor=reference->As<RE::Actor>(); actor && actor!=player) {
            if(!IsCurrentOutfitFollower(actor) || !actor->HasKeywordString("ActorTypeNPC")) {
                Refuse("Aim at a humanoid current follower, or look away to select yourself."); return;
            }
            const auto* reason=FollowerUnsafeReason(actor);
            SKSE::log::info("OG-FOLLOWER state actor={:08X} sitSleep={} scene={} stagger={} combat={} reason={}",
                actor->GetFormID(),static_cast<unsigned>(actor->AsActorState()->GetSitSleepState()),
                actor->GetCurrentScene()!=nullptr,actor->AsActorState()->IsStaggered(),actor->IsInCombat(),reason?reason:"none");
            if(reason) {Refuse(reason); return;}
            if(!StudioCombatAllowed(combat,actor->IsInCombat(),allowCombatGallery.load())) {
                Refuse("Player or follower is in combat."); return;
            }
            target=RE::NiPointer<RE::Actor>{actor};
        }
    }
    if(target.get()!=player)MaintainSharedFollowerAssignments(GetTickCount64(),true);
    SKSE::log::info("OG-STUDIO combatEntry={} playerCombat={} playerTarget={}",allowCombatGallery.load(),combat,target.get()==player);
    const bool wasFree=camera->IsInFreeCameraMode();
    if (!camera->IsInFirstPerson() && !camera->IsInThirdPerson() && !(wasFree && allowFreeCamera.load())) { SetStatus("Use a normal first/third-person view, or enable free-camera entry."); return; }
    auto* third = static_cast<RE::ThirdPersonState*>(camera->GetRuntimeData().cameraStates[RE::CameraState::kThirdPerson].get());
    auto* free = static_cast<RE::FreeCameraState*>(camera->GetRuntimeData().cameraStates[RE::CameraState::kFree].get());
    if (!third || !free || !Acquire()) return;
    saved = {true, camera->IsInFirstPerson(), ui->IsShowingMenus(), camera->GetRuntimeData2().worldFOV,
        third->currentZoomOffset, third->targetZoomOffset, third->savedZoomOffset, third->freeRotation, free->translation, free->rotation};
    saved.wasFree=wasFree;
    if(!wasFree) {camera->ForceThirdPerson(); camera->ToggleFreeCameraMode(false);}
    if (!camera->IsInFreeCameraMode()) { Close(); SetStatus("Could not enter the studio camera."); return; }
    studioActor=target->CreateRefHandle(); targetHeading=target->GetAngleZ();
    studioFollower=target.get()!=player; studioActorID=target->GetFormID();
    followerMaintained=IsFollowerOutfitMaintained(target.get());
    {std::scoped_lock lock(statusMutex); studioActorName=target->GetName()?target->GetName():"";}
    SKSE::log::info("Studio target: {} ({:08X}), follower={}",target->GetName(),target->GetFormID(),studioFollower.load());
    if (upscalerCompatibility.load()) {
        const bool hidHud = HideStudioHud(*ui);
        const bool cursorWasOpen = ui->IsMenuOpen(RE::CursorMenu::MENU_NAME);
        if (!cursorWasOpen) {
            if (auto* queue = RE::UIMessageQueue::GetSingleton()) {
                queue->AddMessage(RE::CursorMenu::MENU_NAME, RE::UI_MESSAGE_TYPE::kShow, nullptr);
                saved.requestedCursorMenu = true;
            }
        }
        saved.linkedCursorMenu = cursorWasOpen || saved.requestedCursorMenu;
        HideStudioCursor();
        SKSE::log::info("HUD3 Cursor Menu alreadyOpen={} showQueued={}", cursorWasOpen, saved.requestedCursorMenu);
        SKSE::log::info("HUD1 mode=hud-only hudAvailable={} gameMenusVisible={}", hidHud, ui->IsShowingMenus());
    } else {
        ui->ShowMenus(false);
        saved.hidAllMenus = true;
        SKSE::log::info("HUD1 mode=all-menus");
    }
    photoLighting.Begin();photoBackdrop.Begin();
    photoEffects.Begin();
    active = true;
    PreviewFocus::Set(studioActorID.load());
    ResetGalleryPadInput("open");
    ++studioOpenSerial;
    window->IsOpen = true;
    SetStatus("Adjust composition and press F9/Y to save.");
    if(DetailEnabled())studioInputDiagnostics.Reset();
    LogStudioCamera("open-complete");
}

#include "OStimCompatibility.inc"
#include "BathingCompatibility.inc"
ULONGLONG equipmentLaneDue{}; // game-thread shared apply spacing
bool FollowerAutoVerificationDone(bool);
void ResetFollowerAutoRuntime();
void FollowerAutoManualChange(RE::Actor*);
bool FollowerAutoVerificationBlocked(RE::Actor*);

std::vector<std::uint32_t> verificationRemovalIDs;
bool verificationRemoving{}; // manual accessory removal
bool autoVerifying{}; // game thread only
void AutoVerificationDone(bool ok);
#include "EquipmentRemovalVerification.inc"
void VerifyEquipment(bool immediate=false) {
    if(!verificationTicks) return;
    if((autoVerifying && (OStimBlocksAutomatic(RE::PlayerCharacter::GetSingleton()) || BodyEquipmentPauseRequested(RE::PlayerCharacter::GetSingleton()))) || FollowerAutoVerificationBlocked(verificationActor.get().get()) || BathingBlocksEquipment(verificationActor.get().get())) {
        verificationTicks=0; AutoVerificationDone(false);
        SKSE::log::info("OG-AUTO scene/bathing: pending verification/cleanup cancelled");
        return;
    }
    const bool due=GetTickCount64()>=verificationDue;
    if(!immediate && !due) return;
    try {
        auto actor=verificationActor.get();
        if(!actor || !actor->Get3D() || actor->IsDisabled() || actor->IsDead()) {verificationTicks=0; AutoVerificationDone(false); return;}
        if(VerifyEquipmentRemoval(actor.get(),due)) return;
        std::string skipped;
        std::string omitted;
        const auto available=AvailableEnchantmentPreset(actor.get(),AvailableEquipmentPreset(verificationTarget,&skipped),verificationPrefer,&omitted);
        const auto actual=SnapshotForVerification(actor.get(),available);
        if(SameEquipment(available,actual)) {
            verificationTicks=0;
            GALLERY_DIAG("OG-DIAG verify matched preset={} actor={:08X}; cleanup allowed",verificationTarget.name,actor->GetFormID());
            ReclaimManagedItems(actor.get());
            RefreshFollowerOutfit(actor.get());
            if(verificationPrefer) enchantNotice=VerifyPreferredEquipment(actor.get(),available);
            SetStatus("Outfit restored: "+verificationTarget.name+enchantNotice+(skipped.empty()?std::string{}:" Skipped unavailable equipment: "+skipped)+(omitted.empty()?std::string{}:" Saved enchantment omitted: "+omitted)+(!autoVerifying?weaponReturnNotice:std::string{}));
            AutoVerificationDone(true);
        } else if(due) {
            verificationTicks=0;
            GALLERY_DIAG("OG-DIAG verify mismatch preset={}; cleanup skipped",verificationTarget.name);
            SetStatus("Equipment differs after apply: "+verificationTarget.name);
            AutoVerificationDone(false);
        }
    }catch(const std::exception& e) {
        if(due) {verificationTicks=0; AutoVerificationDone(false); SetStatus(std::string("Equipment verification: ")+e.what());}
    }
}
#include "PresetEditRuntime.inc"
// Equipment changes share one appearance policy; explicit restore/reset paths
// intentionally continue to call ClearActorTransmog directly.
void PrepareEquipmentAppearance(RE::Actor* actor) {
    if(!actor) return;
    if(!keepTransmogOnEquip.load()) {ClearActorTransmog(actor);return;}
    // Retained looks become fixed appearances, rather than auto-owned looks
    // which the automatic-mode cleanup could immediately discard.
    if(TransmogActive(actor->GetFormID())) SetTransmogAutoOwned(actor,false);
}
LibraryReadCache weaponLinkLibraryCache;
std::optional<Preset> FindWeaponLink(const Preset&,WeaponPolicy::Action action=WeaponPolicy::Action::ManualOutfit);
#include "AutoRandomRuntime.inc"
#include "AutoOutfits.inc"
#include "CraftOutfits.inc"
#include "FollowerAutoOutfits.inc"
bool BodyEquipmentPauseRequested(RE::Actor* actor,bool preview) {
    const bool enabled=pauseWhenBodyUnequipped.load();
    if(!enabled || preview)return false;
    const bool readable=actor && actor->Get3D() && !actor->IsDeleted() && !actor->IsDisabled() && !actor->IsDead();
    const bool worn=readable && actor->GetWornArmor(RE::BGSBipedObjectForm::BipedObjectSlot::kBody)!=nullptr;
    return ShouldPauseForEmptyBody(enabled,readable,worn,preview);
}
bool TargetAppearanceMode(std::uint32_t id){return id && id!=0x14?FollowerTransmogMode(id):autoAppearanceOnly.load();}
bool PlayerTransmogMode(){return autoAppearanceOnly.load();}
bool PlayerTransmogAutoOwned(){return autoAppearanceOwned.load();}
void RestorePlayerTransmogMode(bool mode,bool owned){autoAppearanceOnly=mode;autoAppearanceOwned=owned;}
#include "EquipmentRemovalRuntime.inc"
std::optional<Preset> FindWeaponLink(const Preset& outfit,WeaponPolicy::Action action) {
    if(!WeaponPolicy::MayApplyLink(action))return {};
    if(outfit.weapons || outfit.slotMask || outfit.accessories)return {};
    auto photo=outfit.weaponPhoto;
    const auto file=std::filesystem::path("Data/SKSE/Plugins/OutfitGallery/Library.json");
    bool cacheHit=false;const auto snapshot=weaponLinkLibraryCache.Get(file,[](const auto& path){return WeaponLinkSnapshot(ReadLibrary(path));},&cacheHit);
    GALLERY_DIAG("OG-PERF link-library cacheHit={} exists={}",cacheHit,static_cast<bool>(snapshot));
    if(snapshot) {const auto& lib=*snapshot;const auto it=lib.labels.find(outfit.photo);if(it!=lib.labels.end() && it->second.weaponPhoto)photo=*it->second.weaponPhoto;
        const auto link=lib.labels.find(photo);if(link!=lib.labels.end() && link->second.deleted)throw std::runtime_error("Linked weapon set is in Trash");}
    if(photo.empty())return {};
    std::scoped_lock lock(presetsMutex);for(const auto& p:presets)if(p.photo==photo) {if(!p.weapons)throw std::runtime_error("Linked photo is not a weapon set");return p;}
    throw std::runtime_error("Linked weapon set was not found");
}
bool ClothingSetVisible(const Preset&);
const Library& ClothingPickerLibrary();
bool ClothingPickerPad(UI::ImGuiKey,bool);
bool ClothingConfirmHeld();
std::uint64_t ClothingConfirmNow();
bool ClothingEditorSortPressed();
bool ClothingEditorPreviewTogglePressed();
bool ClothingEditorCycleColumns(bool available);
bool ClothingEditorCycleModelColumns(bool available,int& columns);
bool ClothingPickerPreviewContains(float,float,float,float);
#include "PresetNameUI.inc"
void ProcessClothingEditorCapturePad();
#include "RandomTryOn.inc"
#include "BathingAppearance.inc"
#include "WeaponLauncherRuntime.inc"
// UI publishes only the visible partial-photo working copies. The existing
// game task reads equipment at most four times/sec; it never equips or rebuilds.
std::mutex accessoryPhotoMutex;
AccessoryPhotoFeedback::Key accessoryPhotoKey;
std::vector<Preset> accessoryPhotoRequests;
std::map<std::string,bool> accessoryPhotoWorn;
ULONGLONG accessoryPhotoUpdated{};
void UpdateAccessoryPhotoFeedback(RE::Actor* actor) {
    static ULONGLONG due{};
    const auto now=GetTickCount64();if(now<due)return;due=now+250;
    AccessoryPhotoFeedback::Key key;std::vector<Preset> photos;
    {std::scoped_lock lock(accessoryPhotoMutex);key=accessoryPhotoKey;photos=accessoryPhotoRequests;}
    if(!actor || key.actor!=actor->GetFormID() || key.session!=studioOpenSerial.load() || key.presets!=presetRevision.load() || photos.empty())return;
    std::map<std::string,bool> result;
    try {
        const auto visible=VisibleAccessoryArmorIDs(actor);
        for(auto p:photos) {
            bool complete=false;
            try {
                if(p.exchangeSlots)p=FilterExchangeSlots(p,ResolvePresetSlots(p));
                std::vector<std::uint32_t> wanted;
                for(const auto& item:ClothingPreset(p).items) {
                    auto* form=ResolveItem(item);auto* armor=form?form->As<RE::TESObjectARMO>():nullptr;
                    if(!armor){wanted.clear();break;}
                    wanted.push_back(armor->GetFormID());
                }
                complete=AccessoryToggle::Complete(wanted,visible);
            }catch(const std::exception&){} // Missing/changed items never get a positive mark.
            result[p.photo]=complete;
        }
    }catch(const std::exception&){} // Observation failure must not disrupt gallery actions.
    {std::scoped_lock lock(accessoryPhotoMutex);if(key==accessoryPhotoKey){accessoryPhotoWorn=std::move(result);accessoryPhotoUpdated=now;}}
}
void Tick() {
    StudioGameDiagnosticScope diagnosticScope;
    const bool previewMenusVisible=UpdateEditorMenuVisibility(active && !REL::Module::IsVR() && (tryOnCustomVisible || WorldModel::Due()));
    WorldModel::Tick(active && tryOnCustomVisible,studioOpenSerial.load(),previewMenusVisible);
    Launcher::Tick();
    if(Launcher::Blocking())return;
    const unsigned requested = command.exchange(0);
    if(requested)weaponReturnNotice.clear();
    if(requested==kApplyWeaponSet) {
        auto* actor=RE::PlayerCharacter::GetSingleton();
        SKSE::log::info("OG-WEAPON command begin clothingTryOn={} weaponPreview={}",TransmogTryOnActive(0x14),WeaponPreviewActive());
        LogWeaponModels(actor,"command-begin");
    }
    if (ClothingEditActive() && requested && requested!=kOpenTryOnCustom && requested!=kChangeTryOnCustom && !IsClothingCapture(requested))
        CancelClothingEdit();
    if (requested && requested != kRandomTryOn && requested != kRerollTryOn && requested != kWearTryOn && requested != kOpenTryOnCustom && requested != kChangeTryOnCustom &&
        requested != kPrepareTryOnItems && requested != kAcquireTryOnItems && requested != kApplyWeaponSet && requested != 2 && requested != 3 && requested != 5 && requested != 6 && !IsWeaponRegistration(requested)) {
        const auto target=studioActor.get();
        if (EndTransmogTryOn(target.get()) && !WeaponPreviewActive())
            SetStatus(language == 1 ? "試着前の外見に戻しました。" : "Restored the appearance from before try-on.");
    }
    if(requested==kApplyWeaponSet)LogWeaponModels(RE::PlayerCharacter::GetSingleton(),"after-tryon-dispatch");
    TickWeaponRecovery();
    TickBathingAppearance();
    TickTransmogDiagnostic();
    for(auto id:TransmogAutoOwnedActors()) {
        auto* actor=RE::TESForm::LookupByID<RE::Actor>(id);
        if(actor && (!FollowerAutomaticOwns(id) || !IsCurrentOutfitFollower(actor))) ClearActorTransmog(actor);
    }
    if((requested==32 || requested==33) && !verificationTicks && !saveBusy && !craftActive) {
        const bool enabled=requested==32;
        if(enabled && !TransmogAvailable()) SetStatus(TransmogUnavailableReason(language==1));
        if(studioFollower) {
            auto actor=studioActor.get();
            if(actor && IsCurrentOutfitFollower(actor.get()) && (!enabled || TransmogAvailable())) {
                if(!enabled) {
                    const auto owned=TransmogAutoOwnedActors();
                    if(std::find(owned.begin(),owned.end(),actor->GetFormID())!=owned.end()) PrepareEquipmentAppearance(actor.get());
                }
                SetFollowerTransmogMode(actor.get(),enabled);
                std::scoped_lock lock(followerAutoMutex);
                if(auto it=followerAutos.find(actor->GetFormID());it!=followerAutos.end()) {
                    it->second.policy={};it->second.style={};it->second.combat={};it->second.arrival.Cancel();++it->second.revision;followerAutoDue=0;
                    followerSharedPending[actor->GetFormID()]=it->second;followerSharedWork=true;
                }
            }
        } else if(enabled!=autoAppearanceOnly.load() && (!enabled || TransmogAvailable())) {
            if(!enabled && autoAppearanceOwned) PrepareEquipmentAppearance(RE::PlayerCharacter::GetSingleton());
            autoAppearanceOwned=false;autoAppearanceOnly=enabled;
            autoPolicy={};autoStyle={};autoCombat={};++autoRevision;autoDue=0;
            SKSE::log::info("OG-AUTO-TRANSMOG enabled={}; stored on next game save",enabled);
        }
    }
    if(requested==31) {
        auto actor=studioActor.get();
        if(actor) {ClearActorTransmog(actor.get());AutoManualChange(actor.get());}
        if(!studioFollower) autoAppearanceOwned=false;
        SetStatus("Appearance restored to actual equipment.");
    }
    if(requested==1 || requested==2) GALLERY_DIAG("OG-OPEN-DIAG tick command={} active={}",requested,active.load());
    // Pending ownership cleanup outlives the camera window, but is cancelled
    // explicitly at save/new-game boundaries before touching another character.
    VerifyEquipment(requested==2 || requested==4 || requested==kWearTryOn);
    if (requested == 2) { Close(); return; }
    if (requested == 1) Open();
    if (!active) {
        if(!verificationTicks && GetTickCount64()>=equipmentLaneDue) MaintainFollowerOutfits();
        // Poll the player before every follower pass, even if their one-second
        // polling clocks differ. Ready player work claims the lane first;
        // an unsafe or not-yet-ready player never holds followers back.
        MaintainAutoOutfits(FollowerAutoDue()); MaintainFollowerAutoOutfits(); return;
    }
    if(auto* main=RE::Main::GetSingleton()) {
        auto& frozen=main->GetRuntimeData().freezeTime;
        if(photoPauseRequested.exchange(false) && !PosePresets::Busy()) {
            photoPause.Toggle(frozen);
            SKSE::log::info("OG-PHOTO-PAUSE frozen={} owned={}",frozen,photoPause.Owns());
        }
        photoTimeFrozen=frozen; photoPauseOwned=photoPause.Owns();
    }
    HideStudioCursor(); // The queued Cursor Menu show may complete after Open().
    // Another mod may release its disable grant after Gallery switches cameras.
    if (!MaintainStudioMovement()) { Close(); SetStatus("TDM did not grant movement control."); return; }
    if (tdm && !ownsHead && !AcquireStudioHeadtracking()) { Close(); return; }
    MaintainFollowerAutoOutfits();
    if(AutoDue()) MaintainAutoOutfits();
    auto* player = RE::PlayerCharacter::GetSingleton();
    auto* camera = RE::PlayerCamera::GetSingleton();
    if (!window->IsOpen || StudioActorUnsafe(player) || !camera || !camera->IsInFreeCameraMode() || (tdm && tdm->GetTargetLockState())) { GALLERY_DIAG("OG-OPEN-DIAG state-close window={} unsafe={} camera={} free={} lock={}",window->IsOpen.load(),StudioActorUnsafe(player),camera!=nullptr,camera && camera->IsInFreeCameraMode(),tdm && tdm->GetTargetLockState()); Close(); return; }
    auto subject=studioActor.get();
    const bool follower=subject.get()!=player;
    const char* targetReason=follower?FollowerUnsafeReason(subject.get()):nullptr;
    if(!targetReason && follower && !IsCurrentOutfitFollower(subject.get())) targetReason="Follower is no longer accompanying you.";
    if(!targetReason && subject && !StudioCombatAllowed(player->IsInCombat(),subject->IsInCombat(),allowCombatGallery.load()))
        targetReason="Player or follower is in combat.";
    if(targetReason) {
        SKSE::log::info("OG-FOLLOWER studio closed: {}",targetReason);
        Close(); SetStatus(targetReason); return;
    }
    if(auto* main=RE::Main::GetSingleton()) {
        auto& frozen=main->GetRuntimeData().freezeTime;
        PosePresets::Tick(subject.get(),frozen,photoPause,saveBusy || verificationTicks.load()!=0);
        photoTimeFrozen=frozen;photoPauseOwned=photoPause.Owns();
    }
    if(NeedsUpgradePrompt())return; // wait for first-use choice before gallery actions
    if(!tryOnCustomVisible && !verificationTicks && !saveBusy)UpdateAccessoryPhotoFeedback(subject.get());
    if ((!follower || tryOnCustomVisible) && randomPluginListRequested.exchange(false)) RefreshRandomTryOnPlugins(subject.get());
    if (!follower && randomWeaponPluginsRequested.exchange(false)) RefreshRandomWeaponPlugins();
    if ((requested == kRandomTryOn || requested == kRerollTryOn) && !follower && !saveBusy && !verificationTicks && !photoRetakeActive)
        RunRandomTryOn(player, requested == kRerollTryOn);
    ProcessTryOnCustomization(requested, subject.get());
    if (!follower) ProcessTryOnInventory(requested, player);
    if(requested==kApplyWeaponSet && !saveBusy) {
        try {EquipTiming performance{"weapon-photo"};Preset p;{std::scoped_lock lock(presetsMutex);p=requestedPreset;}LogWeaponModels(subject.get(),"before-weapon-command");bool removed=false;ApplyWeaponSet(subject.get(),p,requestedAddMissing,false,&removed,false,replenishWeaponAmmo.load());CancelOutfitWeaponReturn();CommitWeaponPreview();SetStatus(removed?"Weapon removal requested. Clothing unchanged.":"Weapon equip requested. Clothing unchanged.");}
        catch(const std::exception& e){SetStatus(e.what());}
    }
    if(requested==30 && !saveBusy) {
        try {
            Preset p; {std::scoped_lock lock(presetsMutex); p=requestedPreset;}
            const bool allowRemoval=AccessoryToggle::Allowed(p.accessories,p.slotMask,fullOutfitToggle.load());
            // Honor the same saved equipment-manager selection as normal equip.
            // Filter before diagnostics/staging so unchecked photo props never
            // enter model validation or replace the current appearance.
            if(p.outfitItems && !p.slotMask && !p.accessories) {
                p=FilterExchangeSlots(p,{});
                if(p.items.empty()) {SetStatus("No equipment selected. Equipment unchanged."); return;}
            } else if(p.exchangeSlots) {
                if(!*p.exchangeSlots && p.exchangeSlotless.empty()) {SetStatus("No exchange slots selected. Equipment unchanged."); return;}
                p=FilterExchangeSlots(p,ResolvePresetSlots(p));
            }
            if(allowRemoval && RemoveEquippedAccessoryAppearance(p,subject.get())) {
                SetTransmogAutoOwned(subject.get(),false);
                if(!follower) autoAppearanceOwned=false;
                AutoManualChange(subject.get());
                SetStatus("Equipment appearance removed. Actual equipment is unchanged.");
                return;
            }
            if(!follower) BeginTransmogDiagnostic(p,true);
            ApplyTransmog(p,subject.get());SetTransmogAutoOwned(subject.get(),false);
            if(!follower) autoAppearanceOwned=false;
            AutoManualChange(subject.get());
            SetStatus("Appearance applied. Actual equipment is unchanged.");
        } catch(const std::exception& e) {SetStatus(e.what());}
    }
    if(PosePresets::Busy() && (requested==3 || requested==5 || requested==6 || IsWeaponRegistration(requested))) {saveBusy=false;SetStatus(Tr("Wait for the pose change before taking a photo."));}
    if (!PosePresets::Busy() && !photoRetakeActive && (requested == 3 || requested == 5 || requested == 6 || IsWeaponRegistration(requested))) {
        try {
            const bool editing=ClothingEditActive();
            if(editing && !ClothingEditorCaptureReady())throw std::runtime_error("Wait for the clothing change before taking a photo.");
            auto trial = (requested == 3 || editing) ? GetTransmogTryOnPreset(subject.get()) : std::nullopt;
            if(editing && !trial)throw std::runtime_error("Clothing edit session changed. Reopen the editor.");
            if(requested==3 && !trial)trial=GetEditedClothingPreset(subject.get());
            if(!IsWeaponRegistration(requested) && !trial && TransmogActive(subject->GetFormID())) throw std::runtime_error("Restore actual appearance before registering equipment.");
            const auto scope=requested==5?partialSlots.load():0;
            if(requested==5 && !scope) throw std::runtime_error("Select at least one slot.");
            if(editing && trial)trial=ClothingCapturePreset(*trial,requested,scope,[](const Item& item) {
                auto* form=ResolveItem(item);auto* armor=form?form->As<RE::TESObjectARMO>():nullptr;
                return armor?armor->GetSlotMask().underlying():0u;
            });
            stagedWeapons.reset();
            if(requested==3 && trial && WeaponPreviewActive())stagedWeapons=SnapshotWeapons(subject.get(),false,false,true);
            auto p = IsWeaponRegistration(requested)?SnapshotWeapons(subject.get(),false,false,true,IncludesRegisteredVoice(requested)):trial ? std::move(*trial) :
                (requested==6?SnapshotAccessories(subject.get(),true,true):SnapshotEquipment(subject.get(),scope,true,true,requested==3));
            {
                std::scoped_lock lock(presetsMutex);
                if(!requestedName.empty()) p.name = requestedName;
                else if(!trial) {
                    // Match try-on registration: use an item name, preferring
                    // the body piece for full outfits over inventory iteration order.
                    const Item* named=nullptr;
                    for(const auto& item:p.items) {
                        if(item.name.empty()) continue;
                        if(!named) named=&item;
                        if(requested!=3) continue;
                        auto* form=ResolveItem(item);
                        const auto* armor=form?form->As<RE::TESObjectARMO>():nullptr;
                        if(armor && (armor->GetSlotMask().underlying() & (1u<<2))) {named=&item;break;}
                    }
                    p.name=p.bathingNude?Tr("Undressed (bathing appearance)"):(named?named->name:p.shout?p.shout->name:"Outfit "+std::to_string(presets.size()+1));
                }
                stagedPreset = std::move(p);
            }
            stagedPhotoForEditor=editing;
            captureRequested = true;
        } catch (const std::exception& e) { saveBusy = false; SetStatus(e.what()); }
    }
    ProcessEquipmentRemoval(requested,subject.get());
    ProcessPresetEdit(requested,subject.get());
    if(requested==10) {
        Preset p; {std::scoped_lock lock(presetsMutex); p=scopeRequest;}
        std::vector<std::uint32_t> masks; std::vector<std::string> names;std::vector<bool> enchanted,missing; std::string error;
        try {masks=ResolvePresetSlotsForEditing(p,&missing);names=ResolvePresetDisplayNames(p,&enchanted);} catch(const std::exception& e) {error=e.what();}
        {std::scoped_lock lock(presetsMutex); if(scopeRequest.photo==p.photo) {scopeMasks=std::move(masks);scopeNames=std::move(names);scopeEnchanted=std::move(enchanted);scopeMissing=std::move(missing);scopeError=std::move(error);scopeReady=true;}}
    }
    if ((requested == 4 || (requested == kWearTryOn && !follower && !photoRetakeActive && !tryOnCustomPending && !tryOnInventoryPending)) && !saveBusy) {
        verificationTicks=0;
        bool outfitReturnAttempt=false;bool outfitCombatAttempt=false;
        try {
            EquipTiming performance{"manual-outfit"};
            Preset p; bool add;
            { std::scoped_lock lock(presetsMutex); p = requestedPreset; add = requestedAddMissing; }
            if(requested==kWearTryOn) {
                // Read the accepted/customized appearance on the game thread before
                // the common equip path clears it. Never reroll or save a preset.
                const auto trial=GetTransmogTryOnPreset(subject.get());
                if(!trial || trial->items.empty()) {
                    SetStatus(EquipmentText("着用する試着セットがありません。", "No try-on set to wear."));
                    return;
                }
                p=*trial;
                SKSE::log::info("Try-on wear set={} items={} addMissing={}",p.name,p.items.size(),add);
            }
            if(p.bathingNude) throw std::runtime_error("This undressed preset is for the Bathing appearance slot only.");
            const bool allowRemoval=requested!=kWearTryOn && AccessoryToggle::Allowed(p.accessories,p.slotMask,fullOutfitToggle.load());
            if(p.outfitItems && !p.slotMask && !p.accessories) {
                p=FilterExchangeSlots(p,{});
                if(p.items.empty()) {SetStatus("No equipment selected. Equipment unchanged."); return;}
            } else if(p.exchangeSlots) {
                if(!*p.exchangeSlots && p.exchangeSlotless.empty()) {SetStatus("No exchange slots selected. Equipment unchanged."); return;}
                p=AvailableEquipmentPreset(p);
                p=FilterExchangeSlots(p,ResolvePresetSlots(p));
            }
            const bool normalFull=requested==4 && subject->GetFormID()==0x14 && !p.weapons && !p.slotMask && !p.accessories && !p.exchangeSlots && !p.bathingNude;
            // Only the existing manual full-outfit path opts into combat checks.
            outfitCombatAttempt=normalFull && subject->IsInCombat();
            auto linked=FindWeaponLink(p);
            if(linked)linked=PrepareLinkedWeapons(p,*linked);
            if(linked)ValidateWeaponSelection(subject.get(),*linked,add,outfitCombatAttempt,normalFull && replenishWeaponAmmo.load());
            performance.Mark("select-and-validate");
            PrepareEquipmentAppearance(subject.get());
            AutoManualChange(subject.get());
            const bool returnMode=normalFull && clearUnlinkedWeapons.load();
            const bool returnOnRemoval=returnMode && linked.has_value();
            // Check ownership before clothing can unequip anything. linked=false
            // validates an existing return session without starting/rebasing one.
            if(allowRemoval && returnOnRemoval)BeginOutfitWeaponReturn(subject.get(),false,true,outfitCombatAttempt);
            if(allowRemoval && RemoveEquippedAccessories(subject.get(),p)) {
                if(returnOnRemoval) {
                    const auto restored=RestoreOutfitWeaponReturn(subject.get(),outfitCombatAttempt);
                    if(!restored.empty())weaponReturnNotice=" Weapon return: "+restored;
                    CommitWeaponPreview();
                }
                enchantNotice.clear();verificationPrefer=false;autoVerifying=false;
                verificationActor=subject->CreateRefHandle();verificationTarget=p;verificationRemovalIDs.clear();verificationRemoving=true;
                verificationDue=GetTickCount64()+750;verificationTicks=1;
                SetStatus("Equipment removal requested.");
                VerifyEquipment(true);
                return;
            }
            if(normalFull)BeginOutfitWeaponReturn(subject.get(),linked.has_value(),clearUnlinkedWeapons.load(),outfitCombatAttempt);
            outfitReturnAttempt=returnMode;
            enchantNotice.clear(); verificationPrefer=preferEnchanted.load(); const bool clearShield=!returnMode && removeUnspecifiedShield.load() && subject->GetFormID()==0x14 &&
                !p.slotMask && !p.accessories && !p.exchangeSlots && !linked &&
                (requested!=kWearTryOn || !WeaponPreviewActive());
            performance.Mark("appearance-and-original-capture");
            // Only manual full outfits with a linked shield share the refresh.
            // The weapon path flushes after the final shield delta, before model attachment.
            ModelRefreshBatch modelRefresh(subject.get(),[actor=subject.get()] {
                EquipTiming timing{"combined-model-refresh"};actor->Update3DModel();
            },[] {SKSE::log::error("Deferred outfit model refresh failed during error recovery");},
                normalFull && linked && std::any_of(linked->items.begin(),linked->items.end(),[](const Item& item){return item.kind=="armor";}));
            auto result=ApplyEquipment(subject.get(),p,add,verificationPrefer,{},clearShield);
            performance.Mark("apply-equipment");
            if(requested==kWearTryOn) {UpdateWeaponPreviewModels(subject.get());CommitWeaponPreview();}
            else if(linked){ApplyWeaponSet(subject.get(),*linked,add,false,nullptr,outfitCombatAttempt,normalFull && replenishWeaponAmmo.load());if(returnMode)FinishOutfitWeaponReturn(subject.get(),outfitCombatAttempt);CommitWeaponPreview();}
            else if(returnMode) {
                const auto restored=RestoreOutfitWeaponReturn(subject.get(),outfitCombatAttempt);
                if(!restored.empty()){weaponReturnNotice=" Weapon return: "+restored;result+=weaponReturnNotice;}
                CommitWeaponPreview();
            } ModelRefreshBatch::FlushFor(subject.get());performance.Mark("apply-or-restore-weapons");const auto warning=result.find(" Registered enchantment not restored:"); if(warning!=std::string::npos) enchantNotice=result.substr(warning,result.find(" Weapon return: ",warning)==std::string::npos?std::string::npos:result.find(" Weapon return: ",warning)-warning); SetStatus(result); verificationActor=subject->CreateRefHandle(); verificationRemoving=false;verificationTarget=ClothingPreset(p); verificationDue=GetTickCount64()+750; verificationTicks=1;
            VerifyEquipment(true);performance.Mark("verify-and-reclaim");
        } catch (const std::exception& e) {if(outfitReturnAttempt)FinishOutfitWeaponReturn(subject.get(),outfitCombatAttempt);SetStatus(e.what());}
    }
    if(studioFollower && !saveBusy && (requested==7 || requested==8 || requested==9)) {
        try {
            if(requested==7) {
                if(FollowerAutomaticOwns(subject->GetFormID())) throw std::runtime_error("Disable automatic outfits before fixed maintenance.");
                RememberFollowerOutfit(subject.get());
                SetStatus("Follower outfit maintenance enabled.");
            } else {
                ReleaseFollowerOutfit(subject.get());
                if(requested==8) SetStatus("Follower outfit maintenance disabled.");
                else {
                    verificationTicks=0;
                    AutoManualChange(subject.get());
                    ClearActorTransmog(subject.get());
                    const auto original=DefaultFollowerOutfit(subject.get());
                    SetStatus(ApplyEquipment(subject.get(),original,true));
                    verificationActor=subject->CreateRefHandle(); verificationRemoving=false;verificationTarget=original;
                    verificationDue=GetTickCount64()+750; verificationTicks=1;
                    VerifyEquipment(true);
                }
            }
        }catch(const std::exception& e) {SetStatus(e.what());}
    }
    followerMaintained=IsFollowerOutfitMaintained(subject.get());
    auto* free = static_cast<RE::FreeCameraState*>(camera->currentState.get());
    const float radians = std::numbers::pi_v<float> / 180.f;
    const float radial = (studioFollower ? targetHeading : subject->GetAngleZ()) + orbit.load() * radians;
    const float yaw = radial + std::numbers::pi_v<float>;
    const float dist = distance.load();
    const float angle=elevation.load()*radians;
    const float planar=dist*std::cos(angle);
    const bool centered=detachedPreview.load();
    const float side = dist * std::tan(fov.load() * radians * 0.5f) * (centered ? 0.f : 0.53f) + lateral.load();
    const auto pos = subject->GetPosition();
    free->translation = {pos.x + std::sin(radial)*planar - std::cos(yaw)*side,
        pos.y + std::cos(radial)*planar + std::sin(yaw)*side, pos.z + height.load() + dist*std::sin(angle)};
    free->rotation = {pitch.load() * radians + angle, yaw};
    camera->GetRuntimeData2().worldFOV = fov.load();
    camera->rotationInput = {};
    camera->translationInput = {};
    camera->zoomInput = 0;
    cameraCentered=centered;
    photoLighting.Apply([](const PhotoLighting::Settings& settings) {
        const auto target=studioActor.get();
        const auto result=PhotoLighting::Update(target.get(),settings);
        if(result.status!=PhotoLighting::Status::Updated && result.status!=PhotoLighting::Status::Off) {
            PhotoLighting::Stop();
            SKSE::log::warn("OG-PHOTO-LIGHT stopped status={}",static_cast<int>(result.status));
        }
        return result;
    });
    photoBackdrop.Apply([](const PhotoBackdrop::Settings& settings) {
        const auto target=studioActor.get();return PhotoBackdrop::Update(target.get(),settings);
    });
    photoEffects.Apply([&](const PhotoEffects::PhotoEffectSettings& settings) {
        return PhotoEffects::Update(subject.get(), settings, photoTimeFrozen.load());
    });
}

void QueueTick() {
    if ((WorldModel::Due() || Launcher::Due() || active || command.load() || verificationTicks.load() || TransmogMaintenanceDue() || WeaponRecoveryDue() || FollowerMaintenanceDue() || AutoDue() || FollowerAutoDue()) && !pending.exchange(true)) {
        const unsigned generation = epoch.load();
        SKSE::GetTaskInterface()->AddTask([generation] {
            if (generation == epoch && ready) Tick();
            pending = false;
        });
    }
}

void CancelPhotoRetake() {
    if(!photoUpdate.Draft().empty()) DisposePortraitView(photoUpdate.Draft().generic_string());
    photoUpdate.Cancel();
    photoRetakeActive=false; photoRetakeCaptureRequested=false; photoRetakeReveal=false; photoRetakeLayoutFrames=0;
    captureDelay=0; captureRequested=false; saveBusy=false;
}
#include "PosePhotoCapture.inc"
void __stdcall OnFrame(SKSEMenuFramework::Model::EventType event) {
    if (event != SKSEMenuFramework::Model::kBeforeRender || !ready) return;
    if(photoRetakeActive && (!active || photoRetakeSerial!=studioOpenSerial.load() || !window || !window->IsOpen)) CancelPhotoRetake();
    Launcher::NewFrame();
    Launcher::SaveIfDue();
    if(!Launcher::Blocking())ProcessAutoToggle();
    SaveSettingsIfDue();
    // The framework dispatches listeners under its own lock. Never call back into
    // its registration/lookup APIs here. Game mutations go to one coalesced task.
    QueueTick();
    UpdateCapturedPhotoFeedback(active.load() && (clothingEditorInput.load() || showPhotoLighting.load() || showPosePresets.load()),studioOpenSerial.load(),saveBusy.load());
    if (active && captureRequested.exchange(false)) captureDelay = 3;
    if (active && photoRetakeActive && photoRetakeCaptureRequested.exchange(false)) captureDelay = 3;
    if (!active) {WorldModelThumbnails::Clear();captureDelay=0; previewSettled=0; ResetLivePreview();}
    else if(cameraCentered.load()!=detachedPreview.load()) {previewSettled=0; ResetLivePreview();}
    else previewSettled=std::min(previewSettled+1,4u);
    if(active && detachedPreview && previewSettled>=3) {
        try {UpdateLivePreview();}
        catch(const std::exception& e) {
            ResetLivePreview(); detachedPreview=false; previewSettled=0;
            captureDelay=0; saveBusy=false; settingsChangedAt=GetTickCount64();
            SetStatus(std::string("Preview disabled: ")+e.what());
        }
    } else if(!detachedPreview) ResetLivePreview();
    const auto lightSnapshot=photoLighting.Read();
    const bool lightSettled=photoLightingCapture.Observe(lightSnapshot.revision,lightSnapshot.applied);
    const auto backdropSnapshot=photoBackdrop.Read();
    const bool backdropSettled=photoBackdropCapture.Observe(backdropSnapshot.revision,backdropSnapshot.applied);
    const auto effects = photoEffects.Read();
    const bool effectsSettled = photoEffectsCapture.Observe(effects.revision, effects.applied);
    if (captureDelay && effects.status == PhotoEffects::Status::Unavailable) {
        captureDelay = 0;
        saveBusy = false;
        SetStatus(EquipmentText("エフェクトを表示できず、撮影を中止しました。",
            "Photo cancelled because the effect could not be displayed."));
    } else if (captureDelay && effects.status == PhotoEffects::Status::Starting && photoTimeFrozen.load()) {
        captureDelay = 0;
        saveBusy = false;
        SetStatus(EquipmentText("一時停止を解除し、エフェクトが表示されてから撮影してください。",
            "Resume the scene and wait for the effect before taking a photo."));
    }
    ProcessPosePhotoCapture(previewSettled>=3 && lightSettled && backdropSettled && effectsSettled,
        effects.status==PhotoEffects::Status::Unavailable || (effects.status==PhotoEffects::Status::Starting && photoTimeFrozen.load()));
    if (captureDelay && !PosePresets::Busy() && previewSettled>=3 && lightSettled && backdropSettled && effectsSettled && --captureDelay == 0 && active) {
        try {
            const auto file = CapturePortrait(detachedPreview.load(),photoRetakeActive.load());
            if(photoRetakeActive) {
                try {
                    if(!LoadPortraitView(file.generic_string())) throw std::runtime_error("Could not preview the new photo. Original photo kept.");
                    if(!photoUpdate.Draft().empty()) DisposePortraitView(photoUpdate.Draft().generic_string());
                    photoUpdate.Stage(file);
                    photoRetakeReveal=true;
                    SetStatus("Photo preview only. Not saved yet.");
                } catch(...) {DisposePortraitView(file.generic_string()); std::error_code ec; std::filesystem::remove(file,ec); throw;}
            } else {
            { std::scoped_lock lock(statusMutex); lastImage = file.generic_string(); }
            Preset p;
            { std::scoped_lock lock(presetsMutex); p = stagedPreset; }
            p.photo = file.filename().string();
            if(stagedWeapons) {
                auto weapon=*stagedWeapons;weapon.name=p.name+" - "+Tr("Weapons");
                weapon.photo=file.stem().string()+"-weapons.png";
                const auto image=file.parent_path()/weapon.photo;
                const auto json=presetFolder/(file.stem().string()+"-weapons.json");
                if(std::filesystem::exists(image) || std::filesystem::exists(json))throw std::runtime_error("Weapon photo destination already exists");
                bool wroteImage=false,wrotePreset=false;
                try {
                    std::filesystem::copy_file(file,image,std::filesystem::copy_options::none);
                    wroteImage=true;
                    WritePreset(weapon,json);wrotePreset=true;p.weaponPhoto=weapon.photo;
                    WritePreset(p,presetFolder/(file.stem().string()+".json"));
                }catch(...) {std::error_code error;if(wrotePreset)std::filesystem::remove(json,error);if(wroteImage)std::filesystem::remove(image,error);throw;}
                stagedWeapons.reset();
            }else WritePreset(p,presetFolder / (file.stem().string() + ".json"));
            ReloadPresets();
            {std::scoped_lock lock(presetsMutex); revealAfterSave=p;}
            SetStatus("Photo + outfit saved: " + p.name);
            if((stagedPhotoForEditor && clothingEditorInput) || showPhotoLighting)ShowCapturedPhotoFeedback(file,studioOpenSerial.load());
            }
        } catch (const std::exception& e) { SetStatus(e.what()); }
        saveBusy = false;
    }
}

void Slider(const char* name, std::atomic<float>& value, float min, float max) {
    float local = value.load();
    if (UI::SliderFloat(Label(name), &local, min, max)) { value = local; settingsChangedAt=GetTickCount64(); }
}

#include "HotkeyUI.inc"
void ProcessClothingEditorCapturePad() {
    if(!captureAllowed || saveBusy || !ClothingEditorCaptureReady())return;
    for(unsigned n=0;n<3;++n)if(RawPadPressed(capturePads[n])) {
        if(!saveBusy.exchange(true)) {
            {std::scoped_lock lock(presetsMutex);requestedName.clear();}
            command=n==0?3:n==1?5:6;
        }
        return;
    }
}
void SaveCameraSlot() {
    if(cameraSlot==0) return; // Slot 1 is always the built-in rescue composition.
    if(!cameraBankWritable) {SetStatus("Camera presets could not be read; writing is disabled."); return;}
    auto next=cameraBank;
    next[cameraSlot]=StudioSettings{distance.load(),height.load(),orbit.load(),pitch.load(),fov.load()};
    next[cameraSlot]->lateral=lateral.load(); next[cameraSlot]->elevation=elevation.load();
    try {WriteCameraBank(next,cameraBankFile); cameraBank=std::move(next); SetStatus("Camera preset saved: "+std::to_string(cameraSlot+1));}
    catch(const std::exception& e){SetStatus(e.what());}
}
void RenderCameraSettings() {
    if(UI::Checkbox(Tr("Invert gamepad Y axis"),&invertPadY))SaveSettingsIfDue(true);
    if(UI::Checkbox(Tr("Invert right-drag Y axis"),&invertMouseY))SaveSettingsIfDue(true);
    Slider("Distance",distance,10,400); Slider("Horizontal position",lateral,-150,150); Slider("Vertical position",height,-20,180);
    Slider("Orbit",orbit,-180,180); Slider("Look up / down",elevation,-60,60); Slider("Field of view",fov,35,90);
    if(UI::CollapsingHeader(Label("Fine angle adjustment"))) Slider("Pitch",pitch,-25,25);
    UI::TextUnformatted(Tr("Camera and display settings save automatically."));
    int shownSlot=cameraSlot+1;
    if(UI::SliderInt(Label("Camera preset slot"),&shownSlot,1,7)) cameraSlot=shownSlot-1;
    static int nameSlot=-1;
    static char cameraName[256]{};
    if(nameSlot!=cameraSlot) {
        nameSlot=cameraSlot;
        const auto& name=cameraBank.names[cameraSlot];
        std::copy(name.begin(),name.end(),cameraName);cameraName[name.size()]='\0';
    }
    UI::BeginDisabled(!cameraBankWritable);
    UI::InputText(Label("Camera preset name"),cameraName,sizeof(cameraName));
    if(UI::Button(Label("Save camera preset name"))) {
        auto next=cameraBank;next.names[cameraSlot]=cameraName;
        try {WriteCameraBank(next,cameraBankFile);cameraBank=std::move(next);SetStatus("Camera preset saved: "+std::to_string(cameraSlot+1));}
        catch(const std::exception& e) {SetStatus(e.what());}
    }
    UI::EndDisabled();
    UI::BeginDisabled(cameraSlot==0);
    if(UI::Button(Label("Save current camera to selected slot"))) SaveCameraSlot();
    UI::EndDisabled();
    if(cameraSlot==0) UI::TextUnformatted(Tr("Default camera (fixed)"));
    if(cameraBank[0] && UI::Button(Label("Load previous custom slot 1"))) {
        const auto& s=*cameraBank[0]; distance=s.distance; height=s.height; orbit=s.orbit; pitch=s.pitch; fov=s.fov; lateral=s.lateral; elevation=s.elevation;
        settingsChangedAt=GetTickCount64();
    }


}
void DrawColumnCountIcon(float buttonHeight);
void RenderPhotoPauseButton(const char* id,float side) {
    auto* draw=UI::GetWindowDrawList();
    const auto color=UI::GetColorU32(UI::ImGuiCol_Text);
    const bool frozen=photoTimeFrozen.load(), owned=photoPauseOwned.load();
    UI::BeginDisabled((frozen && !owned) || PosePresets::Busy());
    // Keep the action visible in every theme and preserve state colors on hover/press.
    UI::PushStyleColor(UI::ImGuiCol_Button,frozen ? UI::ImVec4{.55f,.43f,.19f,1.f} : UI::ImVec4{.16f,.36f,.56f,1.f});
    UI::PushStyleColor(UI::ImGuiCol_ButtonHovered,frozen ? UI::ImVec4{.65f,.51f,.23f,1.f} : UI::ImVec4{.21f,.46f,.70f,1.f});
    UI::PushStyleColor(UI::ImGuiCol_ButtonActive,frozen ? UI::ImVec4{.48f,.36f,.15f,1.f} : UI::ImVec4{.12f,.29f,.47f,1.f});
    if(UI::Button(id,{side,side})) photoPauseRequested=true;
    UI::PopStyleColor(3);
    const auto pauseMin=UI::GetItemRectMin();
    if(frozen) {
        UI::ImDrawListManager::AddTriangleFilled(draw,{pauseMin.x+side*.35f,pauseMin.y+side*.23f},{pauseMin.x+side*.77f,pauseMin.y+side*.50f},{pauseMin.x+side*.35f,pauseMin.y+side*.77f},color);
    } else {
        for(float x:{.29f,.57f}) UI::ImDrawListManager::AddRectFilled(draw,{pauseMin.x+side*x,pauseMin.y+side*.25f},{pauseMin.x+side*(x+.14f),pauseMin.y+side*.75f},color,0,0);
    }
    UI::EndDisabled();
    if(UI::IsItemHovered(UI::ImGuiHoveredFlags_AllowWhenDisabled)) UI::SetTooltip("%s",Tr(frozen && !owned?"Time is already paused by another feature.":"Pause or resume the game. You can also double-click the right-hand viewing area."));
}
#include "PhotoBackdropUI.inc"
#include "PhotoLightingUI.inc"
#include "PhotoEffectsUI.inc"
#include "PosePresetUI.inc"
void RenderCameraSlots(bool retakeColumns=false) {
    UI::BeginDisabled(saveBusy);
    // A font-independent settings toggle keeps the toolbar compact in both languages.
    const float side=UI::GetFrameHeight();
    if(UI::GetWindowPos().x+UI::GetWindowWidth()-UI::GetStyle()->WindowPadding.x-UI::GetItemRectMax().x>side+UI::GetStyle()->ItemSpacing.x) UI::SameLine();
    if(showCameraSettings) UI::PushStyleColor(UI::ImGuiCol_Button,{.55f,.43f,.19f,1.f});
    const bool cameraSettingsClicked=UI::Button("##cameraSettings",{side,side});
    if(showCameraSettings) UI::PopStyleColor();
    if(cameraSettingsClicked) showCameraSettings=!showCameraSettings;
    const auto a=UI::GetItemRectMin();
    auto* draw=UI::GetWindowDrawList();
    const auto color=UI::GetColorU32(UI::ImGuiCol_Text);
    const float stroke=std::max(1.f,side*.055f);
    UI::ImDrawListManager::AddRect(draw,{a.x+side*.10f,a.y+side*.30f},{a.x+side*.90f,a.y+side*.82f},color,side*.06f,0,stroke);
    UI::ImDrawListManager::AddLine(draw,{a.x+side*.30f,a.y+side*.30f},{a.x+side*.37f,a.y+side*.17f},color,stroke);
    UI::ImDrawListManager::AddLine(draw,{a.x+side*.37f,a.y+side*.17f},{a.x+side*.63f,a.y+side*.17f},color,stroke);
    UI::ImDrawListManager::AddLine(draw,{a.x+side*.63f,a.y+side*.17f},{a.x+side*.70f,a.y+side*.30f},color,stroke);
    UI::ImDrawListManager::AddCircle(draw,{a.x+side*.50f,a.y+side*.56f},side*.17f,color,20,stroke);
    if(UI::IsItemHovered()) UI::SetTooltip("%s",Tr("Click to open or close camera settings."));
    for(int n=0;n<7;++n) {
        if(UI::GetWindowPos().x+UI::GetWindowWidth()-UI::GetStyle()->WindowPadding.x-UI::GetItemRectMax().x>UI::GetFrameHeight()+UI::GetStyle()->ItemSpacing.x) UI::SameLine();
        if(n==cameraSlot) UI::PushStyleColor(UI::ImGuiCol_Button,{.55f,.43f,.19f,1.f});
        const bool clicked=UI::Button((std::to_string(n+1)+"##camera").c_str(),{UI::GetFrameHeight(),0});
        if(n==cameraSlot) UI::PopStyleColor();
        if(UI::IsItemHovered()) {
            if(!cameraBank.names[n].empty()) UI::SetTooltip("%s",cameraBank.names[n].c_str());
            else if(n==0) UI::SetTooltip("%s",Tr("Default camera (fixed)"));
            else UI::SetTooltip(Tr(cameraBank[n]?"Load camera preset %d":"Camera preset %d is empty"),n+1);
        }
        if(clicked) {
            cameraSlot=n;
            if(n==0 || cameraBank[n]) {
                const auto s=n==0 ? StudioSettings{} : *cameraBank[n]; distance=s.distance; height=s.height; orbit=s.orbit; pitch=s.pitch; fov=s.fov; lateral=s.lateral; elevation=s.elevation;
                settingsChangedAt=GetTickCount64();
            } else SetStatus("Empty camera slot: "+std::to_string(n+1));
        }
    }
    // Separate camera, lighting and pause controls, wrapping instead of clipping.
    const auto nextGroup=[side] {
        const float gap=UI::GetStyle()->ItemSpacing.x*2.f;
        if(UI::GetWindowPos().x+UI::GetWindowWidth()-UI::GetStyle()->WindowPadding.x-UI::GetItemRectMax().x>side+gap) UI::SameLine(0,gap);
    };
    nextGroup(); RenderPhotoLightingButton(side);
    nextGroup(); RenderPosePresetButton(side);
    nextGroup();
    RenderPhotoPauseButton("##photoPause",side);
    if(retakeColumns) {
        const float width=side+20.f;
        const auto* toolbarStyle=UI::GetStyle();
        const float modeWidth=std::max(UI::CalcTextSize(Tr("Normal")).x,UI::CalcTextSize(Tr("Portrait")).x)+toolbarStyle->FramePadding.x*2.f;
        const float groupWidth=width+2.f*modeWidth+2.f*toolbarStyle->ItemSpacing.x;
        const float right=UI::GetCursorPosX()+UI::GetContentRegionAvail().x;
        const float groupX=std::max(UI::GetCursorPosX(),right-groupWidth);
        const float previousRight=UI::GetItemRectMax().x-UI::GetWindowPos().x;
        const char* notice=photoUpdate.Draft().empty()?nullptr:Tr("Photo preview only. Not saved yet.");
        bool noticeDrawn=false;
        if(previousRight+toolbarStyle->ItemSpacing.x*2.f<=groupX) {
            UI::SameLine();
        } else if(notice && UI::GetCursorPosX()+UI::CalcTextSize(notice).x+toolbarStyle->ItemSpacing.x*2.f<=groupX) {
            // Share the folded toolbar row without overlapping translated text.
            UI::AlignTextToFramePadding();
            UI::TextColored({1.f,.8f,.35f,1.f},"%s",notice);
            noticeDrawn=true;
            UI::SameLine();
        }
        UI::SetCursorPosX(groupX);
        if(UI::Button("##retakeColumns",{width,side})) {
            GalleryColumns()=GalleryColumns()==6?2:GalleryColumns()+1;
            // ImGui clamps against the previous frame's content height. Keep
            // revealing the same photo until the new grid's extent has settled.
            photoRetakeReveal=true; photoRetakeLayoutFrames=3;
            SaveSettingsIfDue(true);
        }
        DrawColumnCountIcon(side);
        if(UI::IsItemHovered()) UI::SetTooltip(Tr("Columns: %d (click to cycle)"),ThumbnailColumns(GalleryColumns(),GalleryPortrait()));
        for(int mode=0;mode<2;++mode) {
            UI::SameLine();
            const bool selectedMode=GalleryPortrait()==(mode==1);
            if(selectedMode) UI::PushStyleColor(UI::ImGuiCol_Button,{.55f,.43f,.19f,1.f});
            const bool clicked=UI::Button((std::string(Tr(mode?"Portrait":"Normal"))+"##retakeMode").c_str(),{modeWidth,side});
            if(selectedMode) UI::PopStyleColor();
            if(UI::IsItemHovered()) UI::SetTooltip("%s",Tr("Click to switch between normal and portrait thumbnails."));
            if(clicked && !selectedMode) {
                GalleryPortrait()=mode==1; if(!showPosePresets)thumbnailModeChanged=true;
                photoRetakeReveal=true; photoRetakeLayoutFrames=3;
                SaveSettingsIfDue(true);
            }
        }
        if(notice && !noticeDrawn) {
            UI::PushStyleColor(UI::ImGuiCol_Text,{1.f,.8f,.35f,1.f});
            UI::TextWrapped("%s",notice);
            UI::PopStyleColor();
        }
    }
    UI::EndDisabled();
    if(showCameraSettings) RenderCameraSettings();
}
#include "MissingCheck.inc"
void DrawColumnCountIcon(float buttonHeight) {
    const auto a=UI::GetItemRectMin(), b=UI::GetItemRectMax();
    const float side=buttonHeight*.28f, gap=buttonHeight*.12f;
    const float x=(a.x+b.x)*.5f-side-gap*.5f, y=(a.y+b.y)*.5f-side-gap*.5f;
    auto* draw=UI::GetWindowDrawList();
    for(int row=0;row<2;++row) for(int col=0;col<2;++col) {
        const UI::ImVec2 p{x+col*(side+gap),y+row*(side+gap)};
        UI::ImDrawListManager::AddRectFilled(draw,p,{p.x+side,p.y+side},0xFFE0E0E0,0,0);
    }
}
void RenderPhotoRetakeControls() {
    captureAllowed=false;
    UI::TextWrapped(Tr("Updating photo: %s"),photoRetakeName.c_str());
    UI::TextWrapped("%s",Tr("Only the photo changes. Saved equipment and automatic outfit assignments stay unchanged."));
    UI::TextWrapped("%s",Tr("The photo uses the current appearance, which may differ from this outfit's saved equipment."));
    const bool review=!photoUpdate.Draft().empty();
    UI::BeginDisabled(saveBusy);
    if(review) {
        if(!saveBusy && (UI::Button(Label("Use this photo")) || PadPressed(UI::ImGuiKey_GamepadFaceDown,false))) {
            try {
                // Invalidate before the next draw; never release a texture referenced by this frame.
                DisposePortraitView(photoUpdate.Target().generic_string());DisposeClothingPhotoView(photoUpdate.Target().generic_string());
                photoUpdate.Commit();
                CancelPhotoRetake();
                SetStatus("Photo updated. Equipment and assignments unchanged.");
                framePadEdges=framePadRepeat=0;
            } catch(const std::exception& e) {SetStatus(e.what());}
        }
        if(UI::IsItemHovered()) UI::SetTooltip("%s / A",Tr("Use this photo"));
        UI::SameLine();
    }
    const bool shoot=UI::Button(Label(review?"Retake":"Take photo")) || RawPadPressed(capturePads[0]);
    if(UI::IsItemHovered()) UI::SetTooltip(Tr("Capture / retake: %s"),CaptureHint(0).c_str());
    UI::SameLine();
    const bool cancel=UI::Button(Label("Cancel")) || PadPressed(UI::ImGuiKey_GamepadFaceRight,false);
    if(UI::IsItemHovered()) UI::SetTooltip("%s",Tr("B: cancel"));
    UI::EndDisabled();
    if(photoRetakeActive && !saveBusy && cancel) {
        CancelPhotoRetake(); SetStatus("Photo update cancelled. Original photo kept.");
        framePadEdges=framePadRepeat=0;
    } else if(photoRetakeActive && !saveBusy && shoot) {
        saveBusy=true; photoRetakeCaptureRequested=true;
    }
    if(photoRetakeActive) {
        RenderCameraSlots(true);
    }
}
#include "PresetEditUI.inc"
#include "EquipmentRemovalUI.inc"
LauncherSpellIconInfo ResolveLauncherSpellIcon(const Item& item) {
    auto* form=ResolveItem(item);auto* spell=form?form->As<RE::SpellItem>():nullptr;
    if(!spell)return {};
    auto school=LauncherSpellSchool::Unknown;auto element=LauncherSpellElement::Unknown;
    using AV=RE::ActorValue;
    switch(spell->GetAssociatedSkill()) {
    case AV::kAlteration:school=LauncherSpellSchool::Alteration;break;
    case AV::kIllusion:school=LauncherSpellSchool::Illusion;break;
    case AV::kDestruction:school=LauncherSpellSchool::Destruction;break;
    case AV::kConjuration:school=LauncherSpellSchool::Conjuration;break;
    case AV::kRestoration:school=LauncherSpellSchool::Restoration;break;
    default:break;
    }
    if(school==LauncherSpellSchool::Destruction) {
        const auto* effect=spell->GetCostliestEffectItem();
        if(effect && effect->baseEffect)switch(effect->baseEffect->data.resistVariable) {
        case AV::kResistFire:element=LauncherSpellElement::Fire;break;
        case AV::kResistFrost:element=LauncherSpellElement::Frost;break;
        case AV::kResistShock:element=LauncherSpellElement::Shock;break;
        default:break;
        }
    }
    return {LauncherChooseSpellIcon(school,element),spell->IsTwoHanded()};
}
#include "VoiceIconUI.inc"
std::string RandomAutoTitle(const std::string&);
void DrawAutoRandomMark(UI::ImVec2,UI::ImVec2);
void RenderGalleryColumnButton() {
    const float height=UI::GetFrameHeight();
    if(UI::Button("##galleryCycleColumns",{height+UiPx(20.f),height})) {GalleryColumns()=GalleryColumns()==6?2:GalleryColumns()+1;SaveSettingsIfDue(true);}
    DrawColumnCountIcon(height);
    if(UI::IsItemHovered()){UI::SetTooltip(Tr("Columns: %d (click to cycle)"),ThumbnailColumns(GalleryColumns(),GalleryPortrait()));}
}
#include "GalleryToolbarUI.inc"
#include "GalleryColumnsShortcutUI.inc"
#include "DetailedLogUI.inc"
#include "GalleryBrowser.inc"
bool ClothingSetVisible(const Preset& preset) {
    const auto it=library.labels.find(preset.photo);
    return it==library.labels.end() || !it->second.deleted;
}
const Library& ClothingPickerLibrary(){return library;}
bool ClothingPickerPad(UI::ImGuiKey key,bool repeat){return PadPressed(key,repeat);}
bool ClothingConfirmHeld(){return !(openingPadBlock.load()&4096) && (((physicalPadHeld.load()|padHeld.load())&4096) || UI::IsKeyDown(UI::ImGuiKey_GamepadFaceDown));}
std::uint64_t ClothingConfirmNow(){return GetTickCount64();}
bool ClothingPickerPreviewContains(float x,float y,float width,float height) {
    const auto rect=detachedPreview.load()?previewRect:std::array<float,4>{.54f,.08f,.45f,.84f};
    return x>=rect[0]*width && x<(rect[0]+rect[2])*width && y>=rect[1]*height && y<(rect[1]+rect[3])*height;
}
bool ClothingEditorPreviewTogglePressed() {
    return !SinglePadShortcut(128,gamepadHotkey,gamepadSubkeys[0]) && !SinglePadShortcut(128,autoGamepad,gamepadSubkeys[1]) &&
        gamepadSubkeys[0]!=128 && gamepadSubkeys[1]!=128 &&
        !SinglePadShortcut(128,Launcher::pad,Launcher::padSub) && Launcher::padSub!=128 &&
        capturePads[0]!=128 && capturePads[1]!=128 && capturePads[2]!=128 && RawPadPressed(128,false);
}
bool ClothingEditorSortPressed() {
    return !SinglePadShortcut(16,gamepadHotkey,gamepadSubkeys[0]) && !SinglePadShortcut(16,autoGamepad,gamepadSubkeys[1]) &&
        capturePads[0]!=16 && capturePads[1]!=16 && capturePads[2]!=16 && RawPadPressed(16,false);
}

#include "AutoOutfitUI.inc"
#include "WeaponLauncherUI.inc"

#include "FirstUseSetupUI.inc"
void __stdcall RenderStudio() {
    static PreviewStickOrbit previewStick;
    if(photoRetakeActive && (!active || photoRetakeSerial!=studioOpenSerial.load())) CancelPhotoRetake();
    DrainOrganizerTextures();
    WeaponAssignment::NewFrame();
    organizerFrame=false;
    ProcessCapturedHotkey();
    if(Launcher::editor){previewStick.Reset();Launcher::RenderEditor();return;}
    static char name[160]{};
    UpdatePadFrame();
    const bool toolbarPopup=UI::IsPopupOpen(nullptr,UI::ImGuiPopupFlags_AnyPopupId);
    const bool toolbarOwner=!showPhotoLighting && !showPosePresets && !clothingEditorInput && !photoRetakeActive && !organizer.active && !WeaponAssignment::open && !autoPanel && !NeedsUpgradePrompt();
    const bool toolbarCanSwitch=toolbarOwner && !toolbarPopup && !galleryToolbar.popupOpen && !saveBusy && !command.load() && !verificationTicks && !craftActive && !bindingMode && !helpOpen && (!UI::GetIO()->WantTextInput || galleryToolbar.toolbar);
    const bool r3Available=!SinglePadShortcut(128,gamepadHotkey,gamepadSubkeys[0]) && !SinglePadShortcut(128,autoGamepad,gamepadSubkeys[1]) && gamepadSubkeys[0]!=128 && gamepadSubkeys[1]!=128 && capturePads[0]!=128 && capturePads[1]!=128 && capturePads[2]!=128;
    const bool toolbarShoulder=(framePadEdges&GalleryToolbarNavigation::Shoulders)!=0;
    const bool toolbarBack=PadPressed(UI::ImGuiKey_GamepadFaceRight,false) && !UI::GetIO()->WantTextInput;
    galleryToolbar.Update(studioOpenSerial.load(),toolbarOwner,toolbarCanSwitch,r3Available && PadPressed(UI::ImGuiKey_GamepadR3,false),toolbarShoulder,toolbarBack);
    if(galleryToolbar.transition){UI::ClearActiveID();framePadEdges=galleryToolbar.PhotoFrame(framePadEdges);framePadRepeat=galleryToolbar.PhotoFrame(framePadRepeat);}

    if(framePadEdges || UI::IsKeyDown(UI::ImGuiKey_GamepadLStickUp) || UI::IsKeyDown(UI::ImGuiKey_GamepadLStickDown) ||
       UI::IsKeyDown(UI::ImGuiKey_GamepadLStickLeft) || UI::IsKeyDown(UI::ImGuiKey_GamepadLStickRight)) galleryPadPointer=true;
    // SMF shares its ImGui context. Suppress hover only during this callback and
    // restore IO before another mod draws; do not warp the OS cursor or set global NoMouse.
    const bool hideGalleryPointer=galleryPadPointer.load();
    PointerPositionScope pointerPosition(*UI::GetIO(),hideGalleryPointer);
    struct CursorScope {
        bool hidden;
        ~CursorScope() {if(hidden) UI::SetMouseCursor(UI::ImGuiMouseCursor_None);}
    } cursorScope{hideGalleryPointer};
    if(UI::IsKeyPressed(UI::ImGuiKey_Escape,false)) GALLERY_DIAG("OG-OPEN-DIAG UI Escape");
    static unsigned openedSerial{};


    if(openedSerial!=studioOpenSerial.load()) {openedSerial=studioOpenSerial.load(); showCameraSettings=false; autoPanel=false;galleryCategory=ResolveStartupTab(startupTab,library);}


    const auto display = UI::GetIO()->DisplaySize;
    const auto framebuffer = UI::GetIO()->DisplayFramebufferScale;
    const auto surface = ReadLayoutSurface();
    const auto layout = ResolveLayoutSize({display.x,display.y},{framebuffer.x,framebuffer.y},surface);
    const UI::ImVec2 screen{layout.width,layout.height};
    // Shared style/font scale is restored at callback exit, including early returns.
    ScopedGalleryScale scaleScope(screen,uiZoom);
    static unsigned diagnosticSerial{}, diagnosticSample{};
    static ULONGLONG diagnosticDue{};
    if(diagnosticSerial!=studioOpenSerial.load()) {
        diagnosticSerial=studioOpenSerial.load(); diagnosticSample=0; diagnosticDue=0;
    }
    const bool diagnosticNow=diagnosticSample<3 && GetTickCount64()>=diagnosticDue;
    UI::SetNextWindowPos({screen.x*0.01f, screen.y*0.015f}, UI::ImGuiCond_Always);
    UI::SetNextWindowSize({screen.x*0.515f, screen.y*0.97f}, UI::ImGuiCond_Always);
    bool opened = true;
    const bool assignmentFrame=WeaponAssignment::open;
    if(uiBackgroundOpacity>=0.f) UI::SetNextWindowBgAlpha(NormalizeUiBackgroundOpacity(uiBackgroundOpacity));
    if (UI::Begin("Outfit Gallery", &opened, GalleryToolbarWindowFlags(UI::ImGuiWindowFlags_NoResize | UI::ImGuiWindowFlags_NoMove | UI::ImGuiWindowFlags_NoCollapse | UI::ImGuiWindowFlags_NoNavInputs | UI::ImGuiWindowFlags_NoTitleBar | UI::ImGuiWindowFlags_NoScrollbar | UI::ImGuiWindowFlags_NoScrollWithMouse | ClothingEditorBackgroundFlags(clothingEditorInput || showPhotoLighting || showPosePresets)))) {
        LogStudioUi();
        if(assignmentFrame) {
            UI::TextUnformatted("Outfit Gallery"); UI::SameLine();
            if(UI::Button(Tr("Close")))opened=false;
            UI::Separator();
        } else if(photoRetakeActive) {
            const auto titlePos=UI::GetCursorPos();
            const float closeSide=UI::GetFrameHeight();
            const float closeX=titlePos.x+UI::GetContentRegionAvail().x-closeSide;
            UI::AlignTextToFramePadding(); UI::TextUnformatted("Outfit Gallery");
            UI::SetCursorPos({closeX,titlePos.y});
            if(UI::Button("X##closePhotoRetake",{closeSide,closeSide})) opened=false;
            UI::Separator();
        } else {BeginGalleryToolbarControls();RenderGalleryTitle(opened);EndGalleryToolbarControls();}
        if(RenderUpgradeChoice()) {previewStick.Reset();UI::End();if(!opened)command=2;return;}
        if(diagnosticNow) {
            ++diagnosticSample; diagnosticDue=GetTickCount64()+1500;
            const auto size=UI::GetWindowSize(), pos=UI::GetWindowPos();
            SKSE::log::info("UI-SCALE-TEST1 open={} sample={} display={}x{} framebuffer={}x{} swap={}x{} buffer={}x{} viewport={}x{} valid={} layout={}x{} corrected={} actualWindow={}x{} position={},{} font={} detached={} uiScale={} uiZoom={}",
                diagnosticSerial,diagnosticSample,display.x,display.y,framebuffer.x,framebuffer.y,
                surface.swap.width,surface.swap.height,surface.buffer.width,surface.buffer.height,
                surface.viewport.width,surface.viewport.height,surface.valid,screen.x,screen.y,
                screen.x!=display.x || screen.y!=display.y,size.x,size.y,pos.x,pos.y,UI::GetFontSize(),detachedPreview.load(),uiFrameScale,uiZoom);
        }
        UI::BeginChild("Gallery contents",{0,0},0,GalleryToolbarWindowFlags(UI::ImGuiWindowFlags_NoNavInputs,true));
        if(galleryToolbar.entered)galleryToolbar.savedScroll=UI::GetScrollY();
        if(galleryToolbar.returned)UI::SetScrollY(galleryToolbar.savedScroll);
        if(assignmentFrame) WeaponAssignment::Left();
        else {
        BeginGalleryToolbarControls();
        if(photoRetakeActive) RenderPhotoRetakeControls();
        else {
        float targetRowRight=-1.f;
        if(studioFollower) {
            std::string targetName; {std::scoped_lock lock(statusMutex); targetName=studioActorName;}
            UI::Text(Tr("Follower: %s"),targetName.c_str());
            UI::BeginDisabled(saveBusy || verificationTicks.load()!=0 || FollowerAutomaticOwns(studioActorID.load()));
            bool keep=followerMaintained.load();
            if(UI::Checkbox(Tr("Maintain this follower's outfit"),&keep)) command=keep?7:8;
            if(UI::IsItemHovered()) UI::SetTooltip("%s",Tr("Checks every 5 seconds while closed. Missing items or repeated conflicts disable maintenance."));
            UI::SameLine();
            if(UI::Button(Tr("Restore standard outfit"))) command=9;
            targetRowRight=UI::GetItemRectMax().x-UI::GetWindowPos().x;
            UI::EndDisabled();
            if(UI::IsItemHovered()) UI::SetTooltip("%s",Tr("Disables maintenance and restores standard armor. Given items and weapons are kept."));
        }
        if(!studioFollower && followerTargeting) {
            UI::TextUnformatted(Tr("Target: Player"));
            targetRowRight=UI::GetItemRectMax().x-UI::GetWindowPos().x;
        }
        const auto* rowStyle=UI::GetStyle();
        const float modeWidth=std::max(UI::CalcTextSize(Tr("Normal")).x,UI::CalcTextSize(Tr("Portrait")).x)+rowStyle->FramePadding.x*2.f;
        const float nameLabelWidth=UI::CalcTextSize(Tr("Preset name")).x;
        const float nameGap=std::max(rowStyle->ItemSpacing.x*2.f,UI::GetFontSize()*.65f);
        // Reserve the right-hand controls first. Only the name field stretches,
        // leaving a deliberate gap after its label at both FHD and WQHD.
        const float rowStart=UI::GetCursorPosX();
        const float rowRight=rowStart+UI::GetContentRegionAvail().x;
        const float helpX=rowRight-UI::GetFrameHeight();
        const float modeX=helpX-rowStyle->ItemSpacing.x*2.f-modeWidth*2.f;
        if(showPosePresets) {
            const float columnsX=std::max(rowStart,modeX-rowStyle->ItemSpacing.x-UI::GetFrameHeight()-UiPx(20.f));
            if(targetRowRight>=0.f && targetRowRight+rowStyle->ItemSpacing.x*2.f<=columnsX)UI::SameLine();
            UI::SetCursorPosX(columnsX);RenderGalleryColumnButton();UI::SameLine();
        } else if(!compactGallery) {
            UI::SetNextItemWidth(std::max(32.f,modeX-nameGap-nameLabelWidth-rowStyle->ItemInnerSpacing.x-rowStart));
            UI::InputText(Label("Preset name"),name,sizeof(name));
            UI::SameLine();
        } else {
            const float organizeWidth=UI::CalcTextSize(Tr("Organize gallery")).x+rowStyle->FramePadding.x*2.f;
            const float organizeX=std::max(rowStart,modeX-rowStyle->ItemSpacing.x-organizeWidth);
            const float columnsX=std::max(rowStart,organizeX-rowStyle->ItemSpacing.x-UI::GetFrameHeight()-UiPx(20.f));
            // Use measured item bounds: translations and font scaling may need a second row.
            if(targetRowRight>=0.f && targetRowRight+rowStyle->ItemSpacing.x*2.f<=columnsX)
                UI::SameLine();
            UI::SetCursorPosX(columnsX);RenderGalleryColumnButton();UI::SameLine();
            UI::SetCursorPosX(organizeX);
            UI::BeginDisabled(saveBusy);
            if(UI::Button(Label("Organize gallery"))) compactOrganizeRequested=true;
            if(missingCheckFocused) UI::ImDrawListManager::AddRect(UI::GetWindowDrawList(),UI::GetItemRectMin(),UI::GetItemRectMax(),0xFF30C8FF,0,0,3.f);
            UI::EndDisabled();
            UI::SameLine();
        }
        UI::SetCursorPosX(modeX);
        UI::BeginDisabled(saveBusy);
        for(int mode=0;mode<2;++mode) {
            if(mode) UI::SameLine();
            const bool selectedMode=GalleryPortrait()==(mode==1);
            const auto modeLabel=std::string(Tr(mode?"Portrait":"Normal"))+(mode?"###portraitMode":"###normalMode");
            if(selectedMode) UI::PushStyleColor(UI::ImGuiCol_Button,{.55f,.43f,.19f,1.f});
            const bool pressed=UI::Button(modeLabel.c_str(),{modeWidth,0});
            if(selectedMode) UI::PopStyleColor();
            if(layoutButtonFocused && selectedMode) UI::ImDrawListManager::AddRect(UI::GetWindowDrawList(),UI::GetItemRectMin(),UI::GetItemRectMax(),0xFF30C8FF,0,0,3.f);
            if(UI::IsItemHovered()) UI::SetTooltip("%s",Tr("Click to switch between normal and portrait thumbnails."));
            if(pressed && !selectedMode) {
                GalleryPortrait()=mode==1; if(!showPosePresets)thumbnailModeChanged=true; SaveSettingsIfDue(true);
            }
        }
        UI::EndDisabled();
        UI::SameLine(); UI::SetCursorPosX(helpX);
        if(UI::Button("?##help",{UI::GetFrameHeight(),0})) helpOpen=!helpOpen;

        UI::BeginDisabled(saveBusy || !ClothingEditorCaptureReady());

        if (UI::Button(Label("Save outfit"))) {
            if (!saveBusy.exchange(true)) {
                { std::scoped_lock lock(presetsMutex); requestedName = compactGallery ? "" : name; }
                command = 3;
            }
        }
        if(UI::IsItemHovered()) UI::SetTooltip("%s\n%s",Tr("Register worn armor and clothing. Applying keeps weapons and ammunition."),CaptureHint(0).c_str());
        UI::EndDisabled();
        UI::SameLine();
        UI::BeginDisabled(saveBusy || !ClothingEditorCaptureReady());
        if(UI::Button(Label("Save headgear")) && !saveBusy.exchange(true)) {
            {std::scoped_lock lock(presetsMutex); requestedName=compactGallery ? "" : name;} command=5;
        }
        if(UI::IsItemHovered()) UI::SetTooltip("%s\n%s",Tr("Register head equipment. Applying keeps clothes and weapons."),CaptureHint(1).c_str());
        UI::EndDisabled();
        UI::SameLine();
        UI::BeginDisabled(saveBusy || !ClothingEditorCaptureReady());
        if(UI::Button(Label("Save accessories")) && !saveBusy.exchange(true)) {
            {std::scoped_lock lock(presetsMutex); requestedName=compactGallery ? "" : name;} command=6;
        }
        if(UI::IsItemHovered()) UI::SetTooltip("%s\n%s",Tr("Wear only the accessories to register. Applying adds or replaces their slots."),CaptureHint(2).c_str());
        UI::EndDisabled();
        RenderCameraSlots();
        UI::SameLine();
        const float removeAvailable=UI::GetContentRegionAvail().x;
        const float removeTextWidth=UI::CalcTextSize(Tr("Remove equipment")).x+UI::GetStyle()->FramePadding.x*2.f;
        const bool compactRemoval=removeAvailable<removeTextWidth;
        const float removalWidth=compactRemoval?UI::GetFrameHeight():removeTextWidth;
        UI::SetCursorPosX(UI::GetCursorPosX()+std::max(0.f,removeAvailable-removalWidth));
        UI::BeginDisabled(clothingEditorInput);RenderEquipmentRemoval(compactRemoval);UI::EndDisabled();
        }
        if(clothingEditorInput)clothingEditorTop=UI::GetCursorScreenPos().y;
        if (showEquipmentTools && !showPhotoLighting && !showPosePresets && !autoPanel && !photoRetakeActive && !studioFollower && !clothingEditorInput) RenderRandomTryOn();
        EndGalleryToolbarControls();
        std::string text, image;
        { std::scoped_lock lock(statusMutex); text = status; image = lastImage; }
        if(!text.empty() && !(photoRetakeActive && text=="Photo preview only. Not saved yet.") && text!="Adjust composition and press F9/Y to save." && text!="Save equipment with F9; click a photo to apply a preset.") UI::TextWrapped(Tr("%s"), StatusText(text).c_str());
        UI::Separator();
        if(autoPanel) UI::TextWrapped("%s",Tr("Select or drag a photo to assign it. Clicking photos here does not equip them."));
        UI::PushStyleVar(UI::ImGuiStyleVar_DisabledAlpha,1.f);
        UI::BeginDisabled(photoRetakeActive && !showPhotoLighting && !showPosePresets);
        // A that opened another controller must not become its first action.
        if(galleryToolbar.toolbar && (compactOrganizeRequested || clothingEditorInput || autoPanel))framePadEdges=framePadRepeat=0;
        if(showPhotoLighting) {framePadEdges=framePadRepeat=0;RenderPhotoLightingPanel();}
        else if(showPosePresets) {framePadEdges=framePadRepeat=0;captureAllowed=false;RenderPosePresetPanel();}
        else if(!clothingEditorInput) RenderBrowser(addMissing);
        else captureAllowed=false;
        UI::EndDisabled();
        UI::PopStyleVar();
        }
        UI::EndChild();
    }
    UI::End();
    if(assignmentFrame) {
        if(WeaponAssignment::open)WeaponAssignment::Right(screen);
        if(!opened) {WeaponAssignment::Close();command=2;}
        return;
    }
    if(organizerFrame) return; // Modal owns Escape/pad and hides the preview/auto panel.
    // Lighting temporarily occupies the editor's left area without ending its session.
    if(!showPhotoLighting && !showPosePresets)RenderTryOnDialogs();
    if(helpOpen) {
        UI::SetNextWindowSize({screen.x*.40f,screen.y*.60f},UI::ImGuiCond_FirstUseEver);
        if(UI::Begin(Label("Help"),&helpOpen,UI::ImGuiWindowFlags_NoCollapse)) {
            UI::TextWrapped(Tr("1. Wear the items to register, then use a registration button or its assigned key."));
            UI::TextWrapped(Tr("Outfit: register worn armor and clothing; weapons and ammunition are excluded."));
            UI::Text("%s",CaptureHint(0).c_str());
            UI::TextWrapped(Tr("Head: register head equipment only."));
            UI::Text("%s",CaptureHint(1).c_str());
            UI::TextWrapped(Tr("Accessories: wear only the items you want to add, then register."));
            UI::Text("%s",CaptureHint(2).c_str());
            UI::Spacing(); UI::Spacing();
            UI::TextWrapped(Tr("Select a photo below to apply its equipment."));
            UI::TextWrapped(Tr("Text tabs: replace the full outfit (organize with tabs)."));
            UI::TextWrapped(Tr("Person icon: change only head equipment, keeping your clothes."));
            UI::TextWrapped(Tr("Ring icon: add the pictured items, keeping your clothes; replace items in matching slots."));
            UI::Spacing();
            UI::TextWrapped(Tr("D-pad: select. A: apply. LB/RB: tabs. LT: head. RT: accessories. R3: upper controls / photos. B: back to photos / close."));
            UI::TextWrapped(Tr("Enable Add missing base items to restore unowned items. Conflicting worn armor is removed as a whole, including wigs or clothing using multiple slots."));
            UI::TextWrapped(Tr("Drag inside the camera frame to move the subject. Use the wheel to change distance."));
            UI::TextWrapped(Tr("Right-drag horizontally to orbit; vertically to look up or down."));
            UI::TextWrapped("%s",Tr("Right stick: left/right to orbit, up/down to adjust vertical position."));
            UI::TextWrapped("%s",Tr("Double-click the preview to pause or resume. Drag to adjust the camera."));
            if(UI::Button(Label("Close"))) helpOpen=false;
        }
        UI::End();
        if(RawPadPressed(8192)) helpOpen=false;
    }
    if(autoPanel) {previewStick.Reset();RenderAutoOutfitPanel(screen); if(!opened || UI::IsKeyPressed(UI::ImGuiKey_Escape,false)) command=2; return;}
    static PreviewPauseGesture previewPauseGesture;
    static unsigned previewPauseSerial{};static bool previousPreviewMode{};
    const bool preview=detachedPreview.load();
    if(previewPauseSerial!=studioOpenSerial.load() || preview!=previousPreviewMode) {
        previewPauseGesture.Reset();previewStick.Reset();previewPauseSerial=studioOpenSerial.load();previousPreviewMode=preview;
    }
    bool previewOpen=true;
    static UI::ImVec2 lastScreen{};
    if(lastScreen.x!=screen.x || lastScreen.y!=screen.y) {resetPreviewRect=true; lastScreen=screen;}
    auto flags=UI::ImGuiWindowFlags_NoSavedSettings|UI::ImGuiWindowFlags_NoNav|UI::ImGuiWindowFlags_NoScrollWithMouse|UI::ImGuiWindowFlags_NoScrollbar;
    if(preview) {
        UI::SetNextWindowSizeConstraints({160,160},{screen.x,screen.y});
        if(resetPreviewRect) {
            const float w=std::clamp(previewRect[2]*screen.x,160.f,screen.x);
            const float h=std::clamp(previewRect[3]*screen.y,160.f,screen.y);
            UI::SetNextWindowPos({std::clamp(previewRect[0]*screen.x,0.f,screen.x-w),std::clamp(previewRect[1]*screen.y,0.f,screen.y-h)},UI::ImGuiCond_Always);
            UI::SetNextWindowSize({w,h},UI::ImGuiCond_Always);
            resetPreviewRect=false;
        }
        flags|=UI::ImGuiWindowFlags_NoCollapse;
        UI::SetNextWindowBgAlpha(1.f);
    } else {
        UI::SetNextWindowPos({screen.x*.54f,screen.y*.08f},UI::ImGuiCond_Always);
        UI::SetNextWindowSize({screen.x*.45f,screen.y*.84f},UI::ImGuiCond_Always);
        flags|=UI::ImGuiWindowFlags_NoDecoration|UI::ImGuiWindowFlags_NoMove|UI::ImGuiWindowFlags_NoBackground|UI::ImGuiWindowFlags_NoBringToFrontOnFocus;
    }
    UI::PushStyleVar(UI::ImGuiStyleVar_WindowPadding,{0,0});
    if(UI::Begin(preview?Label("Live preview"):"##cameraMouse",preview?&previewOpen:nullptr,flags)) {
        auto available=UI::GetContentRegionAvail();
        UI::ImVec2 imageSize=available;
        float mouseScale=1.f;
        if(preview) {
            const auto pos=UI::GetWindowPos(), size=UI::GetWindowSize();
            std::array<float,4> rect{std::clamp(pos.x/screen.x,0.f,1.f),std::clamp(pos.y/screen.y,0.f,1.f),std::clamp(size.x/screen.x,.1f,1.f),std::clamp(size.y/screen.y,.1f,1.f)};
            if(rect!=previewRect) {previewRect=rect; settingsChangedAt=GetTickCount64();}
            auto cursor=UI::GetCursorScreenPos();
            const auto pixels=LivePreviewSize();
            const auto fb=UI::GetIO()->DisplayFramebufferScale;
            const auto layout=FitPreview(cursor.x,cursor.y,available.x,available.y,
                pixels[0]?float(pixels[0]):screen.x*.45f,
                pixels[1]?float(pixels[1]):screen.y*.84f,fb.x,fb.y);
            imageSize={layout.width,layout.height};
            cursor={layout.x,layout.y};
            UI::SetCursorScreenPos(cursor);
            if(auto view=LivePreviewView(); view && previewSettled>=3)
                UI::ImDrawListManager::AddImage(UI::GetWindowDrawList(),view,cursor,{cursor.x+imageSize.x,cursor.y+imageSize.y},{0,0},{1,1},0xFFFFFFFF);
            mouseScale=screen.x*.45f/std::max(1.f,imageSize.x);
        }
        UI::InvisibleButton("##pan",{std::max(1.f,imageSize.x),std::max(1.f,imageSize.y)},UI::ImGuiButtonFlags_MouseButtonLeft|UI::ImGuiButtonFlags_MouseButtonRight);
        if(previewPauseGesture.Update(!saveBusy && !helpOpen && !bindingMode,
            UI::IsItemHovered(),UI::IsMouseClicked(0),UI::IsMouseDoubleClicked(0),
            UI::IsMouseDragging(0),UI::IsMouseReleased(0),UI::IsMouseDown(1))) {
            if(!photoTimeFrozen.load() || photoPauseOwned.load())photoPauseRequested=true;
        }
        // Read only the framework's translated right-stick analog values. This
        // does not consume buttons, move selection or change native nav focus.
        const auto analog=[](auto key){const auto* data=UI::GetKeyData(key);return data?data->AnalogValue:0.f;};
        const bool stickEnabled=(!preview || (LivePreviewView() && previewSettled>=3)) && !saveBusy && !helpOpen && !bindingMode && !Launcher::binding &&
            !UI::IsPopupOpen(nullptr,UI::ImGuiPopupFlags_AnyPopupId) && !UI::GetIO()->WantTextInput && !UI::IsAnyItemActive() &&
            !UI::IsMouseDown(0) && !UI::IsMouseDown(1) && !((clothingEditorInput || showPhotoLighting || showPosePresets) && CapturedPhotoFeedbackView()) &&
            (UI::GetIO()->BackendFlags & UI::ImGuiBackendFlags_HasGamepad);
        const auto stick=previewStick.Update(stickEnabled,
            analog(UI::ImGuiKey_GamepadRStickRight)-analog(UI::ImGuiKey_GamepadRStickLeft),
            CameraVerticalInput(analog(UI::ImGuiKey_GamepadRStickDown)-analog(UI::ImGuiKey_GamepadRStickUp),invertPadY),
            UI::GetIO()->DeltaTime,orbit.load(),height.load());
        if(stick.changed){orbit=stick.orbit;height=stick.height;settingsChangedAt=GetTickCount64();}
        if(GalleryPortrait() && !saveBusy && thumbnailVisibleWidth<1.f) {
            const auto a=UI::GetItemRectMin(), b=UI::GetItemRectMax();
            const float inset=(b.x-a.x)*(1.f-thumbnailVisibleWidth)*.5f;
            auto* guide=UI::GetWindowDrawList();
            UI::ImDrawListManager::AddLine(guide,{a.x+inset,a.y},{a.x+inset,b.y},0xCCEEE09C,1.f);
            UI::ImDrawListManager::AddLine(guide,{b.x-inset,a.y},{b.x-inset,b.y},0xCCEEE09C,1.f);
        }
        if(!saveBusy && !helpOpen && !bindingMode) {
            auto* io=UI::GetIO();
            const float units=2.f*distance.load()*std::tan(fov.load()*.00872664626f)/std::max(1.f,screen.x)*mouseScale;
            bool changed=false;
            if(UI::IsItemActive() && UI::IsMouseDragging(0) && !UI::IsMouseDown(1)) {
                lateral=std::clamp(lateral.load()+io->MouseDelta.x*units,-150.f,150.f);
                height=std::clamp(height.load()+io->MouseDelta.y*units,-20.f,180.f);
                changed=io->MouseDelta.x!=0 || io->MouseDelta.y!=0;
            }
            if(UI::IsItemActive() && UI::IsMouseDragging(1) && !UI::IsMouseDown(0)) {
                // Screen-relative sensitivity keeps the same gesture consistent
                // across resolutions. Wrap orbit continuously; limit elevation
                // to the same range as its slider.
                orbit=std::remainder(orbit.load()+io->MouseDelta.x*mouseScale*180.f/std::max(1.f,screen.x),360.f);
                elevation=std::clamp(elevation.load()+CameraVerticalInput(io->MouseDelta.y,invertMouseY)*mouseScale*180.f/std::max(1.f,screen.y),-60.f,60.f);
                changed=io->MouseDelta.x!=0 || io->MouseDelta.y!=0;
            }
            if(UI::IsItemHovered() && io->MouseWheel!=0) {
                distance=std::clamp(distance.load()*std::pow(.9f,io->MouseWheel),10.f,400.f); changed=true;
            }
            if(changed) settingsChangedAt=GetTickCount64();
        }
    } else {previewPauseGesture.Reset();previewStick.Reset();}
    UI::End(); UI::PopStyleVar();
    if(preview && !previewOpen && !saveBusy) {detachedPreview=false; previewSettled=0; settingsChangedAt=GetTickCount64();}
    auto* draw = UI::GetForegroundDrawList();
    if(!preview) UI::ImDrawListManager::AddRect(draw, {screen.x*.54f,screen.y*.08f}, {screen.x*.99f,screen.y*.92f}, 0xFF9BC6E8, 0, 0, 2);
    if(auto* photo=(clothingEditorInput || showPhotoLighting || showPosePresets)?CapturedPhotoFeedbackView():nullptr) {
        const auto fit=FitCapturedPhotoFeedback(screen.x,screen.y,GalleryColumns(),GalleryPortrait(),uiFrameScale);
        const float pad=std::max(2.f,screen.y*.004f);
        const auto alpha=static_cast<unsigned>(CapturedPhotoFeedbackAlpha()*255.f);
        if(fit.width>0 && fit.height>0) {
            UI::ImDrawListManager::AddRectFilled(draw,{fit.x-pad,fit.y-pad},{fit.x+fit.width+pad,fit.y+fit.height+pad},alpha<<24,0,0);
            UI::ImDrawListManager::AddImage(draw,photo,{fit.x,fit.y},{fit.x+fit.width,fit.y+fit.height},{fit.uvLeft,0},{fit.uvRight,1},(alpha<<24)|0xFFFFFF);
            UI::ImDrawListManager::AddRect(draw,{fit.x-pad,fit.y-pad},{fit.x+fit.width+pad,fit.y+fit.height+pad},(alpha<<24)|0x9BC6E8,0,0,1.f);
        }
    }
    RenderPhotoEffectWindow();
    RenderBackdropLightWindow();
    galleryToolbar.popupOpen=UI::IsPopupOpen(nullptr,UI::ImGuiPopupFlags_AnyPopupId);
    if(!opened)command=2;
    else if(UI::IsKeyPressed(UI::ImGuiKey_Escape,false) && !clothingEditorInput)command=2;
}

void __stdcall RenderSettings() {
    ProcessCapturedHotkey();
    RenderHotkeys();
    UI::TextUnformatted("Outfit Gallery 2.6.6");
    UI::TextWrapped(Tr("Close this menu and press the configured hotkey (default F8) while standing in a safe open area."));
    UI::TextUnformatted(Tr("F9 in the studio saves a photo and equipment. Click a preset photo to apply."));
    UI::Text(Tr("SmoothCam API: %s / TDM API: %s"), smooth ? "ready" : "not available", tdm ? "ready" : "not available");
    UI::Separator();
    RenderDetailedLogToggle();
    std::scoped_lock lock(statusMutex);
    UI::TextWrapped(Tr("%s"), StatusText(status).c_str());
}

bool KeyboardIsSubkey(unsigned code){return code && ((hotkey && keyboardSubkeys[0]==code) || (autoKeyboard && keyboardSubkeys[1]==code) || (Launcher::key && Launcher::keySub==code));}
bool PadIsSubkey(unsigned code){return code && ((gamepadHotkey && gamepadSubkeys[0]==code) || (autoGamepad && gamepadSubkeys[1]==code) || (Launcher::pad && Launcher::padSub==code));}
bool __stdcall InputImpl(RE::InputEvent* event) {

    if (!event || !ready) return false;
    const auto reset=subkeyReset.load();if(seenSubkeyReset!=reset){seenSubkeyReset=reset;subkeyState={};variationBackPress={};deferredBackTap=0;padHold={};autoPadHold={};Launcher::openingHold={};}
    auto* observed=event->AsButtonEvent();
    const bool tracked=observed && (observed->GetDevice()==RE::INPUT_DEVICE::kKeyboard || observed->GetDevice()==RE::INPUT_DEVICE::kGamepad);
    const bool keyboard=tracked && observed->GetDevice()==RE::INPUT_DEVICE::kKeyboard;
    const unsigned observedCode=tracked?observed->GetIDCode():0;
    const bool pressed=tracked && observed->IsPressed(),down=tracked && observed->IsDown();
    struct EndSubkeyEvent {bool tracked,keyboard;unsigned code;bool pressed;~EndSubkeyEvent(){if(tracked)subkeyState.Finish(keyboard,code,pressed);}} finish{tracked,keyboard,observedCode,pressed};
    if(tracked)subkeyState.Observe(keyboard,observedCode,down,pressed,HeldKeyboardModifiers() & ~HotkeyChord::ModifierForKey(observedCode));
    static bool editorBackHeld{};
    if(tracked && active && !keyboard && observedCode==8192 && (clothingEditorInput || editorBackHeld)) {
        if(down)editorBackHeld=true;
        if(!pressed)editorBackHeld=false;
        padHold={};autoPadHold={};subkeyState.navPending&=~8192u;deferredBackTap.fetch_and(~8192u);
        padEdges.fetch_and(~8192u);padHeld.fetch_and(~8192u);
        if(down && clothingEditorInput)clothingEditorBackRequested=true;
        return true;
    }
    if(tracked && active && keyboard && observedCode==1 && clothingEditorInput) {
        if(down)clothingEditorKeyboardBackRequested=true;
        return true;
    }
    const bool deferPad=tracked && !keyboard && active && !bindingMode && !Launcher::binding && PadIsSubkey(observedCode);
    if(tracked && !keyboard) {
        const auto bit=SubkeyPadBit(observedCode);if(pressed)physicalPadHeld.fetch_or(bit);else physicalPadHeld.fetch_and(~bit);
        if(observedCode==8192) {
            const bool expansionOwnsBack=variationInputActive.load() || (openingPadBlock.load()&8192)!=0;
            const auto back=variationBackPress.Observe(active.load() && !bindingMode && !Launcher::binding && expansionOwnsBack,down,pressed);
            if(back.consume) {
                // Own the whole physical press before shortcuts and framework
                // translation. A consumed release must not emit a deferred tap.
                padHold={};subkeyState.navPending&=~bit;deferredBackTap.fetch_and(~bit);
                padEdges.fetch_and(~bit);padHeld.fetch_and(~bit);
                if(back.collapse){variationBackRequested=true;SKSE::log::info("OG-VARIATION B captured before menu hold/subkey routing");}
                return true;
            }
        }
        if(deferPad && down)subkeyState.navPending|=bit;
        if(deferPad && !pressed && (subkeyState.navPending&bit) && !subkeyState.Blocked(false,observedCode))deferredBackTap.fetch_or(bit);
    }
    bool shortcutChord=false;
    if(tracked && down && !bindingMode && !Launcher::binding) {
        const auto matched=[&](unsigned primary,unsigned sub,unsigned modifiers=0u){
            return primary && observedCode==primary && sub && subkeyState.Held(keyboard,sub) &&
                (!keyboard || HotkeyChord::Matches(modifiers|HotkeyChord::ModifierForKey(sub),HeldKeyboardModifiers() & ~HotkeyChord::ModifierForKey(observedCode)));
        };
        unsigned used=0;
        if(keyboard) {
            if(matched(hotkey,keyboardSubkeys[0],keyboardModifiers))used=keyboardSubkeys[0];
            else if(matched(autoKeyboard,keyboardSubkeys[1],autoModifiers))used=keyboardSubkeys[1];
            else if(!active && matched(Launcher::key,Launcher::keySub,Launcher::modifiers))used=Launcher::keySub;
        } else {
            if(matched(gamepadHotkey,gamepadSubkeys[0]))used=gamepadSubkeys[0];
            else if(matched(autoGamepad,gamepadSubkeys[1]))used=gamepadSubkeys[1];
            else if(!active && matched(Launcher::pad,Launcher::padSub))used=Launcher::padSub;
        }
        if(used){shortcutChord=true;subkeyState.Use(keyboard,observedCode,used);padHold={};autoPadHold={};Launcher::openingHold={};}
    }
    if(auto* key=event->AsButtonEvent();key && Launcher::HandleInput(key->GetDevice(),key->GetIDCode(),key->IsDown(),key->IsPressed(),key->HeldDuration(),HeldKeyboardModifiers())){QueueTick();return true;}
    if(const auto* mouse=event->AsMouseMoveEvent();mouse && (mouse->mouseInputX || mouse->mouseInputY)) galleryPadPointer=false;
    auto* button = event->AsButtonEvent();
    if (!button) return false;
    const auto device=button->GetDevice();
    const auto code=button->GetIDCode();
    if(device==RE::INPUT_DEVICE::kMouse && button->IsPressed()) galleryPadPointer=false;
    if(device==RE::INPUT_DEVICE::kGamepad && button->IsDown()) galleryPadPointer=true;
    const unsigned binding=bindingMode.load();
    if(binding && GetTickCount64()<=bindingDeadline && button->IsDown()) {
        if(device==RE::INPUT_DEVICE::kKeyboard && code==1) {bindingMode=0; return true;}
        if(((binding%2)==1 && device==RE::INPUT_DEVICE::kKeyboard) || ((binding%2)==0 && device==RE::INPUT_DEVICE::kGamepad)) {
            if((binding==1 || binding==9) && HotkeyChord::ModifierForKey(code)) return true;
            capturedBinding=HotkeyChord::Pack(binding,code,(binding==1 || binding==9)?HeldKeyboardModifiers():0u); bindingMode=0; padHold={};autoPadHold={}; return true;
        }
    }
    if(device==RE::INPUT_DEVICE::kGamepad) {
        const unsigned bit=code==9?0x10000u:code==10?0x20000u:code;
        if(button->IsDown() && active && !deferPad && !shortcutChord) padEdges.fetch_or(bit);
        if(button->IsDown() && active) padHeld.fetch_or(bit); else if(!button->IsPressed()) padHeld.fetch_and(~bit);
    }
    if(device==RE::INPUT_DEVICE::kGamepad && autoGamepad && code==autoGamepad && SubkeyPadMatches(code,gamepadSubkeys[1])) {
        if(autoPadHold.Update(button->IsDown(),button->IsPressed(),button->HeldDuration(),autoHoldSeconds.load())) {autoToggleRequested=true;if(PadIsSubkey(code))subkeyState.Use(false,code,0);}
        return deferPad || gamepadSubkeys[1]!=0;
    }
    if(device==RE::INPUT_DEVICE::kGamepad && gamepadHotkey && code==gamepadHotkey && SubkeyPadMatches(code,gamepadSubkeys[0])) {
        if(padHold.Update(button->IsDown(),button->IsPressed(),button->HeldDuration(),padHoldSeconds.load())) {
            GALLERY_DIAG("OG-OPEN-DIAG hold-fired code={} active={} duration={}",code,active.load(),button->HeldDuration());
            if(!active) openingPadBlock=code==9?0x10000u:code==10?0x20000u:code;
            if(PadIsSubkey(code))subkeyState.Use(false,code,0);
            command=active?2:1; QueueTick();
        }
        // In the open gallery, View's short press belongs to columns; the
        // existing hold detector above still owns opening/closing.
        if(code==32 && active && padHoldSeconds.load()>0 && !SinglePadShortcut(32,autoGamepad,gamepadSubkeys[1]) &&
           capturePads[0]!=32 && capturePads[1]!=32 && capturePads[2]!=32)return true;
        return deferPad || gamepadSubkeys[0]!=0;
    }
    if(deferPad)return true;
    if(device==RE::INPUT_DEVICE::kGamepad && code==32 && active && !SinglePadShortcut(32,gamepadHotkey,gamepadSubkeys[0]) && !SinglePadShortcut(32,autoGamepad,gamepadSubkeys[1]) &&
       capturePads[0]!=32 && capturePads[1]!=32 && capturePads[2]!=32)return true;
    // Start is a gallery shortcut only when no user binding owns it.
    if(device==RE::INPUT_DEVICE::kGamepad && code==16 && active &&
       !SinglePadShortcut(16,gamepadHotkey,gamepadSubkeys[0]) && !SinglePadShortcut(16,autoGamepad,gamepadSubkeys[1]) && capturePads[0]!=16 && capturePads[1]!=16 && capturePads[2]!=16) return true;
    if(device!=RE::INPUT_DEVICE::kKeyboard) return false;
    if(autoKeyboard && code==autoKeyboard && SubkeyKeyboardPress(code,keyboardSubkeys[1],down,pressed) && HotkeyChord::Matches(autoModifiers.load()|HotkeyChord::ModifierForKey(keyboardSubkeys[1]),SubkeyMods(code,HeldKeyboardModifiers() & ~HotkeyChord::ModifierForKey(code)))) {
        autoToggleRequested=true;return true;
    }
    if(active && photoRetakeActive && captureKeys[0] && code==captureKeys[0] && SubkeyKeyboardPress(code,0,down,pressed)) {
        if(!saveBusy.exchange(true)) photoRetakeCaptureRequested=true;
        return true;
    }
    for(unsigned action=0;action<3;++action) if (active && !photoRetakeActive && !editPending && ClothingEditorCaptureReady() && captureAllowed && captureKeys[action] && code==captureKeys[action] && SubkeyKeyboardPress(code,0,down,pressed)) {
        if (!saveBusy.exchange(true)) {
            { std::scoped_lock lock(presetsMutex); requestedName.clear(); }
            command = action==0?3:action==1?5:6; QueueTick();
        }
        return true;
    }
    if(active && code==1 && organizerInputActive.load()) return false; // Let the organizer handle Escape without closing the studio.
    if ((code == hotkey && SubkeyKeyboardPress(code,keyboardSubkeys[0],down,pressed) && HotkeyChord::Matches(keyboardModifiers.load()|HotkeyChord::ModifierForKey(keyboardSubkeys[0]),SubkeyMods(code,HeldKeyboardModifiers() & ~HotkeyChord::ModifierForKey(code)))) || (active && code == 1 && down)) {
        GALLERY_DIAG("OG-OPEN-DIAG keyboard-toggle code={} active={}",code,active.load());
        if(!active) galleryPadPointer=false;
        command = active ? 2 : 1;
        // Closing must also work if the next UI render callback never arrives.
        QueueTick();
        return true;
    }
    // A shared prefix with an owned single-key action waits for release;
    // do not leak its initial press into the game's own action mapping.
    if(down && KeyboardIsSubkey(code)) {
        if((code==hotkey && !keyboardSubkeys[0] && HotkeyChord::Matches(keyboardModifiers,HeldKeyboardModifiers() & ~HotkeyChord::ModifierForKey(code))) ||
           (code==autoKeyboard && !keyboardSubkeys[1] && HotkeyChord::Matches(autoModifiers,HeldKeyboardModifiers() & ~HotkeyChord::ModifierForKey(code))) ||
           (!active && code==Launcher::key && !Launcher::keySub && HotkeyChord::Matches(Launcher::modifiers,HeldKeyboardModifiers() & ~HotkeyChord::ModifierForKey(code))))return true;
        if(active && captureAllowed && !editPending && (code==captureKeys[0] || code==captureKeys[1] || code==captureKeys[2]))return true;
    }
    return false;
}

bool __stdcall Input(RE::InputEvent* event) {
    return ObservedStudioInput(DetailEnabled(),active.load(),[&]{return InputImpl(event);},[&](bool handled){ObserveStudioInput(event,handled);});
}

void Message(SKSE::MessagingInterface::Message* message) {
    if (!message) return;
    switch (message->type) {
    case SKSE::MessagingInterface::kPostLoad:
        if (GetModuleHandleW(L"SmoothCam.dll")) (void)RegisterSmoothCamListener();
        if (GetModuleHandleW(L"TrueDirectionalMovement.dll")) tdm = static_cast<TDM_API::IVTDM2*>(TDM_API::RequestPluginAPI(TDM_API::InterfaceVersion::V2));
        break;
    case SKSE::MessagingInterface::kPostPostLoad:
        (void)EnsureSmoothCamAPI("post-post-load");
        break;
    case SKSE::MessagingInterface::kDataLoaded: {
        (void)EnsureSmoothCamAPI("data-loaded");
        InstallTransmog();
        LoadExternalTranslation();
        PosePresets::Initialize();
        poseDisplay=PoseDisplay::Read();savedPoseDisplay=poseDisplay;
        RegisterManagedItemEvents();
        InitializeOStimCompatibility();
        InitializeBathingCompatibility();
        InitializeGuildLocations();
        RegisterCraftEvents();
        RegisterFollowerArrivalDiagnostics();
        if (!GetMenuFrameworkModule() || !GetProcAddress(GetMenuFrameworkModule(), "RegisterEventPriority") || !GetProcAddress(GetMenuFrameworkModule(), "RegisterInpoutEvent")) {
            SetStatus("A compatible SKSE Menu Framework is required."); break;
        }
        window = SKSEMenuFramework::AddWindow(RenderStudio, true);
        if (!window) { SetStatus("Could not create framework window."); break; }
        noticeWindow = SKSEMenuFramework::AddWindow(RenderNotice, false);
        Launcher::window=SKSEMenuFramework::AddWindow(Launcher::RenderWindow,true);
        Launcher::Load();
        SKSEMenuFramework::SetSection("Outfit Gallery");
        SKSEMenuFramework::AddSectionItem("Photo presets", RenderSettings);
        (void)SKSEMenuFramework::AddEvent(OnFrame, 0);
        (void)SKSEMenuFramework::AddInputEvent(Input);
        try {
            if(std::filesystem::exists(settingsFile)) {
                const auto s=ReadStudioSettings(settingsFile);
                weaponDisplay=ReadWeaponDisplaySettings(weaponDisplayFile);savedWeaponDisplay=weaponDisplay;
                distance=s.distance; height=s.height; orbit=s.orbit; pitch=s.pitch; fov=s.fov; lateral=s.lateral; elevation=s.elevation; gridColumns=s.columns; showNames=s.showNames; showCounts=s.showCounts;presetNameLines=s.presetNameLines;editorShowNames=s.editorShowNames;editorModelImages=s.editorModelImages;editorModelColumns=s.editorModelColumns;editorModelNameLines=s.editorModelNameLines;pauseWhenBodyUnequipped=s.pauseWhenBodyUnequipped;invertPadY=s.invertPadY;invertMouseY=s.invertMouseY;editorIncludeWigs=s.editorIncludeWigs;editorWigSlots=s.editorWigSlots;favoritePlugins=s.favoritePlugins;editorRaceOnly=s.editorRaceOnly;editorExcludeOfficial=s.editorExcludeOfficial; language=s.language; allowFreeCamera=s.allowFreeCamera; addMissing=s.addMissing; partialSlots=s.headSlots; startupTab=s.startupTab; detachedPreview=s.detachedPreview; previewRect=s.previewRect; followerTargeting=s.followerTargeting; preferEnchanted=s.preferEnchanted;defaultUpgradeReproduction=s.reproduceUpgrades;skipUpgradePrompt=s.skipUpgradePrompt; portraitThumbnails=s.portraitThumbnails; cleanupCompatibility=s.cleanupCompatibility; allowCombatGallery=s.allowCombatGallery; compactGallery=s.compactGallery; reclaimRenamedGeneratedItems=s.reclaimRenamedGeneratedItems; uiZoom=s.uiZoom; fullOutfitToggle=s.fullOutfitToggle;keepTransmogOnEquip=s.keepTransmogOnEquip;removeUnspecifiedShield=s.removeUnspecifiedShield;clearUnlinkedWeapons=s.clearUnlinkedWeapons;clearUnspecifiedSpells=s.clearUnspecifiedSpells;replenishWeaponAmmo=s.replenishAmmo;tryOnFillSlots=s.tryOnFillSlots;tryOnMixColors=s.tryOnMixColors;tryOnWithWeapons=s.tryOnWithWeapons;tryOnRandomHead=s.tryOnRandomHead;pauseForBathing=s.pauseForBathing;bathingRecoverySeconds=s.bathingRecoverySeconds; upscalerCompatibility=s.upscalerCompatibility; showEquipmentTools=s.showEquipmentTools; hoverVariations=s.hoverVariations; uiBackgroundOpacity=s.uiBackgroundOpacity;
                SKSE::log::info("Loaded persistent studio settings");
                if(s.followerTargetingMigrationPending) {
                    try {
                        WriteStudioSettings(s,settingsFile);
                        SKSE::log::info("Follower targeting enabled by one-time default migration (version 1)");
                    } catch(const std::exception& e) {
                        SKSE::log::warn("Could not persist follower targeting migration: {}",e.what());
                        settingsChangedAt=GetTickCount64();
                    }
                }
            }
        } catch(const std::exception& e) { SetStatus(std::string("Camera settings: ")+e.what()); }
        try {
            if(std::filesystem::exists(libraryFile)) library=ReadLibrary(libraryFile);
            else library.categories={{"favorites","Favorites"},{"everyday","Everyday"},{"battle","Battle"},{"dress","Custom"}};
        } catch(const std::exception& e) { libraryWritable=false; SetStatus(std::string("Library read failed: ")+e.what()); }
        try {
            if(std::filesystem::exists(inputSettingsFile)) {
                auto keys=ReadInputSettings(inputSettingsFile);
                autoKeyboard=keys.autoKeyboard;autoModifiers=keys.autoModifiers;autoGamepad=keys.autoGamepad;autoHoldSeconds=keys.autoHoldSeconds;
                for(unsigned n=0;n<2;++n){keyboardSubkeys[n]=keys.keyboardSubkeys[n];gamepadSubkeys[n]=keys.gamepadSubkeys[n];}
                hotkey=keys.keyboard; keyboardModifiers=keys.keyboardModifiers; gamepadHotkey=keys.gamepad; padHoldSeconds=keys.holdSeconds;
                for(unsigned n=0;n<3;++n) {captureKeys[n]=keys.captureKeys[n];capturePads[n]=keys.capturePads[n];}
            }
        }catch(const std::exception& e){SetStatus(std::string("Hotkey settings: ")+e.what());}
        try {if(std::filesystem::exists(cameraBankFile)) cameraBank=ReadCameraBank(cameraBankFile);}
        catch(const std::exception& e){cameraBankWritable=false; SetStatus(e.what());}
        try {if(std::filesystem::exists(autoFile)) {
            const auto settings=ReadAutoOutfitSettings(autoFile);
            autoHideAssignButtons=settings.hideAssignButtons; autoSlots=settings.slots; autoDelaySeconds=settings.delaySeconds; autoSneakDelaySeconds=settings.sneakDelaySeconds; autoCombatIntervalSeconds=settings.combatIntervalSeconds; autoColumns=settings.columns; ostimRecoverySeconds=settings.ostimRecoverySeconds;
            autoEnabled=settings.enabled; autoPaused=settings.paused; autoCombatEnabled=settings.combatEnabled; autoLinkedWeapons=settings.applyLinkedWeapons;
        }}
        catch(const std::exception& e) {autoSlotsWritable=false; SetStatus(e.what());}
        ready = true;
        try { ReloadPresets(); } catch (const std::exception& e) { SetStatus(e.what()); }
        SKSE::log::info("Registered gallery UI; SmoothCam={}, TDM={}", smooth != nullptr, tdm != nullptr);
        break;
    }
    case SKSE::MessagingInterface::kPreLoadGame:
        WorldModel::BeforeLoad();
        Launcher::Reset();
        ClearAllTransmog();
        ++epoch; autoToggleRequested=false; command = 0; verificationTicks=0; ResetAutoOutfits(); Close(); ready = false; break;
    case SKSE::MessagingInterface::kPostLoadGame:
        Launcher::Reset();
        ClearAllTransmog();
        ++epoch; ++subkeyReset;physicalPadHeld=0; openingPadBlock=0; ResetGalleryPadInput("postload"); autoToggleRequested=false; command=0; verificationTicks=0; ResetAutoOutfits();
        if(message->data) StartTransmogRestore(); else ResetTransmogPersistence();
        ready=window!=nullptr; break;
    case SKSE::MessagingInterface::kNewGame:
        photoBackdrop.Reset();PhotoBackdrop::Stop();
        photoEffects.Reset();
        PhotoEffects::Stop();
        showPhotoEffects = false;
        focusPhotoEffects = false;
        WorldModel::BeforeLoad();
        Launcher::Reset();
        ResetWeaponPreview();
        ResetTransmogPersistence();
        ClearAllTransmog();
        ++epoch; ++subkeyReset;physicalPadHeld=0; openingPadBlock=0; ResetGalleryPadInput("postload/newgame"); autoToggleRequested=false; command = 0; verificationTicks=0; ResetAutoOutfits(); ready = window != nullptr; break;
    default: break;
    }
}
}

SKSEPluginLoad(const SKSE::LoadInterface* skse) {
    if (skse->IsEditor()) return false;
    const auto logs = SKSE::log::log_directory();
    if (!logs) return false;
    auto sink = std::make_shared<spdlog::sinks::basic_file_sink_mt>((*logs / "OutfitGallery.log").string(), true);
    auto logger = std::make_shared<spdlog::logger>("OutfitGallery", sink);
    spdlog::set_default_logger(logger);
    spdlog::set_level(spdlog::level::info);
    spdlog::flush_on(spdlog::level::info);
    SKSE::log::info("OutfitGallery release=2.6.6; Cinematic DoF preview focus integration");
    const auto dllVersion=SKSEPlugin_Version.GetVersion();
    SKSE::log::info("OutfitGallery DLL metadata={}.{}.{}.{} (release 2.6.3)",dllVersion[0],dllVersion[1],dllVersion[2],dllVersion[3]);
    const auto runtime=skse->RuntimeVersion();
    const auto supported=SKSEPlugin_Version.GetRuntimeCompatibility().GetCompatibleRuntimeVersions();
    if(std::none_of(supported.begin(),supported.end(),[&](const auto& version){return static_cast<REL::Version>(version)==runtime;})) {
        SKSE::log::error("Unsupported Skyrim runtime {}. Supported targets: 1.5.97, 1.6.353, 1.6.640, 1.6.1130, 1.6.1170, GOG 1.6.1179, Steam 1.7.104. VR is not enabled.",runtime.string());
        return false;
    }
    SKSE::log::info("Runtime {} accepted; public-version target list retained; RUNTIME4 transmog requires callsite validation; per-runtime gameplay tests pending; GOG 1.6.1179 untested.",runtime.string());
    SKSE::Init(skse, false);
    Gallery::InitializeManagedItems();
    const auto ini = std::filesystem::absolute("Data/SKSE/Plugins/OutfitGallery.ini");
    Gallery::hotkey = GetPrivateProfileIntW(L"Input", L"Hotkey", 66, ini.c_str());
    Gallery::saveHotkey = GetPrivateProfileIntW(L"Input", L"SaveHotkey", 67, ini.c_str());
    Gallery::captureKeys[0]=Gallery::saveHotkey;
    Gallery::gamepadHotkey = GetPrivateProfileIntW(L"Input", L"GamepadHotkey", 32, ini.c_str());
    SKSE::log::info("OutfitGallery 2.6.3 (CommonLib 10.1.0); runtime {}; key={}", runtime.string(), Gallery::hotkey.load());
    return SKSE::GetMessagingInterface()->RegisterListener(Gallery::Message);
}











// Versioned, lock-free export queried by Cinematic DoF when both mods are loaded.
extern "C" __declspec(dllexport) std::uint32_t OutfitGallery_GetPreviewTargetV1() noexcept
{
    return Gallery::PreviewFocus::Get();
}
