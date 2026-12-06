// Included inside Gallery; UI-owned state is only changed on the render thread.
Library library;
bool GalleryWeaponView(){return IsWeaponCollection(library,galleryCategory);}
bool libraryWritable=true;
unsigned libraryRevision{};
MissingPresetCounts missingCounts;
void UpdateMissingCounts() {
    static unsigned lastLibrary=~0u,lastPresets=~0u,lastResult=~0u;
    if(lastLibrary==libraryRevision && lastPresets==presetRevision.load() && lastResult==missingOrderSerial) return;
    std::scoped_lock lock(presetsMutex);
    missingCounts=CountMissingPresets(presets,missingResults,[](const std::string& photo) {
        const auto it=library.labels.find(photo); return it!=library.labels.end() && it->second.deleted;
    });
    lastLibrary=libraryRevision; lastPresets=presetRevision.load(); lastResult=missingOrderSerial;
}

const std::filesystem::path libraryFile="Data/SKSE/Plugins/OutfitGallery/Library.json";

bool CommitLibrary(Library next) {
    if(!libraryWritable) { SetStatus("Library could not be read. Restore Library.json before editing."); return false; }
    try { weaponLinkLibraryCache.Write(next,libraryFile,WriteLibrary); library=std::move(next); ++libraryRevision; return true; }
    catch(const std::exception& e) { SetStatus(e.what()); return false; }
}

void DrawFavoriteMark(UI::ImVec2 photoMin,UI::ImVec2 photoMax,float w,bool background=false) {
            auto* draw=UI::GetWindowDrawList();
            const float radius=std::clamp(w*.055f,8.f,15.f);
            const UI::ImVec2 center{photoMax.x-radius-6.f,photoMin.y+radius+6.f};
            if(background)UI::ImDrawListManager::AddCircleFilled(draw,center,radius+3.f,0xD0202020,20);
            UI::ImVec2 points[10];
            for(int k=0;k<10;++k) {const float angle=-std::numbers::pi_v<float>/2+k*std::numbers::pi_v<float>/5; const float r=k%2?radius*.43f:radius; points[k]={center.x+std::cos(angle)*r,center.y+std::sin(angle)*r};}
            for(int k=0;k<10;++k) UI::ImDrawListManager::AddLine(draw,points[k],points[(k+1)%10],0x80000000,3.5f);
            for(int k=0;k<10;++k) UI::ImDrawListManager::AddLine(draw,points[k],points[(k+1)%10],0xFF55DFFF,2.f);
}

bool HasLinkedWeaponMark(const Preset& p,const Library& labels) {
    if(p.weapons || p.slotMask || p.accessories || p.bathingNude)return false;
    const auto it=labels.labels.find(p.photo);
    const auto& photo=it!=labels.labels.end() && it->second.weaponPhoto?*it->second.weaponPhoto:p.weaponPhoto;
    return !photo.empty();
}
std::string OutfitPhotoTooltip(const Preset& p,const Library& labels) {
    std::string result=p.name;
    if(p.weapons) {
        result+="\n";result+=Tr("Registered items");
        for(const auto& item:p.items) {
            result+="\n";
            if(item.hand=="right") {result+=Tr("Right hand");result+=": ";}
            else if(item.hand=="left") {result+=Tr("Left hand");result+=": ";}
            result+=item.name;
        }
        if(p.shout){result+="\n";result+=p.shout->name;}
        return result;
    }
    if(!HasLinkedWeaponMark(p,labels))return result;
    const auto it=labels.labels.find(p.photo);
    const auto& photo=it!=labels.labels.end() && it->second.weaponPhoto?*it->second.weaponPhoto:p.weaponPhoto;
    const auto label=labels.labels.find(photo);
    std::string names;
    if(label==labels.labels.end() || !label->second.deleted) {
        std::scoped_lock lock(presetsMutex);
        const auto weapon=std::find_if(presets.begin(),presets.end(),[&](const auto& item){return item.photo==photo && item.weapons;});
        if(weapon!=presets.end())for(const auto& item:weapon->items) {
            if(!names.empty())names+="\n";
            names+=item.name;
        }
    }
    result+="\n";
    result+=names.empty()?Tr("Linked weapon set unavailable"):names;
    return result;
}
void DrawLinkedWeaponMark(const Preset& p,UI::ImVec2 a,UI::ImVec2 b,float,const Library& labels) {
    if(!HasLinkedWeaponMark(p,labels))return;
    // Match the +1 variation badge's box, inset and background opacity.
    const float bw=UI::CalcTextSize("+1").x+UiPx(12.f),bh=UI::GetTextLineHeightWithSpacing()+UiPx(4.f);
    const float left=a.x+UiPx(5.f),top=b.y-bh-UiPx(5.f);
    auto* draw=UI::GetWindowDrawList();
    UI::ImDrawListManager::AddRectFilled(draw,{left,top},{left+bw,top+bh},0xEE202020,0,0);
    const float side=std::max(UiPx(8.f),std::min(bw,bh)-UiPx(8.f));
    const float x=left+(bw-side)*.5f,y=top+(bh-side)*.5f;
    const float line=std::max(1.2f,side*.08f);
    const unsigned color=0xFFFFFFFF;
    // Small diagonal sword, drawn without font glyph or texture dependencies.
    UI::ImDrawListManager::AddLine(draw,{x+side*.12f,y+side*.88f},{x+side*.38f,y+side*.62f},color,line*1.3f);
    UI::ImDrawListManager::AddLine(draw,{x+side*.22f,y+side*.47f},{x+side*.53f,y+side*.78f},color,line);
    UI::ImDrawListManager::AddLine(draw,{x+side*.34f,y+side*.57f},{x+side*.79f,y+side*.12f},color,line*1.6f);
    UI::ImDrawListManager::AddLine(draw,{x+side*.79f,y+side*.12f},{x+side*.87f,y+side*.04f},color,line*.7f);
}
#include "WeaponUI.inc"
#include "GalleryOrganizeUI.inc"
#include "WeaponAssignmentUI.inc"

void RenderBrowser(bool& addMissing) {
    static char search[160]{}, editName[241]{}, tabName[241]{};
    auto& category=galleryCategory;
    static std::string selected, contextPhoto, editCategory;
    static bool newCategory{};
    static bool accessoryCategory{},weaponCategory{};
    static std::vector<std::string> deletePhotos;
    bool openDelete=false, openScope=false;
    std::string moveMissingToTrash;
    static Preset scopeEditing;
    static std::uint32_t scopeDraft{};
    static std::vector<std::string> scopeSlotless;
    static bool scopeDraftInitialized{};
    static std::optional<std::vector<std::string>> scopeItems;

    static std::vector<std::string> loaded;
    static std::string oldFilter;
    struct VariationView : Variations::Interaction {
        UI::ImVec2 anchorMin{},anchorMax{};
    };
    static VariationView variation;
    struct VariationInputScope {
        VariationView& view;
        ~VariationInputScope(){variationInputActive=!galleryToolbar.toolbar && !view.photo.empty() && !view.context && !organizer.active && !helpOpen && !bindingMode && !saveBusy && !UI::IsPopupOpen(nullptr,UI::ImGuiPopupFlags_AnyPopupId);}
    } variationInputScope{variation};
    static bool cancelVerticalUntilRelease{};
    const auto variationNow=GetTickCount64();
    static bool tabsFocused{}, columnsFocused{};
    static PadInputPolicy::ShortPress columnsTap;
    static unsigned lastOpen{};
    static bool resetOptionsOnOpen=true;
    if(lastOpen!=studioOpenSerial.load()) {
        resetOptionsOnOpen=true;
        variation={}; cancelVerticalUntilRelease=false;
        EndOrganizer();
        SetMissingCheckMode(false);
        lastOpen=studioOpenSerial.load(); columnsTap.Reset();tabsFocused=false; columnsFocused=false; layoutButtonFocused=false; missingCheckFocused=false; selected.clear(); oldFilter.clear(); search[0]=0;
        category=ResolveStartupTab(startupTab,library);
        UI::ClearActiveID();
    }
    if(organizer.active) {variation={};RenderOrganizer(); return;}
    std::optional<Preset> reveal;
    {std::scoped_lock lock(presetsMutex); reveal=std::move(revealAfterSave); revealAfterSave.reset();}
    if(reveal) {
        category=reveal->weapons?"#weapons":reveal->accessories?"#accessories":reveal->slotMask?"#head":"";
        selected=reveal->photo; search[0]=0; oldFilter.clear(); tabsFocused=false; columnsFocused=false; layoutButtonFocused=false; missingCheckFocused=false;
        UI::ClearActiveID();
    }
    GalleryToolbarControlsScope upperControls;
    if(TransmogActive(studioFollower?studioActorID.load():0x14)) {
        if(UI::Button(language==1?"実際の装備の外見に戻す":"Restore actual appearance")) command=31;
    }
    bool openEdit=false, openTab=false;
    if(!photoRetakeActive && resetOptionsOnOpen) {
        UI::SetNextItemOpen(false,UI::ImGuiCond_Always);
        resetOptionsOnOpen=false;
    }
    if(!photoRetakeActive && UI::CollapsingHeader(Label("Options"))) {
        bool compatibleUpscaling = upscalerCompatibility.load();
        if (UI::Checkbox(Label("Upscaler compatibility mode"), &compatibleUpscaling)) {
            upscalerCompatibility = compatibleUpscaling;
            settingsChangedAt = GetTickCount64();
            SaveSettingsIfDue(true);
        }
        UI::TextWrapped("%s", Tr("Enable if upscaling makes text blurry. Close and reopen the gallery to apply."));
        // Reserve a shared label column and a reset button on both rows.
        const float optionStartX=UI::GetCursorPos().x;
        const float optionSpacing=UI::GetStyle()->ItemSpacing.x;
        const float resetWidth=UI::CalcTextSize(Tr("Reset")).x+UI::GetStyle()->FramePadding.x*2.f;
        const float optionLabelWidth=std::max(UI::CalcTextSize(Tr("UI size")).x,UI::CalcTextSize(Tr("UI transparency")).x);
        const float optionSliderWidth=std::max(UiPx(100.f),UI::GetContentRegionAvail().x-resetWidth-optionLabelWidth-optionSpacing*3.f);
        float zoomPercent=uiZoom*100.f;
        UI::SetNextItemWidth(optionSliderWidth);
        if(UI::SliderFloat(Label("UI size"),&zoomPercent,75.f,200.f,"%.0f%%")) {
            uiZoom=NormalizeUiZoom(zoomPercent/100.f); settingsChangedAt=GetTickCount64();
        }
        if(UI::IsItemHovered()) UI::SetTooltip("%s",Tr("Adjust text and controls relative to the automatic WQHD layout. Applied on the next frame."));
        UI::SameLine(optionStartX+optionSliderWidth+optionLabelWidth+optionSpacing*2.f);
        UI::PushID(701);
        if(UI::Button(Label("Reset"),{resetWidth,0.f})) {uiZoom=1.f;SaveSettingsIfDue(true);}
        if(UI::IsItemHovered()) UI::SetTooltip("%s",Tr("Reset UI size"));
        UI::PopID();
        const float themeAlpha=UI::GetStyle()->Colors[UI::ImGuiCol_WindowBg].w;
        float transparencyPercent=(1.f-ResolveUiBackgroundOpacity(uiBackgroundOpacity,themeAlpha))*100.f;
        UI::SetNextItemWidth(optionSliderWidth);
        if(UI::SliderFloat(Label("UI transparency"),&transparencyPercent,0.f,100.f,"%.0f%%")) {
            uiBackgroundOpacity=NormalizeUiBackgroundOpacity(1.f-transparencyPercent/100.f); settingsChangedAt=GetTickCount64();
        }
        if(UI::IsItemHovered()) UI::SetTooltip("%s",Tr("Gallery background only. 0% is opaque; 100% is transparent. Reset restores the framework theme."));
        UI::SameLine(optionStartX+optionSliderWidth+optionLabelWidth+optionSpacing*2.f);
        UI::PushID(702);
        if(UI::Button(Label("Reset"),{resetWidth,0.f})) {uiBackgroundOpacity=-1.f;SaveSettingsIfDue(true);}
        if(UI::IsItemHovered()) UI::SetTooltip("%s",Tr("Restore the framework's default background transparency."));
        UI::PopID();

        if(UI::BeginCombo("Language / 言語",language==2?"External (Translation.json)":language==1?"日本語":"English")) {
            if(UI::Selectable("日本語",language==1)) {language=1; settingsChangedAt=GetTickCount64();}
            if(UI::Selectable("English",language==0)) {language=0; settingsChangedAt=GetTickCount64();}
            if(UI::Selectable("External (Translation.json)",language==2)) {language=2; settingsChangedAt=GetTickCount64();}
            UI::EndCombo();
        }
        if(UI::CollapsingHeader(Label("Capture keys"))) { RenderHotkeys(); }
        if(UI::Checkbox(Label("Add missing base items (new game)"),&addMissing)) { SaveSettingsIfDue(true); }
        if(UI::IsItemHovered())UI::SetTooltip("%s",Tr("Missing equipment is generated according to the saved-upgrade reproduction setting. Existing items are kept."));
        bool ammo=replenishWeaponAmmo.load();
        if(UI::Checkbox(Label("Replenish ammunition to 20 (normal)"),&ammo)){replenishWeaponAmmo=ammo;SaveSettingsIfDue(true);}
        if(UI::IsItemHovered())UI::SetTooltip("%s",Tr("OFF by default. Replenish registered arrows or bolts up to 20 carried, adding only the deficit. Added ammunition is not reclaimed and remains in your inventory."));
        bool combatEntry=allowCombatGallery.load();
        if(UI::Checkbox(Label("Allow opening Gallery during combat (experimental)"),&combatEntry)) {
            allowCombatGallery=combatEntry;settingsChangedAt=GetTickCount64();
            SKSE::log::info("OG-STUDIO combat entry option={}",combatEntry);
        }
        if(UI::IsItemHovered()) UI::SetTooltip("%s",Tr("Applies to player and follower targets. Combat may continue while Gallery is open. Other opening restrictions still apply."));
        bool freeEntry=allowFreeCamera.load();
        if(UI::Checkbox(Label("Allow opening from free camera (experimental)"),&freeEntry)) {allowFreeCamera=freeEntry; settingsChangedAt=GetTickCount64();}
        UI::Separator();
        bool preview=detachedPreview.load();
        UI::BeginDisabled(saveBusy);
        if(UI::Checkbox(Label("Independent preview"),&preview)) {
            detachedPreview=preview; previewSettled=0; resetPreviewRect=true;
            settingsChangedAt=GetTickCount64();
        }
        if(UI::IsItemHovered()) {
            UI::BeginTooltip();UI::PushTextWrapPos(UI::GetFontSize()*28.f);
            UI::TextUnformatted(Tr("Drag the preview title to move it; drag its corner to resize. Photos use the centered view. Effects depend on your graphics setup."));
            UI::PopTextWrapPos();UI::EndTooltip();
        }
        UI::SameLine(0.f,UI::GetStyle()->ItemSpacing.x*3.f);
        UI::BeginDisabled(!preview);
        if(UI::Button(Label("Reset preview position"))) {previewRect={.54f,.08f,.45f,.84f}; resetPreviewRect=true; settingsChangedAt=GetTickCount64();}
        UI::EndDisabled();
        UI::EndDisabled();
        if(UI::Checkbox(Label("Compact display"),&compactGallery)) {
            search[0]=0; UI::ClearActiveID(); SaveSettingsIfDue(true);
        }
        if(UI::IsItemHovered()) UI::SetTooltip("%s",Tr("Hide the name and search fields. New outfits use automatic names. Turn off to enter names or search."));
        bool changed=UI::Checkbox(Label("Show preset names"),&showNames);
        UI::SameLine();UI::SetNextItemWidth(UiPx(100.f));
        const auto lineLabel=presetNameLines?std::to_string(presetNameLines):EquipmentText("従来","Previous");
        if(UI::BeginCombo(EquipmentText("表示行数###presetNameLines","Name lines###presetNameLines"),lineLabel.c_str())) {
            for(int lines=0;lines<=8;++lines) {
                const auto label=lines?std::to_string(lines):EquipmentText("従来の表示","Previous layout");
                if(UI::Selectable(label.c_str(),presetNameLines==lines)){presetNameLines=lines;changed=true;}
            }
            UI::EndCombo();
        }
        changed=UI::Checkbox(Label("Show item counts"),&showCounts)||changed;
        if(changed) settingsChangedAt=GetTickCount64();
        UI::SetNextItemWidth(std::max(UiPx(140.f),UI::GetContentRegionAvail().x*.35f));
        if(UI::BeginCombo(Label("Gallery variation expansion"),Tr(hoverVariations?"On hover":"On click"))) {
            for(bool hoverMode:{false,true}) {
                if(UI::Selectable(Tr(hoverMode?"On hover":"On click"),hoverMode==hoverVariations)) {
                    hoverVariations=hoverMode;variation={};SaveSettingsIfDue(true);
                }
            }
            UI::EndCombo();
        }
        if(UI::IsItemHovered())UI::SetTooltip("%s",Tr("Click is the default: click a group to expand it, then click a variation to equip it. Hover restores automatic expansion. Applies to the normal gallery."));
        bool bathPause=pauseForBathing.load();
        if(UI::Checkbox(Label("Pause transmog and automatic outfits while bathing"),&bathPause)) {pauseForBathing=bathPause;SaveSettingsIfDue(true);}
        if(UI::IsItemHovered()) UI::SetTooltip("%s",Tr("Enabled by default. Supports the verified Bathing in Skyrim - Renewed bathing effects. Temporarily shows actual equipment and pauses automatic/fixed outfit maintenance. Keeps the latest transmog selection, including manual changes or removal. Resumes after bathing and a short settling delay. Bathing scripts and equipment are not modified. Unsupported bathing mods are not detected."));
        if(bathPause) {
            float delay=NormalizeBathingRecoverySeconds(bathingRecoverySeconds.load());
            if(UI::SliderFloat(Label("Resume delay after bathing (seconds)"),&delay,0.f,5.f,"%.1f s")) {
                bathingRecoverySeconds=NormalizeBathingRecoverySeconds(delay);settingsChangedAt=GetTickCount64();
            }
            if(UI::IsItemHovered()) UI::SetTooltip("%s",Tr("Default: 1.5 seconds. Wait before restoring transmog and automatic outfits after bathing. Shorter delays may overlap the bathing mod's dressing process and cause brief outfit flashes. Adjust for your setup; shorter delays may not work reliably in every setup. Zero resumes on the next check. Does not change the start of bathing."));
            if(UI::Button(Label("Reset bathing delay to 1.5 seconds"))) {bathingRecoverySeconds=1.5f;SaveSettingsIfDue(true);}
        }
        bool emptyBodyPause=pauseWhenBodyUnequipped.load();
        if(UI::Checkbox(Label("Pause transmog while body slot 32 is empty"),&emptyBodyPause)) {pauseWhenBodyUnequipped=emptyBodyPause;SaveSettingsIfDue(true);}
        if(UI::IsItemHovered())UI::SetTooltip("%s",Tr("OFF by default. While actual body slot 32 is empty, show actual equipment and pause automatic/fixed outfit maintenance for player and followers. Restores the latest transmog when body armor returns. Includes bathing appearances. Manual dressing and try-on previews remain available. Mods that only hide models without unequipping slot 32 are not detected."));
        bool keepLook=keepTransmogOnEquip.load();
        if(UI::Checkbox(Label("Keep transmog when changing equipment"),&keepLook)) {keepTransmogOnEquip=keepLook;SaveSettingsIfDue(true);}
        if(UI::IsItemHovered()) UI::SetTooltip("%s",Tr("OFF by default. Keep the current transmog during manual and automatic equipment changes, for player and followers. Actual equipment and its stats still change. Full-body transmog may hide the new outfit. Use Restore actual appearance to remove it. Turning this option OFF does not immediately remove the current look."));
        bool clearWeapons=clearUnlinkedWeapons.load();
        if(UI::Checkbox(Label("Restore original weapons for outfits without linked weapons"),&clearWeapons)) {clearUnlinkedWeapons=clearWeapons;SaveSettingsIfDue(true);}
        if(UI::IsItemHovered())UI::SetTooltip("%s",Tr("On by default. Remember original hands before manually equipping an outfit with linked weapons. An unlinked outfit restores those owned items. Manual weapon changes take priority; unavailable originals are never generated. Automatic outfits, transmog, try-on, followers and partial changes do not start or finish this return session."));
        bool removeShield=removeUnspecifiedShield.load();
        if(UI::Checkbox(Label("Unequip shields outside the set"),&removeShield)) {removeUnspecifiedShield=removeShield;SaveSettingsIfDue(true);}
        const float shieldHelpEnd=UI::GetWindowPos().x+UI::GetWindowSize().x-UI::GetStyle()->WindowPadding.x-UI::GetStyle()->ScrollbarSize;
        if(UI::GetItemRectMax().x+UI::GetStyle()->ItemSpacing.x+UI::GetFrameHeight()<=shieldHelpEnd)UI::SameLine();
        if(UI::Button("?##unspecifiedShieldHelp"))UI::OpenPopup("Unspecified shield help");
        UI::SetNextWindowSize({UI::GetIO()->DisplaySize.x*.30f,0},UI::ImGuiCond_Appearing);
        if(UI::BeginPopup("Unspecified shield help")) {
            UI::TextWrapped("%s",Tr("On by default. Manual full-outfit changes unequip shields not specified by the outfit or its linked weapons. Owned shields stay in inventory. Unused generated shields follow normal cleanup. Automatic outfits, head/accessory changes and transmog are unaffected. Weapon photos still apply their registered hand configuration."));
            UI::EndPopup();
        }
        bool fullToggle=fullOutfitToggle.load();
        if(UI::Checkbox(Label("Allow full outfit removal on repeat click"),&fullToggle)) {
            fullOutfitToggle=fullToggle;SaveSettingsIfDue(true);
        }
        if(UI::IsItemHovered()) UI::SetTooltip("%s",Tr("OFF by default. Enabling allows a repeat click to remove the entire registered outfit and may leave the character in underwear or naked. Applies to player and followers in both outfit modes. Head and accessory toggles remain available."));
        bool reproduce=RestoreSavedUpgrades();
        if(UI::Checkbox(Label("Reproduce smithing and enchantments"),&reproduce)) {ChooseUpgradeMode(reproduce);defaultUpgradeReproduction=reproduce;SaveSettingsIfDue(true);}
        if(UI::IsItemHovered())UI::SetTooltip("%s",Tr("Applies to missing-item generation. OFF uses base properties; owned items and saved recipes are kept."));
        UI::SameLine(0.f,UI::GetStyle()->ItemSpacing.x*2.f);
        bool skip=skipUpgradePrompt.load();
        if(UI::Checkbox(Label("Skip first-use confirmation"),&skip)) {skipUpgradePrompt=skip;SaveSettingsIfDue(true);}
        if(UI::IsItemHovered())UI::SetTooltip("%s",Tr("For new saves without a choice, use the configured default without asking. Existing saves keep their choice."));
        bool prefer=preferEnchanted.load();
        if(UI::Checkbox(Label("Prefer registered enchanted items"),&prefer)) {preferEnchanted=prefer; SaveSettingsIfDue(true);}
        if(UI::IsItemHovered()) UI::SetTooltip("%s",Tr("Uses registered owned enchantments first. Newly saved supported recipes can be reproduced when missing-item generation is enabled. Legacy sets keep the original preference behavior. Update the outfit to save a recipe."));
        UI::Separator();
        if(UI::SliderInt(Label("Normal-view columns"),&GalleryColumns(),2,6)) settingsChangedAt=GetTickCount64();
        const auto openingTabs=CollectionTabs(library);
        const auto resolvedOpening=ResolveStartupTab(startupTab,library);
        const auto opening=std::find_if(openingTabs.begin(),openingTabs.end(),[&](const auto& c){return c.id==resolvedOpening;});
        const auto openingTitle=opening==openingTabs.end()?std::string(Tr("All")):CategoryTitle(*opening);
        if(UI::BeginCombo(Label("Opening tab"),openingTitle.c_str())) {
            for(const auto& c:openingTabs) {
                if(UI::Selectable((CategoryTitle(c)+"##opening"+c.id).c_str(),c.id==resolvedOpening)) {
                    startupTab=c.id; SaveSettingsIfDue(true);
                }
            }
            UI::EndCombo();
        }
        if(UI::IsItemHovered()) UI::SetTooltip("%s",Tr("Choose the tab shown when opening the gallery. Registration still opens the matching tab."));
        if(UI::Button(Label("Create tab"))) {newCategory=true; accessoryCategory=false; weaponCategory=false; tabName[0]=0; openTab=true;}
        UI::SameLine();
        UI::BeginDisabled(category.empty() || category.starts_with("#"));
        if(UI::Button(Label("Edit tab"))) {
            auto it=std::find_if(library.categories.begin(),library.categories.end(),[&](const auto& c){return c.id==category;});
            if(it!=library.categories.end()) {newCategory=false; editCategory=category; strcpy_s(tabName,it->name.c_str()); openTab=true;}
        }
        UI::EndDisabled();
        if(UI::CollapsingHeader(Label("Head equipment slots"))) {
            auto mask=partialSlots.load();
            const unsigned slots[]{30,31,41,42};
            for(auto slot:slots) {
                if(slot!=30) UI::SameLine();
                bool checked=(mask&(1u<<(slot-30)))!=0;
                if(UI::Checkbox(std::to_string(slot).c_str(),&checked)) {
                    if(checked) mask|=1u<<(slot-30); else mask&=~(1u<<(slot-30));
                    partialSlots=mask; SaveSettingsIfDue(true);
                }
            }
            UI::TextWrapped(Tr("Head capture uses these slots. Saved photos keep their own scope."));
        }
        UI::Separator();
        UI::BeginDisabled(saveBusy || verificationTicks.load()!=0);
        bool compatibility=cleanupCompatibility.load();
        if(UI::Checkbox(Label("Equipment cleanup compatibility (experimental)"),&compatibility)) {
            cleanupCompatibility=compatibility; ResetTransferObservations(); SaveSettingsIfDue(true);
            SKSE::log::info("Cleanup compatibility changed: {} (applies to future outfit changes)",compatibility);
        }
        UI::EndDisabled();
        if(UI::IsItemHovered()) UI::SetTooltip("%s",Tr("Try this if equipment created by OutfitGallery remains after changing outfits.\nIf another mod changes equipment names, first try Remove renamed generated equipment.\nAdds tracking to help remove it.\nItems returned from a chest may also be removed if confirmed to be the same generated item.\nDoes not remove items while stored elsewhere or old leftovers that are no longer tracked.\nLeave OFF if you have no problems."));
        UI::BeginDisabled(saveBusy || verificationTicks.load()!=0);
        bool renamed=reclaimRenamedGeneratedItems.load();
        if(UI::Checkbox(Label("Remove renamed generated equipment"),&renamed)) {
            reclaimRenamedGeneratedItems=renamed; SaveSettingsIfDue(true);
            SKSE::log::info("Renamed generated item cleanup changed: {}",renamed);
        }
        UI::EndDisabled();
        if(UI::IsItemHovered()) UI::SetTooltip("%s",Tr("Removes equipment created and tracked by OutfitGallery even if its name changes.\nItems you already owned, favorites, and items you enchant or improve remain protected.\nTested with generated equipment renamed by MARA; not a guarantee of full MARA compatibility.\nTry enabling only this option first.\nIf generated equipment still remains, also try Equipment cleanup compatibility."));
        bool diagnostics=DetailEnabled();
        if(UI::Checkbox(Label("Record detailed diagnostic log"),&diagnostics)) {
            detailedLogging=diagnostics;
            if(diagnostics) LogTransmogRuntimeFailureDetail();
            ResetTransferObservations();
            SKSE::log::info("OG-DIAG session {} build=1.0.15 compatibility={}",diagnostics?"enabled":"disabled",cleanupCompatibility.load());
        }
        if(UI::IsItemHovered()) UI::SetTooltip("%s",Tr("Records cleanup, weapon models and outfit timing in OutfitGallery.log. Turns OFF when the game restarts. Timing includes diagnostic overhead; compare using the same logging setting. Logging does not change equipment or deletion behavior."));
        if(diagnostics) {
            UI::TextWrapped("%s",Tr("Detailed logging ON: reproduce the issue once, then send OutfitGallery.log before restarting the game."));
            if(UI::Button(Label("Show log location"))) {
                if(const auto path=SKSE::log::log_directory()) SetStatus("OutfitGallery.log: "+(path.value()/"OutfitGallery.log").string());
            }
        }

    }
    ReceiveMissingCheck();
    if(missingCheckMode) UpdateMissingCounts();
    if(compactGallery) search[0]=0;
    if(!photoRetakeActive && !compactGallery) {
    const auto* searchStyle=UI::GetStyle();
    const float checkWidth=UI::GetFrameHeight()+UiPx(20.f)+searchStyle->ItemSpacing.x+searchStyle->FramePadding.x*2+UI::CalcTextSize(Tr("Organize gallery")).x;
    const float searchGap=std::max(searchStyle->ItemSpacing.x*2.f,UI::GetFontSize()*.65f);
    const float checkX=UI::GetCursorPosX()+UI::GetContentRegionAvail().x-checkWidth;
    UI::SetNextItemWidth(std::max(32.f,checkX-searchGap-UI::CalcTextSize(Tr("Search outfits")).x-searchStyle->ItemInnerSpacing.x-UI::GetCursorPosX()));
    UI::InputText(Label("Search outfits"),search,sizeof(search));
    UI::SameLine(); UI::SetCursorPosX(checkX);
    RenderGalleryColumnButton();UI::SameLine();
    UI::BeginDisabled(saveBusy);
    if(UI::Button(Label("Organize gallery"))) {
        for(const auto& path:loaded) DisposePortraitView(path);
        loaded.clear(); StartOrganizer(category);
        if(galleryToolbar.toolbar)framePadEdges=framePadRepeat=0;
    }
    if(missingCheckFocused) UI::ImDrawListManager::AddRect(UI::GetWindowDrawList(),UI::GetItemRectMin(),UI::GetItemRectMax(),0xFF30C8FF,0,0,UiPx(3.f));
    UI::EndDisabled();
    }
    if(std::exchange(compactOrganizeRequested,false)) {
        for(const auto& path:loaded) DisposePortraitView(path);
        loaded.clear(); StartOrganizer(category);
    }
    if(organizer.active) {variation={};RenderOrganizer(); return;}
    if(missingCheckMode) {
        if(missingCheckPending) UI::TextColored({1.f,.8f,.35f,1.f},"%s",Tr("Missing-data check mode: checking..."));
        else if(!missingCheckError.empty()) {
            UI::TextColored({1.f,.5f,.4f,1.f},"%s",Tr("Missing-data check mode: check failed; no sets were flagged."));
            UI::TextWrapped("%s",missingCheckError.c_str());
        } else {
            UI::TextColored({1.f,.8f,.35f,1.f},Tr("Missing-data check mode: %u sets / %u in Trash"),missingCounts.active,missingCounts.trash);
        }
    }

    if(galleryToolbar.entered){if(!variation.photo.empty())selected=variation.photo;variation={};}
    const bool modal=UI::IsPopupOpen(nullptr,UI::ImGuiPopupFlags_AnyPopupId);
    const bool padIntent=framePadEdges!=0;
    if(galleryToolbar.PhotosEnabled() && PadInputPolicy::MayReleaseFocus(framePadEdges,modal,bindingMode!=0,UI::IsMouseDown(0))) {
        UI::ClearActiveID();
    }
    const bool navigating=galleryToolbar.PhotosEnabled() && !photoRetakeActive && !modal && !helpOpen && !bindingMode && (!UI::GetIO()->WantTextInput || padIntent) && !UI::IsAnyItemActive() && !saveBusy;
    const bool suppressVertical=cancelVerticalUntilRelease;
    if(!UI::IsKeyDown(UI::ImGuiKey_GamepadDpadUp) && !UI::IsKeyDown(UI::ImGuiKey_GamepadDpadDown) &&
       !UI::IsKeyDown(UI::ImGuiKey_GamepadLStickUp) && !UI::IsKeyDown(UI::ImGuiKey_GamepadLStickDown)) cancelVerticalUntilRelease=false;
    const bool down=!suppressVertical && (PadPressed(UI::ImGuiKey_GamepadDpadDown,true)||PadPressed(UI::ImGuiKey_GamepadLStickDown,true));
    const bool up=!suppressVertical && (PadPressed(UI::ImGuiKey_GamepadDpadUp,true)||PadPressed(UI::ImGuiKey_GamepadLStickUp,true));
    const bool left=PadPressed(UI::ImGuiKey_GamepadDpadLeft,true)||PadPressed(UI::ImGuiKey_GamepadLStickLeft,true);
    const bool right=PadPressed(UI::ImGuiKey_GamepadDpadRight,true)||PadPressed(UI::ImGuiKey_GamepadLStickRight,true);
    bool tabChanged=false, shortcutToPhotos=false;
    // A vertical press cancels only the strip; navigation resumes on a new press.
    if(variation.click && navigating && padIntent) {variation.pad=true;variation.click=false;}
    const bool inputBack=variationBackRequested.exchange(false);
    const auto backAction=Variations::BackActionFor(inputBack || PadPressed(UI::ImGuiKey_GamepadFaceRight,false),!variation.photo.empty(),navigating && !reveal,inputBack);
    const bool cancelVariation=backAction==Variations::BackAction::Collapse || (variation.pad && navigating && !reveal && (up || down));
    if(cancelVariation) {
        if(backAction==Variations::BackAction::Collapse){openingPadBlock.fetch_or(8192);SKSE::log::info("OG-VARIATION B collapsed expanded outfit group inputOwned={}; suppress until release",inputBack);}
        selected=variation.photo; variation={}; cancelVerticalUntilRelease=up || down;
        tabsFocused=false; columnsFocused=false; layoutButtonFocused=false; missingCheckFocused=false;
    }
    const bool browse=navigating && !reveal && !variation.pad && !cancelVariation;
    if(!browse)columnsTap.Reset();
    captureAllowed=browse;
    bool hasLegacy{};
    {std::scoped_lock lock(presetsMutex); hasLegacy=std::any_of(presets.begin(),presets.end(),[](const auto& p){return !p.accessories && p.slotMask && !SlotFits(p.slotMask,0x1803);});}
    const auto tabs=CollectionTabs(library,hasLegacy);
    if(browse) {
        auto it=std::find_if(tabs.begin(),tabs.end(),[&](const auto& c){return c.id==category;});
        int idx=it==tabs.end()?0:static_cast<int>(it-tabs.begin());
        if(tabsFocused && (left || right)) {
            int target=missingCheckFocused?static_cast<int>(tabs.size())+1:layoutButtonFocused?static_cast<int>(tabs.size()):idx;
            target=(target+(right?1:-1)+static_cast<int>(tabs.size())+2)%(static_cast<int>(tabs.size())+2);
            columnsFocused=false;layoutButtonFocused=target==static_cast<int>(tabs.size());
            missingCheckFocused=target==static_cast<int>(tabs.size())+1;
            if(!layoutButtonFocused && !missingCheckFocused) {idx=target;tabChanged=true;}
        }
        if(PadPressed(UI::ImGuiKey_GamepadL1,false)) {idx=(idx+static_cast<int>(tabs.size())-1)%static_cast<int>(tabs.size()); tabsFocused=false; columnsFocused=false; layoutButtonFocused=false; missingCheckFocused=false; tabChanged=true;shortcutToPhotos=true;}
        if(PadPressed(UI::ImGuiKey_GamepadR1,false)) {idx=(idx+1)%static_cast<int>(tabs.size()); tabsFocused=false; columnsFocused=false; layoutButtonFocused=false; missingCheckFocused=false; tabChanged=true;shortcutToPhotos=true;}
        category=tabs[idx].id;
        if(PadPressed(UI::ImGuiKey_GamepadL2,false)) {category="#head";tabsFocused=false;columnsFocused=false; layoutButtonFocused=false; missingCheckFocused=false;tabChanged=true;shortcutToPhotos=true;}
        if(PadPressed(UI::ImGuiKey_GamepadR2,false)) {category=NextAccessoryTab(category,library);tabsFocused=false;columnsFocused=false; layoutButtonFocused=false; missingCheckFocused=false;tabChanged=true;shortcutToPhotos=true;}
        if(!SinglePadShortcut(16,gamepadHotkey,gamepadSubkeys[0]) && !SinglePadShortcut(16,autoGamepad,gamepadSubkeys[1]) && capturePads[0]!=16 && capturePads[1]!=16 && capturePads[2]!=16 && RawPadPressed(16,false)) {
            category=NextWeaponTab(category,library);tabsFocused=false;columnsFocused=false;layoutButtonFocused=false;missingCheckFocused=false;tabChanged=true;shortcutToPhotos=true;
        }
    }
    if(browse && tabsFocused && layoutButtonFocused && PadPressed(UI::ImGuiKey_GamepadFaceDown,false)) {
        GalleryPortrait()=!GalleryPortrait(); thumbnailModeChanged=true; SaveSettingsIfDue(true);
    }
    if(browse && tabsFocused && missingCheckFocused && PadPressed(UI::ImGuiKey_GamepadFaceDown,false)) {
        for(const auto& path:loaded) DisposePortraitView(path);
        loaded.clear(); StartOrganizer(category); RenderOrganizer(); return;
    }
    upperControls.End();
    GalleryPhotoNavScope photoNavScope; // Options above remain navigable; categories/photos below do not.
    const auto* style=UI::GetStyle();
    const float tabHeight=UI::GetTextLineHeightWithSpacing();
    if(!photoRetakeActive) {
    const auto categoryWidth=[&](const auto& c) {
        const bool icon=c.id=="#trash" || c.id=="#head" || c.id=="#accessories";
        return icon ? tabHeight+20.f : std::max(60.f,UI::CalcTextSize(CategoryTitle(c).c_str()).x+style->FramePadding.x*2);
    };
    float tabTotal=tabHeight+20.f; // Column button, plus one gap per category.
    for(const auto& c:tabs) tabTotal+=categoryWidth(c)+style->ItemSpacing.x;
    const bool tabOverflow=tabTotal>UI::GetContentRegionAvail().x-style->WindowPadding.x*2;
    const float stripHeight=tabHeight+style->WindowPadding.y*2+(tabOverflow?style->ScrollbarSize:0);
    UI::BeginChild("Categories",{0,stripHeight},0,UI::ImGuiWindowFlags_HorizontalScrollbar|UI::ImGuiWindowFlags_NoNavInputs);
    for(std::size_t n=0;n<tabs.size();++n) {
        if(n) UI::SameLine();
        const auto& c=tabs[n];
        const float tabWidth=categoryWidth(c);
        const bool icon=c.id=="#trash" || c.id=="#head" || c.id=="#accessories";
        UI::PushStyleColor(UI::ImGuiCol_Header,{.42f,.29f,.07f,1.f});
        UI::PushStyleColor(UI::ImGuiCol_HeaderHovered,{.55f,.38f,.10f,1.f});
        UI::PushStyleColor(UI::ImGuiCol_HeaderActive,{.65f,.46f,.12f,1.f});
        if(UI::Selectable((icon?"##icon"+c.id:CategoryTitle(c)+"##tab"+c.id).c_str(),category==c.id,0,{tabWidth,tabHeight})) {category=c.id; tabsFocused=true; columnsFocused=false; layoutButtonFocused=false; missingCheckFocused=false; tabChanged=true;}
        UI::PopStyleColor(3);
        if(category==c.id) {
            const auto a=UI::GetItemRectMin(), b=UI::GetItemRectMax(); auto* draw=UI::GetWindowDrawList();
            UI::ImDrawListManager::AddLine(draw,{a.x+2,b.y-2},{b.x-2,b.y-2},0xFF30C8FF,3.f);

        }
        if(UI::IsItemHovered()) {
            const auto shortcut=(c.id=="#weapons" || c.weapons) ? std::string("\nStart / Menu") : c.id=="#head" ? std::string("\nLT / L2") : (c.id=="#accessories" || c.accessories) ?
                std::string("\n")+Tr("RT / R2: cycle accessory tabs") : std::string{};
            const char* explanation=c.id=="#head" ? "Person icon: change only head equipment, keeping your clothes." :
                c.id=="#accessories" ? "Ring icon: add the pictured items, keeping your clothes; replace items in matching slots." :
                (c.weapons || c.id=="#weapons") ? "Weapon tabs: change held equipment only." :
                c.accessories ? "Accessory tabs: replace only registered accessory slots, keeping your clothes." :
                (c.id=="#trash" || c.id=="#legacy") ? nullptr : "Text tabs: replace the full outfit (organize with tabs).";
            if(explanation) UI::SetTooltip("%s\n%s%s",CategoryTitle(c).c_str(),Tr(explanation),shortcut.c_str());
            else UI::SetTooltip("%s%s",CategoryTitle(c).c_str(),shortcut.c_str());
        }
        if(c.id=="#accessories") {
            const auto a=UI::GetItemRectMin(), b=UI::GetItemRectMax();
            auto* draw=UI::GetWindowDrawList(); const float x=(a.x+b.x)*.5f, r=tabHeight*.27f;
            UI::ImDrawListManager::AddCircle(draw,{x,a.y+tabHeight*.60f},r,0xFFE0E0E0,20,2.f);
            const float y=a.y+tabHeight*.18f,d=tabHeight*.12f;
            UI::ImDrawListManager::AddLine(draw,{x-d,y},{x,y-d},0xFFE0E0E0,2.f);
            UI::ImDrawListManager::AddLine(draw,{x,y-d},{x+d,y},0xFFE0E0E0,2.f);
            UI::ImDrawListManager::AddLine(draw,{x+d,y},{x,y+d},0xFFE0E0E0,2.f);
            UI::ImDrawListManager::AddLine(draw,{x,y+d},{x-d,y},0xFFE0E0E0,2.f);
        }
        if(c.id=="#head") {
            const auto a=UI::GetItemRectMin(), b=UI::GetItemRectMax();
            auto* draw=UI::GetWindowDrawList(); const float x=(a.x+b.x)*.5f, r=tabHeight*.19f;
            UI::ImDrawListManager::AddCircle(draw,{x,a.y+tabHeight*.30f},r,0xFFE0E0E0,16,2.f);
            UI::ImDrawListManager::AddLine(draw,{x-r*1.8f,a.y+tabHeight*.85f},{x-r,a.y+tabHeight*.59f},0xFFE0E0E0,2.f);
            UI::ImDrawListManager::AddLine(draw,{x-r,a.y+tabHeight*.59f},{x+r,a.y+tabHeight*.59f},0xFFE0E0E0,2.f);
            UI::ImDrawListManager::AddLine(draw,{x+r,a.y+tabHeight*.59f},{x+r*1.8f,a.y+tabHeight*.85f},0xFFE0E0E0,2.f);
        }
        if(c.id=="#trash") {
            const auto a=UI::GetItemRectMin(); auto* draw=UI::GetWindowDrawList();
            const float unit=tabHeight/20.f, x=a.x+7.f, y=a.y+2.f;
            UI::ImDrawListManager::AddRect(draw,{x+3*unit,y+5*unit},{x+15*unit,y+17*unit},0xFFE0E0E0,1.f,0,2.f);
            UI::ImDrawListManager::AddLine(draw,{x+1*unit,y+3*unit},{x+17*unit,y+3*unit},0xFFE0E0E0,2.f);
            UI::ImDrawListManager::AddLine(draw,{x+6*unit,y},{x+12*unit,y},0xFFE0E0E0,2.f);
            for(int k=7;k<=11;k+=4) UI::ImDrawListManager::AddLine(draw,{x+k*unit,y+8*unit},{x+k*unit,y+14*unit},0xFFE0E0E0,1.5f);
            if(UI::BeginPopupContextItem("Trash actions")) {
                if(UI::MenuItem(Label("Create tab"),nullptr,false,libraryWritable&&!saveBusy)) {
                    newCategory=true;accessoryCategory=false;weaponCategory=false;tabName[0]=0;openTab=true;UI::CloseCurrentPopup();
                }
                UI::Separator();
                if(UI::MenuItem(Label("Empty Trash"),nullptr,false,libraryWritable&&!saveBusy)) {
                    deletePhotos.clear(); for(const auto& [photo,label]:library.labels) if(label.deleted) deletePhotos.push_back(photo);
                    openDelete=!deletePhotos.empty();
                }
                UI::EndPopup();
            }
        }
        UI::PushStyleColor(UI::ImGuiCol_DragDropTarget,{1.f,.91f,.44f,1.f});
        if(!c.id.empty() && (!c.id.starts_with("#") || c.id=="#trash") && libraryWritable && !saveBusy && UI::BeginDragDropTarget()) {
            if(const auto* payload=UI::AcceptDragDropPayload("OUTFIT_PHOTO")) {
                if(payload->Data && payload->DataSize>1 && payload->DataSize<512 && static_cast<const char*>(payload->Data)[payload->DataSize-1]=='\0') {
                    const std::string photo(static_cast<const char*>(payload->Data));
                    auto next=library; auto& label=next.labels[photo];
                    if(c.id=="#trash") {label.deleted=true; CommitLibrary(std::move(next));}
                    else if(!label.deleted && [&]{std::scoped_lock lock(presetsMutex); return std::any_of(presets.begin(),presets.end(),[&](const auto& p){return p.photo==photo && CollectionFits(p.slotMask,c.id,p.accessories,library,p.weapons);});}()) {if(std::find(label.categories.begin(),label.categories.end(),c.id)==label.categories.end()) label.categories.push_back(c.id); CommitLibrary(std::move(next));}
                }
            }
            UI::EndDragDropTarget();
        }
        UI::PopStyleColor();
        if(c.id!="#trash" && UI::BeginPopupContextItem(("Tab actions##"+c.id).c_str())) {
            if(UI::MenuItem(Label("Create tab"),nullptr,false,libraryWritable&&!saveBusy)) {
                newCategory=true;accessoryCategory=c.accessories || c.id=="#accessories";weaponCategory=c.weapons || c.id=="#weapons";tabName[0]=0;openTab=true;UI::CloseCurrentPopup();
            }
            if(!c.id.empty() && !c.id.starts_with("#") && UI::MenuItem(Label("Edit current tab"),nullptr,false,libraryWritable&&!saveBusy)) {
                editCategory=c.id;newCategory=false;strcpy_s(tabName,c.name.c_str());openTab=true;UI::CloseCurrentPopup();
            }
            UI::EndPopup();
        }
        if(category==c.id && (tabChanged || reveal)) UI::SetScrollHereX(.5f);
    }

    CycleGalleryColumnsWithView(columnsTap,browse);
    UI::EndChild();
    }
    std::vector<Preset> cards;
    {std::scoped_lock lock(presetsMutex); cards=presets;}
    std::map<std::string,int> ranks;
    for(std::size_t n=0;n<library.order.size();++n) ranks[library.order[n]]=static_cast<int>(n);
    auto rank=[&](const auto& p){const auto it=ranks.find(p.photo); return it==ranks.end()?-1:it->second;};
    std::stable_sort(cards.begin(),cards.end(),[&](const auto& a,const auto& b){return rank(a)<rank(b);});
    std::vector<std::string> fullOrder;
    for(const auto& p:cards) fullOrder.push_back(p.photo);
    for(auto& p:cards) {
        const auto it=library.labels.find(p.photo);
        if(it!=library.labels.end() && !it->second.name.empty()) p.name=it->second.name;
    }
    std::erase_if(cards,[&](const auto& p){
        const auto it=library.labels.find(p.photo);
        const bool deleted=it!=library.labels.end() && it->second.deleted;
        if(deleted!=(category=="#trash")) return true;
        if(!CollectionFits(p.slotMask,category,p.accessories,library,p.weapons)) return true;
        if(!category.empty() && !category.starts_with("#") && (it==library.labels.end() || std::find(it->second.categories.begin(),it->second.categories.end(),category)==it->second.categories.end())) return true;
        return search[0] && !ContainsAsciiCaseInsensitive(p.name,search);
    });
    if(missingCheckMode && !missingCheckPending && missingCheckError.empty()) MissingPresetsFirst(cards,missingResults);
    if(autoPanel && AutoRandom::NormalTab(library,category)) {
        Preset randomCard;randomCard.photo=AutoRandom::Token(category);randomCard.name=RandomAutoTitle(randomCard.photo);
        cards.insert(cards.begin(),std::move(randomCard));
    }
    const bool collapseVariations=!autoPanel && category!="#trash" && !missingCheckMode && !photoRetakeActive;
    const auto variationGroups=collapseVariations?Variations::Collapse(cards,library):std::map<std::string,std::vector<Preset>>{};
    if(!variation.Reconcile(variationGroups)) variation={};
    if(cards.empty()) {tabsFocused=true; selected.clear();}
    const int displayColumns=ThumbnailColumns(GalleryColumns(),GalleryPortrait());
    const bool modeChanged=thumbnailModeChanged; thumbnailModeChanged=false;
    const auto filter=category+"|"+search+"|"+std::to_string(GalleryColumns())+std::to_string(showNames)+std::to_string(presetNameLines)+std::to_string(showCounts)+"|missing="+std::to_string(missingOrderSerial);
    const bool reset=filter!=oldFilter; oldFilter=filter;
    if(reset || reveal || modeChanged || openEdit || openDelete) variation={};
    int index=0;
    for(const auto& [representative,choices]:variationGroups)
        if(std::any_of(choices.begin(),choices.end(),[&](const auto& p){return p.photo==selected;})) {selected=representative;break;}
    auto chosen=std::find_if(cards.begin(),cards.end(),[&](const auto& p){return p.photo==selected;});
    if(chosen!=cards.end() && !tabChanged) index=static_cast<int>(chosen-cards.begin());
    const int before=index;
    const bool revealRetake=std::exchange(photoRetakeReveal,false) || photoRetakeLayoutFrames>0;
    if(photoRetakeLayoutFrames) --photoRetakeLayoutFrames;
    if(photoRetakeActive) {
        const auto found=std::find_if(cards.begin(),cards.end(),[&](const auto& p){return p.photo==photoUpdate.Photo();});
        if(found!=cards.end()) {index=static_cast<int>(found-cards.begin()); tabsFocused=false;}
    }
    bool moved=revealRetake || reveal.has_value() || modeChanged || shortcutToPhotos;
    bool enteredPhotos=shortcutToPhotos;
    if(browse && !cards.empty() && tabsFocused && (down || (!columnsFocused && !layoutButtonFocused && !missingCheckFocused && PadPressed(UI::ImGuiKey_GamepadFaceDown,false)))) {tabsFocused=false; columnsFocused=false; layoutButtonFocused=false; missingCheckFocused=false; index=0; moved=true; enteredPhotos=true;}
    if(browse && !cards.empty() && !tabsFocused && !enteredPhotos && !tabChanged) {
        if(down) {index+=displayColumns; moved=true;}
        if(up) {if(index<displayColumns) tabsFocused=true; else index-=displayColumns; moved=true;}
        if(left) {--index; moved=true;}
        if(right) {++index; moved=true;}


        index=std::clamp(index,0,static_cast<int>(cards.size())-1);
    }
    if(!cards.empty()) {selected=cards[index].photo; if(autoPanel) autoSelectedPhoto=selected;}
    auto prepareApplyPreset=[&](const Preset& p){
        auto prepared=p;
        const auto label=library.labels.find(p.photo);
        if(label!=library.labels.end()) {
            prepared.exchangeSlots=label->second.exchangeSlots;
            prepared.exchangeSlotless=label->second.exchangeSlotless;
            prepared.outfitItems=label->second.outfitItems;
            if(label->second.weaponPhoto)prepared.weaponPhoto=*label->second.weaponPhoto;
        }
        return prepared;
    };
    if((category=="#accessories" || category=="#head" ||
        std::any_of(library.categories.begin(),library.categories.end(),[&](const auto& c){return c.id==category && c.accessories;})) && !autoPanel)
        UI::TextWrapped("%s",Tr("Head and accessory sets: click to equip; click again when all registered items are equipped to remove only those items."));
    if(IsWeaponCollection(library,category) && !autoPanel) {
        UI::TextUnformatted(Tr(replenishWeaponAmmo.load()?"Registered hands and voice; registered ammunition is replenished up to 20.":"Registered hands and voice; ammunition must be owned."));
        UI::SameLine();if(UI::Button("?##weaponCategoryHelp"))UI::OpenPopup("Weapon set help");
        UI::SetNextWindowSize({uiLayoutScreen.x*.30f,0},UI::ImGuiCond_Appearing);
        UI::SetNextWindowBgAlpha(1.f);
        if(UI::BeginPopup("Weapon set help")) {
            UI::TextWrapped("%s",Tr("Weapon sets change held equipment only. Missing weapons and shields follow their addition option; registered ammunition has its own replenishment option."));
            UI::TextWrapped("%s",Tr("Weapon sets also remember equipped learned spells and the selected shout or power. An unregistered voice selection stays unchanged. Magic is selected only, never learned or cast."));
            UI::Spacing();UI::TextWrapped("%s",Tr("Select the same equipped weapon set again to unequip it. Clothing stays unchanged."));
            UI::Spacing();UI::TextWrapped("%s",Tr("A weapon set without a shield unequips the current shield. Owned items stay in inventory."));
            UI::Spacing();UI::TextWrapped("%s",Tr("Weapons and shields reproduce smithing only; custom weapon enchantments are not restored."));
            UI::Spacing();UI::TextWrapped("%s",Tr("Register upgraded weapons again to save their smithing value. Only newly generated items receive saved smithing."));
            UI::EndPopup();
        }
        UI::BeginDisabled(saveBusy || studioFollower || command.load());
        if(UI::Button(Label("Register weapon set")) && !saveBusy.exchange(true)) {{std::scoped_lock lock(presetsMutex);requestedName.clear();}command=kSaveWeaponSet;}
        if(UI::IsItemHovered())UI::SetTooltip("%s",Tr("Register held weapons, shields, spells and ammunition without the selected shout or power."));
        UI::EndDisabled();
        UI::SameLine();
        UI::BeginDisabled(saveBusy || studioFollower || command.load());
        if(UI::Button(Label("Register weapons + shout")) && !saveBusy.exchange(true)) {{std::scoped_lock lock(presetsMutex);requestedName.clear();}command=kSaveWeaponVoiceSet;}
        if(UI::IsItemHovered())UI::SetTooltip("%s",Tr("Also register the currently selected shout or power. A shout or power can be registered with empty hands."));
        UI::EndDisabled();
        UI::SameLine();
        UI::BeginDisabled(saveBusy || studioFollower || command.load() || !libraryWritable);
        if(UI::Button(Label("Assign to outfits")))WeaponAssignment::Begin();
        if(UI::IsItemHovered())UI::SetTooltip("%s",Tr("Assign registered weapon sets to outfits."));
        UI::EndDisabled();
        UI::SameLine();
        if(UI::Button(Label("Weapon launcher")))Launcher::BeginEditor();
        if(Launcher::editor)return;
        if(WeaponAssignment::open)return;
    }
    auto queueApply=[&](const Preset& p){
        if(photoRetakeActive || saveBusy || category=="#trash" || (AccessoryToggle::Allowed(p.accessories,p.slotMask,fullOutfitToggle.load()) && verificationTicks)) return;
        if(autoPanel) {autoSelectedPhoto=p.photo; return;}
        std::scoped_lock lock(presetsMutex); requestedPreset=prepareApplyPreset(p);
        requestedAddMissing=addMissing;
        if(p.weapons)command=kApplyWeaponSet;
        else if(TargetAppearanceMode(studioFollower?studioActorID.load():0x14)) {
            if(!TransmogAvailable()) {SetStatus(TransmogUnavailableReason(language==1)); return;}
            command=30;
        } else command=4;
    };
    if(browse && !cards.empty() && !tabsFocused && !enteredPhotos) {
        if(PadPressed(UI::ImGuiKey_GamepadFaceDown,false)) {
            if(variationGroups.contains(cards[index].photo)) {variation.photo=cards[index].photo;variation.pad=true;variation.click=false;variation.index=0;}
            else queueApply(cards[index]);
        }
    }
    if(browse && backAction==Variations::BackAction::CloseGallery) { GALLERY_DIAG("OG-OPEN-DIAG gallery B-close"); command=2; }
    if(browse && RawPadPressed(capturePads[1]) && !saveBusy.exchange(true)) {
        {std::scoped_lock lock(presetsMutex); requestedName.clear();} command=5;
    }
    if(browse && RawPadPressed(capturePads[2]) && !saveBusy.exchange(true)) {
        {std::scoped_lock lock(presetsMutex); requestedName.clear();} command=6;
    }
    if(browse && RawPadPressed(capturePads[0])) {
        if(!saveBusy.exchange(true)) {
            {std::scoped_lock lock(presetsMutex); requestedName.clear();}
            command=3;
        }
    }
    const auto screen=uiLayoutScreen;
    const auto galleryMin=UI::GetWindowPos();const auto gallerySize=UI::GetWindowSize();
    bool variationAnchorVisible=false,variationHovered=false;
    const float footer=UI::GetTextLineHeightWithSpacing()*1.4f;
    // Reserve scrollbar width even when all rows fit. Otherwise its appearance
    // narrows the thumbnails, making them shorter and hiding it again next frame.
    UI::BeginChild("Presets",{0,std::max(UiPx(80.f),UI::GetContentRegionAvail().y-footer)},0,
        UI::ImGuiWindowFlags_NoNavInputs|UI::ImGuiWindowFlags_AlwaysVerticalScrollbar);
    const auto layout=MakeThumbnailLayout(UI::GetContentRegionAvail().x,screen.x,screen.y,GalleryColumns(),GalleryPortrait(),uiFrameScale);
    const float stepX=layout.stepX, w=layout.width, h=layout.height;
    const UI::ImVec2 uv0{layout.uvLeft,0.f}, uv1{layout.uvRight,1.f};
    thumbnailVisibleWidth=layout.uvRight-layout.uvLeft;
    const float textHeight=UI::GetTextLineHeightWithSpacing();
    const float stepY=h+UiPx(16.f)+(showNames?textHeight*std::max(1,presetNameLines):0)+(showCounts?textHeight:0);
    const int totalRows=(static_cast<int>(cards.size())+displayColumns-1)/displayColumns;
    float scroll=reset?0.f:UI::GetScrollY();
    const float viewport=std::max(1.f,UI::GetWindowHeight()-UiPx(16.f));
    if(reset) UI::SetScrollY(0);
    if(moved || index!=before) {
        const float y=(index/displayColumns)*stepY;
        if(y<scroll) scroll=y; else if(y+stepY>scroll+viewport) scroll=y+stepY-viewport;
        scroll=std::max(0.f,scroll); UI::SetScrollY(scroll);
    }
    const int start=std::clamp(static_cast<int>(scroll/stepY)-1,0,totalRows);
    const int finish=std::min(totalRows,start+static_cast<int>(viewport/stepY)+4);
    std::vector<std::string> visible;
    const float origin=UI::GetCursorPosY();
    const AccessoryPhotoFeedback::Key wornKey{studioOpenSerial.load(),studioActorID.load(),presetRevision.load(),libraryRevision};
    std::map<std::string,bool> wornPhotos;std::vector<Preset> wornRequests;
    {std::scoped_lock lock(accessoryPhotoMutex);if(accessoryPhotoKey==wornKey && GetTickCount64()-accessoryPhotoUpdated<1000)wornPhotos=accessoryPhotoWorn;}
    struct PartPhotoFrame {std::string photo;UI::ImVec2 minimum,maximum;bool worn{};};
    std::vector<PartPhotoFrame> partFrames;
    UI::BeginDisabled(saveBusy);
    for(int row=start;row<finish;++row) for(int col=0;col<displayColumns;++col) {
        const int n=row*displayColumns+col; if(n>=static_cast<int>(cards.size())) break;
        const auto& p=cards[n];
        UI::SetCursorPos({UiPx(8.f)+col*stepX,origin+row*stepY});
        UI::BeginGroup();
        if(AutoRandom::IsRandom(p.photo)) {
            UI::PushID(p.photo.c_str());
            const bool highlight=p.photo==selected && !tabsFocused;
            if(highlight)UI::PushStyleColor(UI::ImGuiCol_Button,{.55f,.43f,.19f,1.f});
            if(UI::Button("##randomOutfitCard",{w+UiPx(6.f),h+UiPx(6.f)})){selected=p.photo;autoSelectedPhoto=p.photo;tabsFocused=false;}
            if(highlight)UI::PopStyleColor();
            const auto a=UI::GetItemRectMin(),b=UI::GetItemRectMax();DrawAutoRandomMark(a,b);
            if(UI::IsItemHovered())UI::SetTooltip("%s",Tr("Drag to a condition slot. Choose one outfit from this tab when conditions change. Linked weapons are not applied."));
            if(UI::BeginDragDropSource(UI::ImGuiDragDropFlags_SourceAllowNullID)) {
                UI::SetDragDropPayload("OUTFIT_PHOTO",p.photo.c_str(),p.photo.size()+1);UI::TextUnformatted(p.name.c_str());UI::EndDragDropSource();
            }
            UI::PushTextWrapPos(UI::GetCursorPosX()+w);
            UI::TextWrapped("%s",p.name.c_str());
            UI::PopTextWrapPos();
            UI::PopID();UI::EndGroup();continue;
        }
        const auto path=(photoRetakeActive && p.photo==photoUpdate.Photo() && !photoUpdate.Draft().empty() ? photoUpdate.Draft() : std::filesystem::path("Data/SKSE/Plugins/OutfitGallery/Captures")/p.photo).generic_string();
        visible.push_back(path);
        const auto texture=LoadPortraitView(path);
        if(p.photo==selected && !tabsFocused && !galleryToolbar.toolbar) UI::PushStyleColor(UI::ImGuiCol_Button,{.55f,.43f,.19f,1.f});
        // The overlaid trash X must be able to receive hover/clicks instead of
        // the full-size image button claiming that area first.
        const bool flagged=missingCheckMode && PresetHasMissingData(missingResults,p.photo);
        if(category=="#trash" || flagged) UI::SetNextItemAllowOverlap();
        // The grid reserves 12 px beyond the image width. Keep the button's
        // padding local and bounded so a theme's FramePadding cannot make the
        // next image cover the selection border. Match missing-photo bounds.
        const UI::ImVec2 photoPadding{UiPx(3.f),UiPx(3.f)};
        const bool partialPhoto=!p.weapons && (p.accessories || p.slotMask) && category!="#trash" && !autoPanel;
        if(partialPhoto)UI::PushStyleColor(UI::ImGuiCol_NavHighlight,UI::ImVec4{0,0,0,0});
        UI::PushStyleVar(UI::ImGuiStyleVar_FramePadding,photoPadding);
        const bool clicked=texture?UI::ImageButton(p.photo.c_str(),texture,{w,h},uv0,uv1):UI::Button((std::string(Tr("Missing photo"))+"##"+p.photo).c_str(),{w+UiPx(6.f),h+UiPx(6.f)});
        UI::PopStyleVar();
        if(partialPhoto)UI::PopStyleColor();
        if(p.photo==selected && !tabsFocused && !galleryToolbar.toolbar) UI::PopStyleColor();
        const bool hover=UI::IsItemHovered();
        const auto photoMin=UI::GetItemRectMin(), photoMax=UI::GetItemRectMax();
        for(const auto& iconPath:DrawRegisteredHandIcons(p,photoMin,photoMax,SpellIconUI::Hands(p)))visible.push_back(iconPath);
        if(const auto iconPath=DrawRegisteredVoiceIcon(p,photoMin,photoMax);!iconPath.empty())visible.push_back(iconPath);
        if(const auto g=variationGroups.find(p.photo);g!=variationGroups.end()) {
            const auto badge="+"+std::to_string(g->second.size()-1);
            const float bw=UI::CalcTextSize(badge.c_str()).x+UiPx(12.f),bh=UI::GetTextLineHeightWithSpacing()+UiPx(4.f);
            UI::ImDrawListManager::AddRectFilled(UI::GetWindowDrawList(),{photoMax.x-bw-UiPx(5.f),photoMax.y-bh-UiPx(5.f)},{photoMax.x-UiPx(5.f),photoMax.y-UiPx(5.f)},0xEE202020,0,0);
            UI::ImDrawListManager::AddText(UI::GetWindowDrawList(),{photoMax.x-bw+UiPx(1.f),photoMax.y-bh-UiPx(3.f)},0xFFFFFFFF,badge.c_str());
            if(variation.photo==p.photo) {variation.anchorMin=photoMin;variation.anchorMax=photoMax;variationAnchorVisible=true;}
            if(hoverVariations && hover && variation.photo.empty() && !UI::GetDragDropPayload()) {
                variationHovered=true;
                if(variation.clock.Ready(p.photo,variationNow)) {
                    variation.photo=p.photo;variation.anchorMin=photoMin;variation.anchorMax=photoMax;variationAnchorVisible=true;variation.clock.outside=0;
                }
            }
        }
        if(partialPhoto) {
            wornRequests.push_back(prepareApplyPreset(p));
            const auto mark=wornPhotos.find(p.photo);
            partFrames.push_back({p.photo,photoMin,photoMax,mark!=wornPhotos.end() && mark->second});
        }
        if(!partialPhoto && p.photo==selected && !tabsFocused && !galleryToolbar.toolbar) {
            auto* draw=UI::GetWindowDrawList();
            UI::ImDrawListManager::AddRect(draw,{photoMin.x+UiPx(3.f),photoMin.y+UiPx(3.f)},{photoMax.x-UiPx(3.f),photoMax.y-UiPx(3.f)},0xFF171717,0,0,UiPx(7.f));
            UI::ImDrawListManager::AddRect(draw,{photoMin.x+UiPx(3.f),photoMin.y+UiPx(3.f)},{photoMax.x-UiPx(3.f),photoMax.y-UiPx(3.f)},0xFF70C6E8,0,0,UiPx(4.f));
        }
        DrawLinkedWeaponMark(p,photoMin,photoMax,w,library);
        const auto label=library.labels.find(p.photo);
        // A full outfit override changes full replacement into selected-slot
        // replacement even when all saved slots are selected. For partial
        // outfits an explicit selection equal to the original is unchanged.
        const bool editedScope=label!=library.labels.end() && (label->second.outfitItems.has_value() || (label->second.exchangeSlots.has_value() &&
            (!p.slotMask || *label->second.exchangeSlots!=p.slotMask)));
        if(editedScope) {
            auto* draw=UI::GetWindowDrawList();
            const float radius=std::clamp(w*.024f,3.5f,5.5f);
            // ImageButton's item rectangle includes frame padding. Anchor to
            // the actual image so the halo stays fully inside the photograph.
            const auto padding=photoPadding;
            const UI::ImVec2 center{photoMin.x+padding.x+radius+3.f,photoMin.y+padding.y+radius+3.f};
            UI::ImDrawListManager::AddCircleFilled(draw,center,radius+1.5f,0xD0202020,16);
            UI::ImDrawListManager::AddCircleFilled(draw,center,radius,0xFFEBDD9A,16);
        }
        const auto pad=photoPadding;
        const float missingRadius=std::clamp(w*.055f,8.f,15.f);
        const float editedRadius=std::clamp(w*.024f,3.5f,5.5f);
        const UI::ImVec2 missingCenter{photoMin.x+pad.x+missingRadius+3.f+(editedScope?editedRadius*2.f+8.f:0.f),photoMin.y+pad.y+missingRadius+3.f};
        const float missingHalf=missingRadius+2.f;
        const auto mouse=UI::GetIO()->MousePos;
        const bool overMissing=flagged && mouse.x>=missingCenter.x-missingHalf && mouse.x<=missingCenter.x+missingHalf && mouse.y>=missingCenter.y-missingHalf && mouse.y<=missingCenter.y+missingHalf;
        if(!p.slotMask && !p.accessories && label!=library.labels.end() && std::find(label->second.categories.begin(),label->second.categories.end(),"favorites")!=label->second.categories.end()) {
            DrawFavoriteMark(photoMin,photoMax,w);
        }
        if(hover && !overMissing) UI::SetTooltip("%s",OutfitPhotoTooltip(p,library).c_str());
        if(!photoRetakeActive && UI::IsItemClicked(1)) {contextPhoto=p.photo; strcpy_s(editName,p.name.c_str()); openEdit=true; selected=p.photo;}
        // Gamepad A is handled once above; avoid native-nav activation applying another card.
        const auto photoAction=Variations::PhotoAction(variationGroups.contains(p.photo),hoverVariations,clicked,
            overMissing || UI::GetDragDropPayload() || PadPressed(UI::ImGuiKey_GamepadFaceDown,false));
        if(photoAction!=Variations::PrimaryAction::None) {
            selected=p.photo;tabsFocused=false;columnsFocused=false;layoutButtonFocused=false;missingCheckFocused=false;
            if(photoAction==Variations::PrimaryAction::Expand) {
                variation={};variation.photo=p.photo;variation.click=true;variation.index=0;
                variation.anchorMin=photoMin;variation.anchorMax=photoMax;variationAnchorVisible=true;
            } else queueApply(p);
        }
        UI::PushStyleColor(UI::ImGuiCol_PopupBg,{.07f,.07f,.07f,1.f});
        // Only photo dragging gets extra tolerance; do not modify ImGui's global
        // threshold. A slight movement still releases as a normal ImageButton click.
        // IsMouseDragging uses the maximum distance since mouse-down, retaining
        // the drag once started even when the cursor moves back toward its origin.
        const float photoDragThreshold=std::max(UiPx(36.f),UI::GetIO()->MouseDragThreshold);
        if(!photoRetakeActive && !missingCheckMode && libraryWritable && UI::IsMouseDragging(0,photoDragThreshold) && UI::BeginDragDropSource()) {
            UI::SetDragDropPayload("OUTFIT_PHOTO",p.photo.c_str(),p.photo.size()+1);
            UI::TextUnformatted(p.name.c_str());
            if(texture) UI::Image(texture,{w*.5f,h*.5f},uv0,uv1);
            UI::EndDragDropSource();
        }
        UI::PopStyleColor();
        if(!missingCheckMode && libraryWritable && UI::BeginDragDropTarget()) {
            if(const auto* payload=UI::AcceptDragDropPayload("OUTFIT_PHOTO",UI::ImGuiDragDropFlags_AcceptBeforeDelivery|UI::ImGuiDragDropFlags_AcceptNoDrawDefaultRect)) {
                if(payload->Data && payload->DataSize>1 && payload->DataSize<512 && static_cast<const char*>(payload->Data)[payload->DataSize-1]=='\0') {
                    const std::string source(static_cast<const char*>(payload->Data));
                    const bool after=UI::GetIO()->MousePos.x>(photoMin.x+photoMax.x)*.5f;
                    if(source!=p.photo && payload->Preview) {
                        auto* draw=UI::GetWindowDrawList();
                        UI::ImDrawListManager::AddRect(draw,{photoMin.x+UiPx(3.f),photoMin.y+UiPx(3.f)},{photoMax.x-UiPx(3.f),photoMax.y-UiPx(3.f)},0xFF171717,0,0,UiPx(7.f));
                        UI::ImDrawListManager::AddRect(draw,{photoMin.x+UiPx(3.f),photoMin.y+UiPx(3.f)},{photoMax.x-UiPx(3.f),photoMax.y-UiPx(3.f)},0xFF70E8FF,0,0,UiPx(3.f));
                        const float x=after?photoMax.x-UiPx(5.f):photoMin.x+UiPx(5.f);
                        UI::ImDrawListManager::AddLine(draw,{x,photoMin.y+UiPx(5.f)},{x,photoMax.y-UiPx(5.f)},0xFF171717,10.f);
                        UI::ImDrawListManager::AddLine(draw,{x,photoMin.y+UiPx(5.f)},{x,photoMax.y-UiPx(5.f)},0xFF70E8FF,6.f);
                    }
                    if(payload->Delivery) {
                        auto next=library; next.order=fullOrder;
                        if(MovePhoto(next.order,source,p.photo,after) && CommitLibrary(std::move(next))) selected=source;
                    }
                }
            }
            UI::EndDragDropTarget();
        }
        if(flagged) {
            const auto cursor=UI::GetCursorPos();
            UI::SetCursorScreenPos({missingCenter.x-missingHalf,missingCenter.y-missingHalf});
            UI::BeginDisabled(!libraryWritable || category=="#trash");
            if(UI::InvisibleButton(("##missingTrash"+p.photo).c_str(),{missingHalf*2.f,missingHalf*2.f}) && !UI::GetDragDropPayload()) moveMissingToTrash=p.photo;
            const bool missingHovered=UI::IsItemHovered();
            UI::EndDisabled();
            auto* draw=UI::GetWindowDrawList();
            UI::ImDrawListManager::AddCircleFilled(draw,missingCenter,missingHalf,missingHovered?0xF0404050:0xE0202020,20);
            const float d=missingRadius*.65f;
            UI::ImDrawListManager::AddLine(draw,{missingCenter.x-d,missingCenter.y-d},{missingCenter.x+d,missingCenter.y+d},0xFF8080FF,2.f);
            UI::ImDrawListManager::AddLine(draw,{missingCenter.x-d,missingCenter.y+d},{missingCenter.x+d,missingCenter.y-d},0xFF8080FF,2.f);
            if(missingHovered) UI::SetTooltip("%s",Tr("Move to Trash"));
            UI::SetCursorPos(cursor);
        }
        if(category=="#trash") {
            const auto cursor=UI::GetCursorPos();
            const float size=UI::GetFrameHeight();
            UI::SetCursorScreenPos({photoMax.x-size-3.f,photoMin.y+UiPx(3.f)});
            UI::BeginDisabled(!libraryWritable);
            if(UI::Button(("X##delete"+p.photo).c_str(),{size,size})) {deletePhotos={p.photo}; openDelete=true;}
            UI::EndDisabled();
            UI::SetCursorPos(cursor);
        }
        if(showNames && presetNameLines>0)RenderPresetName(p.name,w,presetNameLines);
        else if(showNames) {
            auto shortName=p.name;
            if(UI::CalcTextSize(shortName.c_str()).x>w) {
                while(!shortName.empty() && UI::CalcTextSize((shortName+"...").c_str()).x>w) {
                    auto last=shortName.size()-1;
                    while(last && (static_cast<unsigned char>(shortName[last])&0xC0)==0x80) --last;
                    shortName.resize(last);
                }
                shortName+="...";
            }
            UI::TextUnformatted(shortName.c_str());
        }
        if(showCounts) UI::Text(Tr("%u items"),static_cast<unsigned>(p.items.size()));
        UI::EndGroup();
    }
    UI::EndDisabled();
    for(const auto& frame:partFrames) {
        const auto colour=AccessoryPhotoFeedback::Colour(frame.photo==selected && !tabsFocused && !galleryToolbar.toolbar,frame.worn);
        if(!colour)continue;
        const UI::ImVec2 a{frame.minimum.x+UiPx(3.f),frame.minimum.y+UiPx(3.f)},b{frame.maximum.x-UiPx(3.f),frame.maximum.y-UiPx(3.f)};
        auto* draw=UI::GetWindowDrawList();
        UI::ImDrawListManager::AddRect(draw,a,b,0xFF171717,0,0,UiPx(7.f));
        UI::ImDrawListManager::AddRect(draw,a,b,colour,0,0,UiPx(4.f));
    }
    {std::scoped_lock lock(accessoryPhotoMutex);
        if(!(accessoryPhotoKey==wornKey)){accessoryPhotoWorn.clear();accessoryPhotoUpdated=0;}
        accessoryPhotoKey=wornKey;accessoryPhotoRequests=std::move(wornRequests);
    }
    UI::SetCursorPos({8,origin+totalRows*stepY}); UI::Dummy({1,1});
    UI::EndChild();
    // Floating strip is confined to the gallery. No modal dimming or grid reflow.
    const bool variationContext=variation.context && UI::IsPopupOpen("Outfit actions");
    if(variation.context && !variationContext) {variation.context=false;variation.clock.outside=0;}
    if(variation.photo.empty() && !variationHovered) variation.clock.candidate.clear();
    if(!variation.photo.empty() && (!variationAnchorVisible || UI::GetDragDropPayload() || (openEdit && !variation.context) || openDelete || (modal && !variationContext) || helpOpen || bindingMode || saveBusy)) variation={};
    if(!variation.photo.empty()) {
        const auto& choices=variationGroups.at(variation.photo);
        variation.index=std::clamp(variation.index,0,static_cast<int>(choices.size())-1);
        const auto* stripStyle=UI::GetStyle();
        const auto strip=Variations::MakeStripLayout(w,h,choices.size(),gallerySize.x-UiPx(20.f),gallerySize.y-UiPx(24.f),
            stripStyle->WindowPadding.x,stripStyle->WindowPadding.y,UiPx(3.f),UiPx(3.f),stripStyle->ItemSpacing.x,stripStyle->ItemSpacing.y,
            UI::GetTextLineHeight(),stripStyle->ScrollbarSize,stripStyle->WindowBorderSize);
        const float thumbW=strip.imageWidth,thumbH=strip.imageHeight,stripW=strip.width,stripH=strip.height;
        const float x=std::clamp((variation.anchorMin.x+variation.anchorMax.x-stripW)*.5f,galleryMin.x+UiPx(8.f),galleryMin.x+gallerySize.x-stripW-UiPx(8.f));
        const float y=std::clamp(variation.anchorMin.y,galleryMin.y+UiPx(8.f),galleryMin.y+gallerySize.y-stripH-UiPx(8.f));
        const auto mouse=UI::GetIO()->MousePos;
        const auto inside=[&](UI::ImVec2 lo,UI::ImVec2 hi){return mouse.x>=lo.x-UiPx(6.f)&&mouse.x<=hi.x+UiPx(6.f)&&mouse.y>=lo.y-UiPx(6.f)&&mouse.y<=hi.y+UiPx(6.f);};
        const bool keep=inside(variation.anchorMin,variation.anchorMax)||inside({x,y},{x+stripW,y+stripH});
        bool close=!variation.pad && !variation.click && !variationContext && variation.clock.Leave(keep,variationNow);
        if(variation.click && !variationContext) {
            const auto* io=UI::GetIO();
            close=variation.clock.Leave(keep,variationNow,250) || UI::IsKeyPressed(UI::ImGuiKey_Escape,false) || PadPressed(UI::ImGuiKey_GamepadFaceRight,false) ||
                (!keep && (UI::IsMouseClicked(0) || UI::IsMouseClicked(1) || io->MouseWheel!=0.f || io->MouseWheelH!=0.f));
        }
        if(variation.pad && !variationContext) {
            if(PadPressed(UI::ImGuiKey_GamepadDpadLeft,false)) variation.index=(variation.index+static_cast<int>(choices.size())-1)%choices.size();
            if(PadPressed(UI::ImGuiKey_GamepadDpadRight,false)) variation.index=(variation.index+1)%choices.size();
            if(!browse && PadPressed(UI::ImGuiKey_GamepadFaceDown,false)) queueApply(choices[variation.index]);
            if(PadPressed(UI::ImGuiKey_GamepadFaceRight,false))close=true;
        }
        UI::SetNextWindowPos({x,y});UI::SetNextWindowSize({stripW,stripH});
        UI::SetNextWindowBgAlpha(.97f);
        if(UI::Begin("##VariationStrip",nullptr,UI::ImGuiWindowFlags_NoTitleBar|UI::ImGuiWindowFlags_NoResize|UI::ImGuiWindowFlags_NoMove|UI::ImGuiWindowFlags_NoSavedSettings|UI::ImGuiWindowFlags_NoFocusOnAppearing|UI::ImGuiWindowFlags_NoCollapse|UI::ImGuiWindowFlags_NoScrollbar|UI::ImGuiWindowFlags_NoScrollWithMouse|UI::ImGuiWindowFlags_NoNavInputs)) {
            // A click on the gallery can raise its root above this persistent
            // window. Reopening with NoFocusOnAppearing does not restore z-order.
            // Raise display order only: keep keyboard/gamepad focus unchanged.
            if(!variationContext)UI::BringWindowToDisplayFront(UI::GetCurrentWindow());
            // Paint only the existing heading row, preserving thumbnail geometry and input.
            const auto headingPos=UI::GetCursorScreenPos();
            const auto headingWindow=UI::GetWindowPos();
            UI::ImDrawListManager::AddRectFilled(UI::GetWindowDrawList(),headingPos,
                {headingWindow.x+UI::GetWindowWidth()-UI::GetStyle()->WindowPadding.x,
                 headingPos.y+UI::GetTextLineHeight()},0xFF4D3D2C,0,0);
            UI::TextUnformatted(Tr("Outfit variations"));
            UI::SetNextWindowContentSize({strip.contentWidth,strip.contentHeight});
            UI::PushStyleVar(UI::ImGuiStyleVar_WindowPadding,{0,0});
            UI::BeginChild(("Variation photos##"+variation.photo).c_str(),{0,0},0,UI::ImGuiWindowFlags_HorizontalScrollbar|UI::ImGuiWindowFlags_NoScrollWithMouse|UI::ImGuiWindowFlags_NoNavInputs);
            if(!variationContext && UI::IsWindowHovered(UI::ImGuiHoveredFlags_RootAndChildWindows)) {
                const auto* wheelIO=UI::GetIO();
                if(wheelIO->MouseWheel!=0.f || wheelIO->MouseWheelH!=0.f)
                    UI::SetScrollX(Variations::WheelScroll(UI::GetScrollX(),UI::GetScrollMaxX(),strip.stride,wheelIO->MouseWheel,wheelIO->MouseWheelH));
            }
            const auto stripOrigin=UI::GetCursorPos();
            const float stride=strip.stride;
            float stripScroll=UI::GetScrollX();
            if(variation.pad) {
                // Explicit content size makes GetContentRegionAvail report the
                // whole row, not the viewport. Use the child window width instead.
                const float available=std::max(1.f,UI::GetWindowWidth()-UI::GetStyle()->WindowPadding.x*2-UI::GetStyle()->WindowBorderSize*2);
                const float target=Variations::RevealScroll(stripScroll,UI::GetScrollMaxX(),variation.index,stride,strip.cardWidth,available);
                UI::SetScrollX(target);
            }
            const auto first=static_cast<std::size_t>(std::max(0.f,std::floor(stripScroll/stride)-1));
            const auto last=std::min(choices.size(),first+static_cast<std::size_t>(stripW/stride)+3);
            for(std::size_t i=first;i<last;++i) {
                UI::SetCursorPos({stripOrigin.x+i*stride,stripOrigin.y});
                UI::BeginGroup();const auto& choice=choices[i];
                const auto path=(std::filesystem::path("Data/SKSE/Plugins/OutfitGallery/Captures")/choice.photo).generic_string();
                visible.push_back(path);const auto texture=LoadPortraitView(path);
                const auto id="variation-"+choice.photo;
                UI::PushStyleVar(UI::ImGuiStyleVar_FramePadding,{UiPx(3.f),UiPx(3.f)});
                const bool clicked=texture?UI::ImageButton(id.c_str(),texture,{thumbW,thumbH},uv0,uv1):UI::Button(id.c_str(),{strip.cardWidth,strip.cardHeight});
                DrawLinkedWeaponMark(choice,UI::GetItemRectMin(),UI::GetItemRectMax(),thumbW,library);
                UI::PopStyleVar();
                if(variation.pad && static_cast<int>(i)==variation.index) {
                    UI::ImDrawListManager::AddRect(UI::GetWindowDrawList(),UI::GetItemRectMin(),UI::GetItemRectMax(),0xFF30C8FF,0,0,3.f);
                }
                if(UI::IsItemHovered())UI::SetTooltip("%s",OutfitPhotoTooltip(choice,library).c_str());
                if(UI::IsItemClicked(1)) {
                    contextPhoto=choice.photo;strcpy_s(editName,choice.name.c_str());openEdit=true;variation.context=true;
                }
                if(clicked && !saveBusy)queueApply(choice);
                UI::Text("%u / %u",static_cast<unsigned>(i+1),static_cast<unsigned>(choices.size()));UI::EndGroup();
            }
            UI::EndChild();UI::PopStyleVar();
        }
        else close=true; // Never retain pad ownership for a non-rendered strip.
        UI::End();if(close)variation={};
    }
    if(!moveMissingToTrash.empty()) {
        auto next=library; next.labels[moveMissingToTrash].deleted=true;
        CommitLibrary(std::move(next));
    }
    if(autoPanel) {
        std::scoped_lock lock(autoMutex);
        for(const auto& photo:autoSlots) if(!photo.empty() && !AutoRandom::IsRandom(photo)) visible.push_back((std::filesystem::path("Data/SKSE/Plugins/OutfitGallery/Captures")/photo).generic_string());
    }
    for(const auto& path:loaded) if(std::find(visible.begin(),visible.end(),path)==visible.end()) DisposePortraitView(path);
    loaded=std::move(visible);
    auto current=std::find_if(cards.begin(),cards.end(),[&](const auto& p){return p.photo==selected;});
    if(current!=cards.end()) UI::Text(Tr("%s  (%u items)"),current->name.c_str(),static_cast<unsigned>(current->items.size()));
    else UI::TextUnformatted(Tr("No outfits in this view."));
    if(current!=cards.end() && (current->slotMask || current->accessories)) {UI::SameLine(); UI::TextUnformatted(Tr(current->accessories?"[Accessories]":"[Selected slots]"));}
    UI::SameLine(0,24); UI::Text(Tr("%u outfits"),static_cast<unsigned>(cards.size()));
    if(openDelete) UI::OpenPopup(Label("Confirm permanent deletion"));
    if(UI::BeginPopupModal(Label("Confirm permanent deletion"),nullptr,UI::ImGuiWindowFlags_AlwaysAutoResize)) {
        UI::TextWrapped(Tr("Permanently delete these presets, photos and their edit backups? This cannot be undone."));
        UI::Text(Tr("%u outfits"),static_cast<unsigned>(deletePhotos.size()));
        if(UI::Button(Label("Delete permanently"))) {
            try {
                for(const auto& photo:deletePhotos) {
                    const auto path=(std::filesystem::path("Data/SKSE/Plugins/OutfitGallery/Captures")/photo).generic_string();
                    DisposePortraitView(path);
                    DeletionTrace trace;
                    if(DetailEnabled()) trace=[](const std::string& line){GALLERY_DIAG("OG-DIAG trash {}",line);};
                    DeleteTrashedFiles(photo,library,"Data/SKSE/Plugins/OutfitGallery",std::move(trace));
                    auto next=library; next.labels.erase(photo); std::erase(next.order,photo); Variations::Remove(next,{photo});
                    if(!CommitLibrary(std::move(next))) break;
                }
            }catch(const std::exception& e){SetStatus(e.what());}
            try {ReloadPresets();}catch(const std::exception& e){SetStatus(e.what());}
            deletePhotos.clear(); UI::CloseCurrentPopup();
        }
        UI::SameLine();
        if(UI::Button(Label("Cancel"))) {deletePhotos.clear(); UI::CloseCurrentPopup();}
        UI::EndPopup();
    }
    if(openEdit) UI::OpenPopup("Outfit actions");
    PrepareGalleryPopup();
    UI::SetNextWindowBgAlpha(1.f);
    const float contextWidth=std::min(UiPx(720.f),uiLayoutScreen.x*.85f);
    UI::SetNextWindowSizeConstraints({contextWidth,0},{contextWidth,uiLayoutScreen.y*.94f});
    UI::SetNextWindowSize({contextWidth,0},UI::ImGuiCond_Always);
    if(UI::BeginPopup("Outfit actions")) {
        Preset contextOutfit;{std::scoped_lock lock(presetsMutex);for(const auto& entry:presets)if(entry.photo==contextPhoto){contextOutfit=entry;break;}}
        const float photoWidth=std::min(UI::GetFontSize()*11.f,UI::GetContentRegionAvail().x*.46f);
        const float actionsWidth=std::max(UI::GetFontSize()*7.f,UI::GetContentRegionAvail().x-photoWidth-UI::GetStyle()->ItemSpacing.x);
        unsigned categoryRows=0;
        if(!contextOutfit.slotMask || contextOutfit.accessories)
            for(const auto& item:library.categories)if(item.accessories==contextOutfit.accessories && item.weapons==contextOutfit.weapons)++categoryRows;
        const float categoryHeight=std::min(uiLayoutScreen.y*.48f,UI::GetFrameHeightWithSpacing()*std::max(3.f,2.2f+categoryRows));
        UI::PushItemWidth(UI::GetContentRegionAvail().x*.76f);
        if(missingCheckMode && !missingCheckPending && missingCheckError.empty()) {
            const auto result=missingResults.find(contextPhoto);
            if(result==missingResults.end()) UI::TextWrapped("%s",Tr("Not checked in this snapshot."));
            else if(!result->second.empty()) {
                UI::TextColored({1.f,.5f,.4f,1.f},"%s",Tr("Missing or changed equipment data"));
                UI::BeginChild("Missing details",{std::min(UiPx(540.f),uiLayoutScreen.x*.85f),std::min(uiLayoutScreen.y*.3f,UI::GetTextLineHeightWithSpacing()*(1.f+result->second.size()*2.f))},0);
                for(const auto& item:result->second) {
                    UI::TextWrapped("%s",item.name.c_str());
                    UI::TextWrapped("%s / %06X",item.plugin.c_str(),item.localID);
                }
                UI::EndChild(); UI::Separator();
            }
        }
        if(UI::MenuItem(language==1?"見た目だけ試着":"Try appearance only",nullptr,false,
            category!="#trash" && !saveBusy && !verificationTicks.load() && !editPending && !command.load())) {
            if(!TransmogAvailable()) SetStatus(TransmogUnavailableReason(language==1));
            else {
                std::scoped_lock lock(presetsMutex);
                for(const auto& p:presets) if(p.photo==contextPhoto) {requestedPreset=prepareApplyPreset(p); command=30; break;}
            }
            UI::CloseCurrentPopup();
        }
        if(!TransmogAvailable() && UI::IsItemHovered()) UI::SetTooltip("%s",TransmogUnavailableReason(language==1).c_str());
        if(UI::MenuItem(Label("Retake photo"),nullptr,false,category!="#trash" && !saveBusy && !verificationTicks.load() && !editPending && !command.load())) {
            try {
                photoUpdate.Begin(contextPhoto);
                photoRetakeName=editName;
                SetStatus("");
                photoRetakeSerial=studioOpenSerial.load(); photoRetakeActive=true;
                captureAllowed=false; autoPanel=false; autoPanelVisible=false; helpOpen=false;
                photoRetakeReveal=true;
                UI::CloseCurrentPopup();
            } catch(const std::exception& e) {SetStatus(e.what());}
        }
        UI::Separator();
        UI::InputText(Label("Name"),editName,sizeof(editName));
        if(UI::Button(Label("Rename")) && editName[0]) {auto next=library; next.labels[contextPhoto].name=editName; CommitLibrary(std::move(next));}
        UI::Separator();
        if(category!="#trash" && !contextOutfit.weapons && !contextOutfit.slotMask && !contextOutfit.accessories) {
            RenderWeaponLink(contextOutfit);UI::Separator();
        }
        bool partialContext=false, accessoryContext=false,weaponContext=false;
        {std::scoped_lock lock(presetsMutex); for(const auto& p:presets) if(p.photo==contextPhoto) {partialContext=p.slotMask!=0 || p.accessories || p.weapons; accessoryContext=p.accessories;weaponContext=p.weapons;}}
        if(!weaponContext && UI::Button(Label("Equipment management"))) {
            {std::scoped_lock lock(editMutex);editSnapshot={};}
            {std::scoped_lock lock(presetsMutex);
                for(const auto& p:presets) if(p.photo==contextPhoto) {scopeEditing=p; break;}
                scopeRequest=scopeEditing; scopeReady=false; scopeMasks.clear();scopeNames.clear();scopeEnchanted.clear();scopeMissing.clear(); scopeError.clear();
            }
            const auto label=library.labels.find(contextPhoto);
            scopeItems=label!=library.labels.end()?label->second.outfitItems:std::nullopt;
            scopeDraftInitialized=label!=library.labels.end() && label->second.exchangeSlots.has_value();
            scopeDraft=scopeDraftInitialized ? *label->second.exchangeSlots : 0;
            scopeSlotless=scopeDraftInitialized?label->second.exchangeSlotless:std::vector<std::string>{};
            command=10; openScope=true; UI::CloseCurrentPopup();
        }
        bool contentEdited=false;
        {std::scoped_lock lock(presetsMutex);for(const auto& p:presets)if(p.photo==contextPhoto)contentEdited=p.equipmentEdited;}
        if(contentEdited) {UI::SameLine();UI::TextUnformatted(Tr("Equipment edited"));}
        UI::PopItemWidth();
        UI::BeginGroup();UI::BeginGroup();
        UI::BeginChild("Context categories",{actionsWidth,categoryHeight},0);
        if(!partialContext || accessoryContext || weaponContext) UI::TextUnformatted(Tr("Categories (multiple allowed)"));
        if(!partialContext || accessoryContext || weaponContext) for(const auto& c:library.categories) {
            if(c.accessories!=accessoryContext || c.weapons!=weaponContext) continue;
            const auto found=library.labels.find(contextPhoto);
            bool member=found!=library.labels.end() && std::find(found->second.categories.begin(),found->second.categories.end(),c.id)!=found->second.categories.end();
            if(UI::Checkbox((CategoryTitle(c)+"##"+c.id).c_str(),&member)) {
                auto next=library; auto& list=next.labels[contextPhoto].categories;
                if(member) list.push_back(c.id); else std::erase(list,c.id);
                CommitLibrary(std::move(next)); break;
            }
        }
        const auto found=library.labels.find(contextPhoto);
        const bool deleted=found!=library.labels.end()&&found->second.deleted;
        if(UI::Button(Label(deleted?"Restore from Trash":"Move to Trash"))) {auto next=library; next.labels[contextPhoto].deleted=!deleted; if(CommitLibrary(std::move(next))) UI::CloseCurrentPopup();}
        UI::EndChild();UI::EndGroup();UI::SameLine();
        UI::BeginGroup();RenderWeaponPortrait(contextOutfit,library,photoWidth,categoryHeight);UI::EndGroup();UI::EndGroup();
        UI::Separator();
        if(UI::Button(Label("Close"))) UI::CloseCurrentPopup();
        UI::EndPopup();
    }
    if(openScope) UI::OpenPopup(Label("Equipment management"));
    PrepareEquipmentDialog();
    bool managementOpen=true;
    UI::SetNextWindowBgAlpha(1.f);
    if(UI::BeginPopupModal(Label("Equipment management"),editPending?nullptr:&managementOpen,UI::ImGuiWindowFlags_NoSavedSettings)) {
        UI::BeginChild("Management body",{0,-UI::GetFrameHeightWithSpacing()-UI::GetStyle()->ItemSpacing.y});
        UI::TextUnformatted(scopeEditing.name.c_str());
        if(scopeEditing.equipmentEdited) {UI::SameLine();UI::TextUnformatted(Tr("Equipment edited"));}
        // Measure the parent before entering the auto-sized section. Reserve the
        // controls below; give the remaining height to the equipment list.
        const float row=UI::GetFrameHeightWithSpacing();
        const float lowerRows=(scopeEditing.slotMask || scopeEditing.accessories)?10.f:9.f;
        const float scopeChoicesHeight=std::max(row*4.f,UI::GetContentRegionAvail().y-row*lowerRows-UI::GetStyle()->ItemSpacing.y*8.f);
        const bool fullOutfit=!scopeEditing.slotMask && !scopeEditing.accessories;
        if(fullOutfit)RenderWeaponLink(scopeEditing);
        UI::Spacing();BeginEquipmentSection("Scope section",fullOutfit?"Equipment to wear":"Exchange slots",false);
        bool readyScope; std::vector<std::uint32_t> masks; std::vector<std::string> names;std::vector<bool> enchanted,missing; std::string error;
        {std::scoped_lock lock(presetsMutex);readyScope=scopeReady;masks=scopeMasks;names=scopeNames;enchanted=scopeEnchanted;missing=scopeMissing;error=scopeError;}
        const auto displayName=[&](std::size_t n) {
            auto name=n<names.size()?names[n]:scopeEditing.items[n].name;
            if(n<missing.size() && missing[n])name=std::string(Tr("Missing equipment"))+": "+name;
            if(n<enchanted.size() && enchanted[n])name+=" ["+std::string(Tr("Enchanted"))+"]";
            return name;
        };
        if(!readyScope) UI::TextUnformatted(Tr("Loading equipment slots..."));
        else if(!error.empty()) UI::TextWrapped("%s",StatusText(error).c_str());
        else {
            const auto available=AvailableExchangeSlots(scopeEditing,masks);
            std::vector<std::string> allSlotless;
            for(std::size_t n=0;n<masks.size();++n) if(!masks[n] && scopeEditing.items[n].kind=="armor") allSlotless.push_back(ExchangeItemKey(scopeEditing.items[n]));
            if(!scopeDraftInitialized) {scopeDraft=available;scopeSlotless=allSlotless;scopeDraftInitialized=true;}
            if(fullOutfit && !scopeItems) {
                auto legacy=scopeEditing;
                if(scopeDraftInitialized) {legacy.exchangeSlots=scopeDraft;legacy.exchangeSlotless=scopeSlotless;}
                const auto filtered=FilterExchangeSlots(legacy,masks);
                scopeItems=std::vector<std::string>{};
                for(const auto& item:filtered.items) if(item.kind=="armor") scopeItems->push_back(ExchangeItemKey(item));
            }
            UI::BeginChild("Scope choices",{0,scopeChoicesHeight});
            if(fullOutfit) {
                for(std::size_t n=0;n<scopeEditing.items.size();++n) {
                    const auto& item=scopeEditing.items[n]; if(item.kind!="armor") continue;
                    const auto key=ExchangeItemKey(item);
                    bool checked=std::find(scopeItems->begin(),scopeItems->end(),key)!=scopeItems->end();
                    UI::PushID(static_cast<int>(n));
                    std::string slots;
                    for(unsigned bit=0;bit<32;++bit) if(masks[n]&(1u<<bit)) {
                        if(!slots.empty()) slots+=", ";
                        slots+=std::to_string(bit+30);
                    }
                    const auto itemLabel="["+(slots.empty()?(n<missing.size() && missing[n]?std::string("?"):std::string(Tr("No biped slot"))):slots)+"] "+displayName(n);
                    if(UI::Checkbox(itemLabel.c_str(),&checked)) {if(checked) scopeItems->push_back(key);else std::erase(*scopeItems,key);}
                    UI::PopID();
                }
            } else {
            for(unsigned bit=0;bit<32;++bit) if(available&(1u<<bit)) {
                bool checked=(scopeDraft&(1u<<bit))!=0;
                if(UI::Checkbox(std::to_string(bit+30).c_str(),&checked)) {
                    scopeDraft=ToggleExchangeSlot(scopeDraft,1u<<bit,checked,masks);
                }
                for(std::size_t n=0;n<masks.size();++n) if(masks[n]&(1u<<bit)) {UI::SameLine(); UI::TextWrapped("%s",displayName(n).c_str());}
            }
            for(std::size_t n=0;n<masks.size();++n) if(!masks[n] && scopeEditing.items[n].kind=="armor") {
                const auto key=ExchangeItemKey(scopeEditing.items[n]);
                bool checked=std::find(scopeSlotless.begin(),scopeSlotless.end(),key)!=scopeSlotless.end();
                UI::PushID(static_cast<int>(n));
                if(UI::Checkbox(displayName(n).c_str(),&checked)) {if(checked) scopeSlotless.push_back(key);else std::erase(scopeSlotless,key);}
                UI::PopID();UI::SameLine();UI::TextUnformatted(Tr("Slotless equipment"));
            }
            }
            UI::EndChild();
            if(UI::Button(Label("Select all slots"))) {scopeDraft=available;scopeSlotless=allSlotless;if(fullOutfit) {scopeItems=std::vector<std::string>{};for(const auto& item:scopeEditing.items) if(item.kind=="armor") scopeItems->push_back(ExchangeItemKey(item));}}
            UI::SameLine(); if(UI::Button(Label("Clear slot selection"))) {scopeDraft=0;scopeSlotless.clear();if(fullOutfit) scopeItems=std::vector<std::string>{};}
            if(fullOutfit?scopeItems->empty():(!scopeDraft && scopeSlotless.empty())) UI::TextUnformatted(Tr(fullOutfit?"No equipment selected. Equipment unchanged.":"No exchange slots selected. Equipment unchanged."));
            if(UI::Button(Label(fullOutfit?"Save equipment selection":"Save exchange slots"))) {
                auto next=library;
                if(fullOutfit) {auto& label=next.labels[scopeEditing.photo];label.outfitItems=scopeItems;label.exchangeSlots.reset();label.exchangeSlotless.clear();}
                else {next.labels[scopeEditing.photo].exchangeSlots=scopeDraft;next.labels[scopeEditing.photo].exchangeSlotless=scopeSlotless;}
                if(CommitLibrary(std::move(next))) {SetStatus(fullOutfit?"Equipment selection saved. Applies on the next outfit change.":"Exchange slots saved. Applies on the next outfit change."); UI::CloseCurrentPopup();}
            }
        }
        if(UI::Button(Label(fullOutfit?"Use all saved equipment":"Restore original slot range"))) {
            auto next=library; next.labels[scopeEditing.photo].exchangeSlots.reset();next.labels[scopeEditing.photo].exchangeSlotless.clear();next.labels[scopeEditing.photo].outfitItems.reset();
            if(CommitLibrary(std::move(next))) UI::CloseCurrentPopup();
        }
        UI::EndChild();UI::Spacing();UI::Spacing();
        BeginEquipmentSection("Content section","Saved equipment",true);
        if(RenderPresetEditor(scopeEditing,libraryWritable && !editPending)) UI::CloseCurrentPopup();
        UI::EndChild();UI::Spacing();
        if(UI::CollapsingHeader(Label("Equipment help"))) {
        if(fullOutfit) UI::TextWrapped("%s",Tr("Replace the full outfit with checked equipment. Unchecked equipment stays saved but is not worn. Previous outfit items are removed."));
        else {
        UI::TextWrapped("%s",Tr("Slot selection changes only the exchange range. Equipment editing changes the saved outfit contents."));
        UI::TextWrapped(Tr("Items sharing a slot change together. Multi-slot items require all their slots."));
        UI::TextWrapped(Tr("Worn items overlapping selected slots are replaced as whole items, including their other slots."));
        }
        }
        UI::EndChild();
        UI::BeginDisabled(editPending);
        if(UI::Button(Label("Cancel"))) UI::CloseCurrentPopup();
        UI::EndDisabled();
        UI::EndPopup();
    }
    if(openTab) UI::OpenPopup("Edit category");
    if(UI::BeginPopup("Edit category")) {
        UI::InputText(Label("Tab name"),tabName,sizeof(tabName));
        if(newCategory) {
            if(UI::BeginCombo(Label("Tab contents"),Tr(weaponCategory?"Weapon sets":accessoryCategory?"Accessory sets":"Full outfit sets"))) {
                if(UI::Selectable(Label("Full outfit sets"),!accessoryCategory && !weaponCategory)) {accessoryCategory=false;weaponCategory=false;}
                if(UI::Selectable(Label("Accessory sets"),accessoryCategory)) {accessoryCategory=true;weaponCategory=false;}
                if(UI::Selectable(Label("Weapon sets"),weaponCategory)) {weaponCategory=true;accessoryCategory=false;}
                UI::EndCombo();
            }
            UI::TextWrapped("%s",Tr(weaponCategory?"Register weapon sets in Weapons first, then classify them here.":"Accessory sets are still registered in Accessories first. Classify them here afterward."));
        } else {
            const auto tab=std::find_if(library.categories.begin(),library.categories.end(),[&](const auto& c){return c.id==editCategory;});
            if(tab!=library.categories.end()) UI::TextUnformatted(Tr(tab->weapons?"Weapon sets":tab->accessories?"Accessory sets":"Full outfit sets"));
        }
        if(UI::Button(Label("Save tab"))&&tabName[0]) {
            auto next=library;
            if(newCategory) {const auto id="tab-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()); next.categories.push_back({id,tabName,accessoryCategory,weaponCategory});}
            else for(auto& c:next.categories) if(c.id==editCategory) c.name=tabName;
            if(CommitLibrary(std::move(next))) UI::CloseCurrentPopup();
        }
        if(!newCategory && UI::Button(Label("Remove tab (keep outfits)"))) {
            auto next=library; std::erase_if(next.categories,[&](const auto& c){return c.id==editCategory;});
            for(auto& [key,label]:next.labels) std::erase(label.categories,editCategory);
            if(CommitLibrary(std::move(next))) {category.clear(); UI::CloseCurrentPopup();}
        }
        if(UI::Button(Label("Cancel"))) UI::CloseCurrentPopup();
        UI::EndPopup();
    }
}





