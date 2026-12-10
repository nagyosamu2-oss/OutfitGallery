#include "ClothingPanelAccess.h"
void FocusClothingAction(ClothingEditorPadState& pad,ClothingPadControl control,bool ready) {
    if(pad.focusRoot && ready && pad.control==control){UI::SetKeyboardFocusHere();UI::NavRestoreHighlightAfterMove();pad.focusRoot=false;pad.actionFocused=true;}
}
void TrackClothingAction(ClothingEditorPadState& pad,ClothingPadControl control,bool restoring) {
    if(!restoring && UI::IsItemFocused()){pad.control=control;pad.actionFocused=true;}
}
#include "ClothingEditorHelpUI.inc"
#include "ClothingFavoritesUI.inc"
#include "ClothingWigFilterUI.inc"
#include "ClothingSetPickerUI.inc"
// Renderer-only outfit editor. No engine record access or inventory writes.
int ClothingEditorBackgroundFlags(bool editing) {return editing?UI::ImGuiWindowFlags_NoBringToFrontOnFocus:0;}
std::string TryOnSlotLabel(std::uint32_t mask) {
    std::string result;
    for(unsigned bit=0;bit<32;++bit)if(mask&(1u<<bit)){if(!result.empty())result+=',';result+=std::to_string(bit+30);}
    return result;
}
#include "ClothingWornPanelUI.inc"
#include "ClothingWorldModelUI.inc"
#include "ClothingModelGridUI.inc"
#include "ClothingModelToolbarUI.inc"
void RenderTryOnDialogs() {
    const auto display=UI::GetIO()->DisplaySize;
    const auto framebuffer=UI::GetIO()->DisplayFramebufferScale;
    const auto layout=ResolveLayoutSize({display.x,display.y},{framebuffer.x,framebuffer.y},ReadLayoutSurface());
    static ClothingConfirmHold confirmHold;
    bool& modelGrid=editorModelImages;static bool equipmentPanelPinned{};static ClothingPanelAccess panelAccess;
    static bool allNameSearch{};static ClothingSearchDebounce nameSearchDelay;static unsigned nameSourceRevision{};
    static bool picker{},comparePicker{},editorHelpRequested{};static ClothingPickerMouseExit pickerMouseExit;static std::string pickerCategory;static char search[128]{},pluginSearch[128]{};
    static ClothingAreaDwell wornHover,restoreArea;
    static ClothingHoverPreview hoverPreview;static bool restoreHover{};
    static ClothingEditorPadState pad;
    struct PanelOrigin {ClothingEditorPadState pad;unsigned id{};bool valid{},restore{},restoreRoot{};};
    static PanelOrigin panelOrigin;
    static ClothingSort sortOrder{ClothingSort::basic};
    static unsigned uiSession{};static ClothingPhotoCache photoCache;static ClothingWornSelection wornSelection;static ClothingRecentSelection recentSelection;
    photoCache.BeginFrame(studioOpenSerial.load(),[](const auto& path){DisposeClothingPhotoView(path);});
    if(uiSession!=studioOpenSerial.load()){uiSession=studioOpenSerial.load();panelOrigin={};confirmHold.Reset();equipmentPanelPinned=false;panelAccess.Reset();allNameSearch=false;nameSearchDelay={};sortOrder=ClothingSort::basic;hoverPreview.Reset();wornHover.Reset();restoreArea.Reset();restoreHover=false;recentSelection.Reset();pad.Reset();picker=false;comparePicker=false;pickerMouseExit.Reset();pickerCategory.clear();editorHelpRequested=false;search[0]=pluginSearch[0]=0;}
    TryOnCustomState state;{std::scoped_lock lock(randomTryOnMutex);state=tryOnCustom;}
    if(state.revision!=nameSourceRevision) {
        nameSourceRevision=state.revision;
        if(state.operation==6 || state.operation==9){allNameSearch=false;nameSearchDelay={};}
    }
    if(state.closeRequested || state.session!=studioOpenSerial.load() ||
       (state.ready && !tryOnCustomPending && !ClothingEditActive())) {
        tryOnCustomVisible=false;clothingEditorInput=false;picker=false;
    }
    if(panelOrigin.restore && tryOnCustomVisible) {
        panelOrigin.restore=false;pad=panelOrigin.pad;
        if(pad.area==ClothingPadArea::candidates)pad.Candidates();
        else {pad.Controls();pad.focusRoot=false;panelOrigin.restoreRoot=panelOrigin.id!=0;if(!panelOrigin.restoreRoot)pad.Controls();}
    }
    const bool padBackRequested=clothingEditorBackRequested.exchange(false);
    const bool keyboardBackRequested=clothingEditorKeyboardBackRequested.exchange(false);
    const bool backRequested=padBackRequested || keyboardBackRequested;
    bool popupNow=UI::IsPopupOpen(nullptr,UI::ImGuiPopupFlags_AnyPopupId);
    if(backRequested && tryOnCustomVisible) {
        restoreHover=true;hoverPreview.Invalidate();
        UI::ClearActiveID();
        if(popupNow || pad.popupOpen){pad.control=ClothingPadControl::favorites;pad.Controls();}
        else if(picker){picker=false;pad.Controls();}
        else if(pad.area==ClothingPadArea::worn || equipmentPanelPinned || panelAccess.open) {
            panelOrigin={};equipmentPanelPinned=false;panelAccess.Reset();wornHover.Reset();
            hoverPreview.Input(false,true);pad.Controls();
        }
        else if(pad.area!=ClothingPadArea::controls){pad.Controls();}
        else if(!tryOnCustomPending && padBackRequested && !keyboardBackRequested) {
            pad.control=ClothingPadControl::cancel;pad.Controls();
        }
        else if(!tryOnCustomPending) {
            if(ClothingEditActive())ClothingEditRequest(4);
            else {tryOnCustomVisible=false;clothingEditorInput=false;}
        }
    }
    bool ready=state.ready && !tryOnCustomPending && !saveBusy && command.load()==0;
    bool padAccept=ClothingPickerPad(UI::ImGuiKey_GamepadFaceDown,false);
    const bool confirmPressed=padAccept,candidateOrigin=pad.area==ClothingPadArea::candidates;
    const bool confirmHeld=ClothingConfirmHeld();
    bool hoverPadInput=padAccept;
    for(auto key:{UI::ImGuiKey_GamepadDpadLeft,UI::ImGuiKey_GamepadDpadRight,UI::ImGuiKey_GamepadDpadUp,UI::ImGuiKey_GamepadDpadDown,UI::ImGuiKey_GamepadLStickLeft,UI::ImGuiKey_GamepadLStickRight,UI::ImGuiKey_GamepadLStickUp,UI::ImGuiKey_GamepadLStickDown,UI::ImGuiKey_GamepadL1,UI::ImGuiKey_GamepadR1,UI::ImGuiKey_GamepadL2,UI::ImGuiKey_GamepadR2})hoverPadInput|=ClothingPickerPad(key,true);
    hoverPreview.Input(UI::GetIO()->MouseDelta.x!=0 || UI::GetIO()->MouseDelta.y!=0,hoverPadInput);
    const bool previewToggleFrame=tryOnCustomVisible && !picker && !popupNow && !pad.popupOpen && !backRequested && ready &&
        !padAccept && !UI::GetIO()->WantTextInput && !UI::IsAnyItemActive() && ClothingEditorPreviewTogglePressed();
    if(previewToggleFrame) {
        hoverPreview.enabled=!hoverPreview.enabled;hoverPreview.Invalidate();hoverPreview.Input(false,true);
        if(!hoverPreview.enabled)restoreHover=true;
    }
    ClothingEditorCycleColumns(tryOnCustomVisible && picker && !popupNow && !pad.popupOpen && !backRequested && ready &&
        !padAccept && !UI::GetIO()->WantTextInput && !UI::IsAnyItemActive());
    if(ClothingEditorCycleModelColumns(tryOnCustomVisible && modelGrid && !picker && !popupNow && !pad.popupOpen && !backRequested && ready &&
        !padAccept && !UI::GetIO()->WantTextInput && !UI::IsAnyItemActive(),editorModelColumns) && pad.area==ClothingPadArea::candidates)pad.Candidates();
    bool openedPicker=false,shortcutFrame=false,lockFocusRequested=false;
    const bool sortFrame=tryOnCustomVisible && !picker && !popupNow && !pad.popupOpen && !backRequested && ready &&
        !padAccept && !UI::GetIO()->WantTextInput && !UI::IsAnyItemActive() && ClothingEditorSortPressed();
    if(sortFrame)sortOrder=NextClothingSort(sortOrder);

    if(tryOnCustomVisible && !picker && !popupNow && !pad.popupOpen && !backRequested && ready && !UI::GetIO()->WantTextInput && !UI::IsAnyItemActive()) {
        const bool head=ClothingPickerPad(UI::ImGuiKey_GamepadL2,false),accessory=ClothingPickerPad(UI::ImGuiKey_GamepadR2,false);
        const bool previous=ClothingPickerPad(UI::ImGuiKey_GamepadL1,false),next=ClothingPickerPad(UI::ImGuiKey_GamepadR1,false);
        const bool controls=previous || next;
        if(head || accessory || controls) {
            shortcutFrame=true;UI::ClearActiveID();pickerMouseExit.Reset();
            if(head || accessory) {
                panelOrigin={};pad.Controls();picker=true;comparePicker=true;openedPicker=true;pickerCategory=head?"#head":"#accessories";search[0]=0;
                pad.control=head?ClothingPadControl::head:ClothingPadControl::accessories;pad.area=ClothingPadArea::photos;pad.focusRoot=false;
            } else if(next) {
                confirmHold.Reset();hoverPreview.Invalidate();restoreHover=true;
                if(pad.worn || equipmentPanelPinned || panelAccess.open) {
                    equipmentPanelPinned=false;panelAccess.Reset();wornHover.Reset();
                    hoverPreview.Input(false,true);pad.Controls();pad.focusRoot=false;
                    panelOrigin.restore=panelOrigin.valid;panelOrigin.valid=false;
                    if(!panelOrigin.restore)pad.Controls();
                } else {
                    panelOrigin.pad=pad;panelOrigin.id=UI::GetFocusID();
                    panelOrigin.valid=pad.area==ClothingPadArea::controls || pad.area==ClothingPadArea::candidates;
                    panelOrigin.restoreRoot=false;pad.Worn();
                }
                padAccept=false;
            } else {panelOrigin={};pad.Action(-1);}
        }
    }
    // Sample the origin before Left can return from the right panel. That
    // return press must never also lock the newly focused candidate.
    const bool candidateLockFrame=tryOnCustomVisible && !modelGrid && !picker && pad.area==ClothingPadArea::candidates &&
        !popupNow && !pad.popupOpen && !backRequested && ready && !padAccept && !shortcutFrame && !UI::GetIO()->WantTextInput &&
        (ClothingPickerPad(UI::ImGuiKey_GamepadDpadLeft,false) || ClothingPickerPad(UI::ImGuiKey_GamepadLStickLeft,false));
    bool focusReady=ready && !shortcutFrame;
    if(tryOnCustomVisible && !modelGrid && !picker && !popupNow && !backRequested && ready && !shortcutFrame) {
        const bool right=ClothingPickerPad(UI::ImGuiKey_GamepadDpadRight,false)||ClothingPickerPad(UI::ImGuiKey_GamepadLStickRight,false);
        const bool left=ClothingPickerPad(UI::ImGuiKey_GamepadDpadLeft,false)||ClothingPickerPad(UI::ImGuiKey_GamepadLStickLeft,false);
        if(pad.area==ClothingPadArea::candidates && right)pad.Worn();
        else if(pad.area==ClothingPadArea::worn && left)pad.Candidates();
    }
    static bool focusNext=true,closeFromTitle{};
    if(!tryOnCustomVisible){panelOrigin={};confirmHold.Reset();panelAccess.Reset();equipmentPanelPinned=false;editorHelpRequested=false;hoverPreview.Reset();wornHover.Reset();restoreArea.Reset();restoreHover=false;comparePicker=false;pickerMouseExit.Reset();pad.Reset();focusNext=true;closeFromTitle=false;WorldModelThumbnails::Clear();WorldModel::ClearRequest();wornSelection.Reset();recentSelection.Reset();}
    if(tryOnCustomVisible) {
        captureAllowed=state.ready && !tryOnCustomPending && !saveBusy && command.load()==0 &&
            !UI::GetIO()->WantTextInput && !UI::IsPopupOpen(nullptr,UI::ImGuiPopupFlags_AnyPopupId);
        ProcessClothingEditorCapturePad();
        const float top=std::clamp(clothingEditorTop,layout.height*.12f,layout.height*.35f);
        UI::SetNextWindowPos({layout.width*.01f,top},UI::ImGuiCond_Always);
        UI::SetNextWindowSize({layout.width*.515f,layout.height*.98f-top},UI::ImGuiCond_Always);
        if(focusNext){UI::SetNextWindowFocus();focusNext=false;}
        UI::SetNextWindowBgAlpha(1.f);
        bool mouseRestoreZone=false;float mouseRestoreDelay=.15f;
        std::optional<std::size_t> hoverTarget;
        bool titleOpen=true;
        if(UI::Begin(EquipmentText("着替え編集###tryOnCustom","Edit outfit###tryOnCustom"),&titleOpen,UI::ImGuiWindowFlags_NoSavedSettings|UI::ImGuiWindowFlags_NoCollapse|(picker?UI::ImGuiWindowFlags_NoNavInputs:0))) {
            const auto editorMin=UI::GetWindowPos(),editorSize=UI::GetWindowSize();
            const bool editorHelpShowing=RenderClothingEditorHelp(layout.width,layout.height,backRequested,editorHelpRequested);
            editorHelpRequested=false;
            if(editorHelpShowing){popupNow=true;padAccept=false;ready=false;focusReady=false;}
            // A may already be prepared by native navigation when a shortcut
            // arrives. Transition IDs prevent it matching an old control.
            if(shortcutFrame)UI::PushID("##editorShortcutTransition");
            const bool mousePickerBack=picker && !popupNow && !pad.popupOpen && !shortcutFrame && UI::IsMouseClicked(1) &&
                UI::IsWindowHovered(UI::ImGuiHoveredFlags_RootAndChildWindows|UI::ImGuiHoveredFlags_AllowWhenBlockedByActiveItem);
            if(mousePickerBack){picker=false;UI::ClearActiveID();pad.Controls();pad.focusRoot=false;}
            const bool restoringAction=pad.focusRoot;pad.actionFocused=false;
            // Reserve B for this editor before the next ImGui navigation pass.
            // The game's existing editor-only input bridge remains authoritative.
            const auto backOwner=UI::GetID("##clothingEditorBack");
            UI::SetKeyOwner(UI::ImGuiKey_GamepadFaceRight,backOwner,0);
            // Reserve Start from ImGui window switching while this editor owns input.
            if(!popupNow)UI::SetKeyOwner(UI::ImGuiKey_GamepadStart,backOwner,0);
            if(pad.area==ClothingPadArea::candidates || pad.area==ClothingPadArea::worn) {
                for(auto key:{UI::ImGuiKey_GamepadDpadLeft,UI::ImGuiKey_GamepadDpadRight,UI::ImGuiKey_GamepadLStickLeft,UI::ImGuiKey_GamepadLStickRight})UI::SetKeyOwner(key,backOwner,0);
            }
            if(!picker && pad.area==ClothingPadArea::candidates && !popupNow)UI::SetKeyOwner(UI::ImGuiKey_GamepadFaceDown,backOwner,0);
            if(modelGrid && !picker && pad.area==ClothingPadArea::candidates && !popupNow) {
                for(auto key:{UI::ImGuiKey_GamepadDpadUp,UI::ImGuiKey_GamepadDpadDown,UI::ImGuiKey_GamepadLStickUp,UI::ImGuiKey_GamepadLStickDown,UI::ImGuiKey_GamepadFaceDown})UI::SetKeyOwner(key,backOwner,0);
            }
            if(pad.focusRoot && focusReady)UI::SetWindowFocus();
            if(UI::IsWindowFocused() && !pad.focusCandidates && !pad.focusWorn && !picker && !pad.focusRoot){pad.area=ClothingPadArea::controls;pad.worn=false;}
            UI::BeginDisabled(editorHelpShowing || tryOnCustomPending || !state.ready || saveBusy || command.load()!=0);
            const auto pluginLabel=EquipmentText("プラグイン名###editPluginSearch","Filter###editPluginSearch");
            const float historyWidth=UI::CalcTextSize(EquipmentText("お気に入りプラグイン","Favorite plugins")).x+UI::GetStyle()->FramePadding.x*2;
            const float labelWidth=UI::CalcTextSize(EquipmentText("プラグイン名","Filter")).x;
            const auto searchLabel=EquipmentText("装備名検索","Equipment name search");
            const float searchWidth=UI::CalcTextSize(searchLabel).x+UI::GetFrameHeight()+UI::GetStyle()->ItemInnerSpacing.x;
            const float pluginLabelWidth=UI::CalcTextSize(EquipmentText("装備プラグイン","Plugin")).x;
            const float pluginFieldWidth=std::max(48.f,std::min(UI::GetContentRegionAvail().x*.65f,
                UI::GetContentRegionAvail().x-pluginLabelWidth-searchWidth-UI::GetStyle()->ItemSpacing.x*3.f));
            const float favoriteOffset=std::max(48.f,UI::GetContentRegionAvail().x-historyWidth-labelWidth-UI::GetStyle()->ItemSpacing.x*3)-pluginFieldWidth;
            UI::SetNextItemWidth(pluginFieldWidth);
            UI::InputText(pluginLabel,pluginSearch,sizeof(pluginSearch));
            UI::SameLine();UI::SetCursorPosX(UI::GetCursorPosX()+favoriteOffset);
            RenderClothingFavorites(state,backRequested,picker,pad.focusRoot && focusReady && pad.control==ClothingPadControl::favorites);
            if(pad.focusRoot && focusReady && pad.control==ClothingPadControl::favorites)pad.focusRoot=false;

            UI::SetNextItemWidth(pluginFieldWidth);
            UI::SetNextWindowSizeConstraints({0,0},{layout.width*.50f,layout.height*.65f});
            const auto pluginPreview=state.sourcePlugins.size()>1?EquipmentText("現在の組み合わせの参照先","Current outfit sources"):
                state.plugin.empty()?EquipmentText("入力欄で絞り込み","Use text filter"):state.plugin.c_str();
            if(UI::BeginCombo(EquipmentText("装備プラグイン###editPlugin","Plugin###editPlugin"),pluginPreview,UI::ImGuiComboFlags_HeightLargest)) {
                if(backRequested)UI::CloseCurrentPopup();
                std::shared_ptr<const std::vector<TryOnPluginChoice>> list;
                {std::scoped_lock lock(randomTryOnMutex);if(randomPluginListSerial==studioOpenSerial.load())list=randomPluginList;else randomPluginListRequested=true;}
                if(!list)UI::TextUnformatted(EquipmentText("取得中…","Loading..."));
                else for(const auto& entry:*list)if(entry.search.find(RandomTryOn::LowerAscii(pluginSearch))!=std::string::npos)
                    if(UI::Selectable(entry.name.c_str(),state.plugin==entry.name)) {
                        {std::scoped_lock lock(randomTryOnMutex);tryOnCustom.plugin=entry.name;}
                        ClothingEditRequest(6);picker=false;allNameSearch=false;
                    }
                UI::EndCombo();
            }
            if(UI::IsItemHovered() && !state.sourcePlugins.empty()) {
                std::string sources;for(const auto& plugin:state.sourcePlugins){if(!sources.empty())sources+='\n';sources+=plugin;}
                UI::SetTooltip("%s",sources.c_str());
            }
            const auto namesLabel=EquipmentText("装備名検索","Equipment name search");
            const float namesWidth=UI::CalcTextSize(namesLabel).x+UI::GetFrameHeight()+UI::GetStyle()->ItemInnerSpacing.x;
            const float right=UI::GetCursorPosX()+UI::GetContentRegionAvail().x;
            if(UI::GetItemRectMax().x+UI::GetStyle()->ItemSpacing.x+namesWidth<=UI::GetWindowPos().x+right)UI::SameLine();
            UI::SetCursorPosX(std::max(UI::GetCursorPosX(),right-namesWidth));
            if(UI::Checkbox(namesLabel,&editorShowNames)){SaveSettingsIfDue(true);}
            FocusClothingAction(pad,ClothingPadControl::apply,focusReady);
            if(UI::Button(state.appearanceOnly?EquipmentText("この見た目を適用","Apply this appearance"):EquipmentText("この組み合わせを着用","Wear this outfit")))ClothingEditRequest(5);
            TrackClothingAction(pad,ClothingPadControl::apply,restoringAction);
            UI::SameLine();FocusClothingAction(pad,ClothingPadControl::reset,focusReady);
            if(UI::Button(EquipmentText("開始状態へ戻す","Reset outfit")))ClothingEditRequest(3);
            TrackClothingAction(pad,ClothingPadControl::reset,restoringAction);
            UI::SameLine(0,UI::GetStyle()->ItemSpacing.x*3);
            FocusClothingAction(pad,ClothingPadControl::sets,focusReady);
            if(UI::Button(EquipmentText("装備セットから選ぶ","Outfit sets"))){picker=!picker || !pickerCategory.empty();pickerCategory.clear();search[0]=0;openedPicker=picker;comparePicker=false;pickerMouseExit.Reset();pad.control=ClothingPadControl::sets;}
            TrackClothingAction(pad,ClothingPadControl::sets,restoringAction);
            UI::SameLine();FocusClothingAction(pad,ClothingPadControl::head,focusReady);
            if(UI::Button("##editHeadIcon",{UI::GetFrameHeight(),UI::GetFrameHeight()})){picker=!picker || pickerCategory!="#head";pickerCategory="#head";search[0]=0;openedPicker=picker;comparePicker=true;pickerMouseExit.Reset();pad.control=ClothingPadControl::head;}
            TrackClothingAction(pad,ClothingPadControl::head,restoringAction);
            DrawClothingScopeIcon(false);if(UI::IsItemHovered())UI::SetTooltip("%s",EquipmentText("頭装備","Headgear"));
            UI::SameLine();FocusClothingAction(pad,ClothingPadControl::accessories,focusReady);
            if(UI::Button("##editAccessoryIcon",{UI::GetFrameHeight(),UI::GetFrameHeight()})){picker=!picker || pickerCategory!="#accessories";pickerCategory="#accessories";search[0]=0;openedPicker=picker;comparePicker=true;pickerMouseExit.Reset();pad.control=ClothingPadControl::accessories;}
            TrackClothingAction(pad,ClothingPadControl::accessories,restoringAction);
            DrawClothingScopeIcon(true);if(UI::IsItemHovered())UI::SetTooltip("%s",EquipmentText("小物","Accessories"));
            const auto sourcesLabel=EquipmentText("同じ装備セット","Same sources");
            const float sourcesRight=UI::GetWindowPos().x+UI::GetCursorPosX()+UI::GetContentRegionAvail().x;
            if(UI::GetItemRectMax().x+UI::GetStyle()->ItemSpacing.x*3+UI::CalcTextSize(sourcesLabel).x+UI::GetStyle()->FramePadding.x*2<=sourcesRight)
                UI::SameLine(0,UI::GetStyle()->ItemSpacing.x*3);
            FocusClothingAction(pad,ClothingPadControl::sources,focusReady);
            if(UI::Button(sourcesLabel)){ClothingEditRequest(9);picker=false;search[0]=0;}
            TrackClothingAction(pad,ClothingPadControl::sources,restoringAction);
            if(UI::IsItemHovered())UI::SetTooltip("%s",EquipmentText("現在の組み合わせの元プラグインと上書き先から候補を表示します。別シリーズも含みます。","Show candidates from the current outfit's defining plugins and winning patches, including other series."));
            const float wigWidth=UI::CalcTextSize(EquipmentText("ウィッグを含める","Include wigs")).x+UI::GetFrameHeight()*2+UI::GetStyle()->ItemSpacing.x*3;
            if(UI::GetItemRectMax().x+wigWidth<=sourcesRight)UI::SameLine(0,UI::GetStyle()->ItemSpacing.x*2);
            bool sourcesChanged=false;RenderClothingWigFilter(backRequested,&sourcesChanged,&pad,focusReady,restoringAction);
            if(sourcesChanged && state.sameSourceCandidates)ClothingEditRequest(9);
            UI::EndDisabled();
            if(editorShowNames) {
                const bool updatingNames=tryOnCustomPending && state.operation==13;
                UI::BeginDisabled(editorHelpShowing || !state.ready || saveBusy || (tryOnCustomPending && !updatingNames) || (command.load()!=0 && !updatingNames));
                UI::SetNextItemWidth(UI::GetContentRegionAvail().x*.60f);
                UI::InputText(EquipmentText("装備を検索###editSearch","Search equipment###editSearch"),search,sizeof(search));
                if(!picker) {
                    UI::SameLine(0,UI::GetStyle()->ItemSpacing.x*2.f);
                    UI::Checkbox(EquipmentText("全プラグイン","All plugins"),&allNameSearch);
                    if(UI::IsItemHovered())UI::SetTooltip("%s",EquipmentText("装備名を横断検索します。複数の語はカンマで区切れます。","Search equipment names across plugins. Separate alternatives with commas."));
                }
                UI::EndDisabled();
            }
            bool panelTriggerHovered=false;
            if(!picker) {
                UI::BeginDisabled(editorHelpShowing || tryOnCustomPending || !state.ready || saveBusy || command.load()!=0);
                const float toolbarRight=UI::GetCursorPosX()+UI::GetContentRegionAvail().x;
                if(UI::Checkbox(EquipmentText("モデル画像","Model images"),&modelGrid)) {
                    SaveSettingsIfDue(true);
                    equipmentPanelPinned=false;panelAccess.Reset();wornHover.Reset();confirmHold.Reset();WorldModelThumbnails::Pause();
                    if(padAccept) {UI::ClearActiveID();pad.Candidates();padAccept=false;shortcutFrame=true;}
                    else pad.Controls();
                }
                UI::SameLine(0,UI::GetStyle()->ItemSpacing.x*3.f);
                if(UI::Checkbox(EquipmentText("オートプレビュー","Hover preview"),&hoverPreview.enabled)) {
                    hoverPreview.Invalidate();if(!hoverPreview.enabled)restoreHover=true;
                }
                const auto panelLabel=EquipmentText("現在装備パネル","Equipment panel");
                const float panelWidth=UI::CalcTextSize(panelLabel).x+UI::GetFrameHeight()*2+UI::GetStyle()->ItemInnerSpacing.x+UI::GetStyle()->ItemSpacing.x;
                if(UI::GetItemRectMax().x+panelWidth+UI::GetStyle()->ItemSpacing.x*3<=UI::GetWindowPos().x+toolbarRight)UI::SameLine(0,UI::GetStyle()->ItemSpacing.x*3.f);
                UI::SetCursorPosX(std::max(UI::GetCursorPosX(),toolbarRight-panelWidth));
                if(UI::Checkbox(panelLabel,&equipmentPanelPinned)){panelOrigin={};if(!equipmentPanelPinned)panelAccess.Reset();}
                panelTriggerHovered=UI::IsItemHovered();
                if(panelTriggerHovered)UI::SetTooltip("%s",EquipmentText("カーソルを留めると開き、そのままパネルへ移動できます。チェックすると表示を固定します。","Hover to open, then move into the panel. Check to keep it open."));
                UI::SameLine();
                if(UI::Button("...##modelDisplaySettings",{UI::GetFrameHeight(),0}))UI::OpenPopup("ClothingModelSettings");
                if(UI::IsItemHovered())UI::SetTooltip("%s",EquipmentText("モデル画像の表示設定","Model image display"));
                UI::EndDisabled();
                RenderClothingModelSettings(backRequested);
                popupNow=UI::IsPopupOpen(nullptr,UI::ImGuiPopupFlags_AnyPopupId);
            }
            const bool globalNames=editorShowNames && allNameSearch && !picker && !ClothingNameQuery(search).Empty();
            const std::string desiredNames=globalNames?search:"";
            const std::string nameDispatchKey=desiredNames.empty()?"":desiredNames+(editorRaceOnly?" [race]":" [all]");
            if(nameSearchDelay.Due(nameDispatchKey,state.nameSearchActive,GetTickCount64()) && ready && !tryOnCustomPending && !command.load()) {
                ClothingEditNameSearch(desiredNames);nameSearchDelay.Sent(nameDispatchKey);
            }
            if(editorShowNames && allNameSearch && !picker && !globalNames)
                UI::TextWrapped("%s",EquipmentText("装備名を入力すると全プラグインから検索します。","Enter an equipment name to search all plugins."));
            if(globalNames && state.nameSearchActive && state.nameSearchMatches>ClothingNameResultLimit)
                UI::TextWrapped(EquipmentText("%zu件中、先頭%zu件を表示。検索語を追加して絞り込めます。","%zu matches; showing up to %zu. Refine the search for other results."),state.nameSearchMatches,ClothingNameResultLimit);
            if(!state.ready)UI::TextUnformatted(EquipmentText("取得中…","Loading..."));
            if(!state.error.empty())UI::TextWrapped("%s",Tr(state.error.c_str()));
            UI::BeginDisabled(tryOnCustomPending || !state.ready || saveBusy || command.load()!=0);
            const float editorScrollbar=std::max(UI::GetStyle()->ScrollbarSize*1.1f,UI::GetFontSize());
            UI::PushStyleVar(UI::ImGuiStyleVar_ScrollbarSize,editorScrollbar);
            UI::BeginChild("EditClothingRows",{0,-UI::GetFrameHeightWithSpacing()*((picker || state.hoverPreview)?2.5f:1.5f)},0,
                modelGrid && !picker?UI::ImGuiWindowFlags_AlwaysVerticalScrollbar:0);
            if(openedPicker){pad.area=ClothingPadArea::photos;UI::SetWindowFocus();}
            if(!picker && !pad.worn && !pad.focusRoot && UI::IsWindowFocused(UI::ImGuiFocusedFlags_ChildWindows))pad.area=ClothingPadArea::candidates;
            if(pad.focusCandidates && ready)UI::SetWindowFocus();
            const auto contentMin=UI::GetWindowPos(),contentSize=UI::GetWindowSize();
            const UI::ImVec2 panelMin{contentMin.x+contentSize.x*.56f,contentMin.y};
            const UI::ImVec2 panelMax{contentMin.x+contentSize.x,contentMin.y+contentSize.y};
            const float wornInset=UI::GetStyle()->ScrollbarSize+UI::GetStyle()->ItemSpacing.x;
            const UI::ImVec2 wornMin{panelMin.x-wornInset,panelMin.y},wornMax{panelMax.x-wornInset,panelMax.y};
            auto candidateRows=ClothingCandidateRows(state.nameSearchActive && !globalNames?state.nameBrowseRows:state.visibleRows,state.history.current.selected,state.compatibleRows,state.rows.size(),editorRaceOnly,state.sameSourceCandidates && !globalNames,editorExcludeOfficial,[&](auto n){return state.rows[n].plugin;},state.wearingSeen);
            const ClothingNameQuery nameQuery(editorShowNames?search:"");
            if(!nameQuery.Empty()) {
                std::vector<bool> inNameScope(state.rows.size());
                const auto& catalogRows=state.nameSearchActive && !globalNames?state.nameBrowseRows:state.visibleRows;
                for(auto n:catalogRows)if(n<inNameScope.size())inNameScope[n]=true;
                std::erase_if(candidateRows,[&](auto n){return !inNameScope[n] || !nameQuery.Matches(state.rows[n].name);});
            }
            SortClothingRows(candidateRows,state.history.slots,sortOrder,[&](auto n)->std::string_view{return state.rows[n].name;});
            const auto pointer=UI::GetIO()->MousePos;
            const bool previewPointer=ClothingPickerPreviewContains(pointer.x,pointer.y,layout.width,layout.height);
            const bool dragging=UI::IsAnyItemActive() && (UI::IsMouseDown(0) || UI::IsMouseDown(1));
            // An already-open overlay owns its own held checkbox/scrollbar.
            // An active item elsewhere still cannot open it while dragging past.
            const bool wornInteraction=!picker && (wornHover.age>=.2f || panelAccess.open || equipmentPanelPinned) && ClothingWornPanelHovered(wornMin,wornMax);
            const bool pointerAvailable=!hoverPreview.padSelection && !previewPointer && (!dragging || wornInteraction) && !popupNow && !pad.popupOpen && !UI::GetIO()->WantTextInput;
            const bool overPanel=!picker && pointerAvailable && ClothingWornPanelHovered(wornMin,wornMax);
            const bool explicitPanel=panelAccess.Update(equipmentPanelPinned,panelTriggerHovered && pointerAvailable,overPanel,
                !picker && !popupNow && !pad.popupOpen && state.ready,UI::GetIO()->DeltaTime);
            // Text-list mode retains its original broad hover region. Model mode
            // uses the named toolbar entry; no narrow scrollbar hot zone remains.
            const bool wornRegion=overPanel && (!modelGrid || panelAccess.open);
            const bool wornMouse=wornHover.Update(wornRegion,UI::GetIO()->DeltaTime);
            const bool showWorn=!picker && (explicitPanel || ((!candidateRows.empty() || !recentSelection.rows.empty()) && (pad.worn || wornMouse)));
            const bool outsideLeft=pointer.x>=0 && pointer.y>=0 && pointer.x<editorMin.x+editorSize.x && pointer.y<layout.height &&
                !(pointer.x>=editorMin.x && pointer.y>=editorMin.y && pointer.y<editorMin.y+editorSize.y);
            mouseRestoreZone=!picker && pointerAvailable && (explicitPanel || wornRegion || outsideLeft);
            mouseRestoreDelay=wornRegion?.2f:.15f;
            wornSelection.Update(showWorn,state.session,state.history.current.selected,recentSelection.rows);
            bool hoveredModel=false;std::vector<Item> gridVisible,gridNearby;
            if(modelGrid)WorldModelThumbnails::Begin(state.session);
            else WorldModelThumbnails::Pause();
            // The overlay owns clicks in this area, including its first frame.
            UI::BeginDisabled(showWorn || wornRegion);
            ClothingPickerBounds pickerBounds{contentMin.x,contentMin.y,contentMin.x+contentSize.x,contentMin.y+contentSize.y};
            const auto confirm=[&](bool input) {
                return confirmHold.Update(input && candidateOrigin && pad.area==ClothingPadArea::candidates && !backRequested,
                    confirmPressed,confirmHeld,pad.row,ClothingConfirmNow());
            };
            if(picker) {
                confirmHold.Reset();
                if(auto chosen=RenderClothingSetPicker(pickerCategory,editorShowNames?search:"",photoCache,layout.width,layout.height,!openedPicker && ready,&state,&pickerBounds)) {
                    const bool partial=chosen->accessories || chosen->slotMask;
                    {std::scoped_lock lock(randomTryOnMutex);if(!partial)tryOnCustom.plugin.clear();tryOnCustom.candidatePreset=*chosen;}
                    ClothingEditRequest(partial?7:6);
                    if(partial){comparePicker=true;pad.area=ClothingPadArea::photos;}
                    else {picker=false;search[0]=0;pad.Candidates();}
                }
            } else if(modelGrid) {
                const bool gridInput=ready && !showWorn && !wornRegion && !popupNow && !pad.popupOpen && !shortcutFrame && !backRequested && !UI::GetIO()->WantTextInput;
                MoveClothingModelGrid(candidateRows,pad,gridInput && !padAccept && !UI::IsAnyItemActive(),sortFrame);
                const auto action=confirm(gridInput);
                if(candidateOrigin)padAccept=action==ClothingConfirmAction::Tap;
                hoverTarget=RenderClothingModelGrid(state,candidateRows,recentSelection,gridVisible,gridNearby,pad,hoverPreview,gridInput,action==ClothingConfirmAction::Tap,action==ClothingConfirmAction::Lock);
            } else {
                const auto confirmAction=confirm(ready && !showWorn && !wornRegion && !popupNow && !pad.popupOpen && !shortcutFrame && !UI::GetIO()->WantTextInput);
                if(candidateOrigin || pad.area==ClothingPadArea::candidates)padAccept=confirmAction==ClothingConfirmAction::Tap;
                auto preferred=pad.row;
                if(std::find(candidateRows.begin(),candidateRows.end(),preferred)==candidateRows.end() && !candidateRows.empty())preferred=candidateRows.front();
                std::size_t mouseModel=state.rows.size(),focusModel=state.rows.size();
                for(auto n:candidateRows) {
                    UI::PushID(static_cast<int>(n));
                    const bool worn=state.history.current.selected[n];
                    const bool locked=ClothingPartLocked(state.locked,state.history.current.selected,n);
                    const auto label=std::string(locked?EquipmentText("[ロック] ","[Locked] "):"")+std::string(worn?EquipmentText("[装着中] ","[Worn] "):"")+"["+TryOnSlotLabel(state.history.slots[n])+"] "+state.rows[n].name+"###editRow";
                    if(worn)UI::PushStyleColor(UI::ImGuiCol_Text,UI::ImVec4{1.f,.8f,.3f,1.f});
                    const bool restoring=pad.focusCandidates && ready && n==preferred;
                    if(restoring)UI::SetKeyboardFocusHere();
                    const bool selected=UI::Selectable(label.c_str(),worn);
                    if(UI::IsItemClicked(0) || UI::IsItemClicked(1))hoverPreview.Input(true,false);
                    if(UI::IsItemFocused() && n==pad.row && hoverPreview.padSelection && confirmAction==ClothingConfirmAction::Lock) {
                        ClothingEditRequest(14,n);recentSelection.Touch(n);pad.row=n;pad.Candidates();hoverPreview.Invalidate();
                    } else if((selected && !hoverPreview.padSelection) || ((restoring || UI::IsItemFocused()) && n==pad.row && padAccept && !shortcutFrame)) {
                        ClothingEditRequest(0,n);recentSelection.Touch(n);
                        if(padAccept){pad.row=n;pad.Candidates();}
                    } else if(worn && ready && !showWorn && !wornRegion && !padAccept && !mousePickerBack && !shortcutFrame &&
                        (UI::IsItemClicked(1) || (UI::IsItemFocused() && candidateLockFrame))) {
                        const bool padLock=UI::IsItemFocused() && !UI::IsItemClicked(1);
                        ClothingEditRequest(12,n);pad.row=n;
                        if(padLock){pad.Candidates();lockFocusRequested=true;}
                    }
                    if(UI::IsItemFocused()) {
                        if(sortFrame)UI::SetScrollHereY(.5f);
                        pad.row=n;
                        // Prevent native navigation from leaving/wrapping at a
                        // visible boundary, while preserving interior movement.
                        if(ready && !showWorn) {
                            for(auto key:{UI::ImGuiKey_GamepadDpadLeft,UI::ImGuiKey_GamepadLStickLeft})UI::SetKeyOwner(key,backOwner,0);
                            if(n==candidateRows.back())for(auto key:{UI::ImGuiKey_GamepadDpadDown,UI::ImGuiKey_GamepadLStickDown})UI::SetKeyOwner(key,backOwner,0);
                            if(n==candidateRows.front())for(auto key:{UI::ImGuiKey_GamepadDpadUp,UI::ImGuiKey_GamepadLStickUp})UI::SetKeyOwner(key,backOwner,0);
                        }
                    }
                    if(pad.focusCandidates && n==pad.row)UI::ImDrawListManager::AddRect(UI::GetWindowDrawList(),UI::GetItemRectMin(),UI::GetItemRectMax(),0xFF30C8FF,0,0,2.f);
                    if(!showWorn) {
                        if(UI::IsItemHovered())mouseModel=n;
                        if(UI::IsItemFocused())focusModel=n;
                    }
                    if(worn)UI::PopStyleColor();
                    UI::PopID();
                }
                const auto modelRow=mouseModel<state.rows.size()?mouseModel:focusModel;
                if(modelRow<state.rows.size()){WorldModel::Request(state.rows[modelRow],state.session);hoveredModel=true;}
                // A dormant pad cursor must not replace the last mouse preview
                // while the pointer is over the character/camera area.
                if(!showWorn && !wornRegion && !shortcutFrame && !sortFrame && (mouseModel<state.rows.size() || (pad.area==ClothingPadArea::candidates && hoverPreview.padSelection)) && modelRow<state.rows.size())hoverTarget=modelRow;
                if(pad.focusCandidates && ready && !padAccept)pad.focusCandidates=false;
                if(candidateRows.empty())UI::TextWrapped("%s",!nameQuery.Empty()?EquipmentText("一致する装備がありません。","No matching equipment."):EquipmentText("プラグイン、または装備セットを選んでください。","Choose a plugin or an outfit set."));
            }
            const auto mouse=UI::GetIO()->MousePos;
            bool pickerPadInput=false;
            if(picker)for(auto key:{UI::ImGuiKey_GamepadFaceDown,UI::ImGuiKey_GamepadDpadLeft,UI::ImGuiKey_GamepadDpadRight,UI::ImGuiKey_GamepadDpadUp,UI::ImGuiKey_GamepadDpadDown,UI::ImGuiKey_GamepadLStickLeft,UI::ImGuiKey_GamepadLStickRight,UI::ImGuiKey_GamepadLStickUp,UI::ImGuiKey_GamepadLStickDown,UI::ImGuiKey_GamepadL1,UI::ImGuiKey_GamepadR1,UI::ImGuiKey_GamepadL2,UI::ImGuiKey_GamepadR2})pickerPadInput|=ClothingPickerPad(key,true);
            const bool previewOrDrag=popupNow || pad.popupOpen || !ready || UI::GetIO()->WantTextInput || ClothingPickerPreviewContains(mouse.x,mouse.y,layout.width,layout.height) ||
                (UI::IsAnyItemActive() && (UI::IsMouseDown(0) || UI::IsMouseDown(1)));
            if(pickerMouseExit.UpdateVertical(picker && comparePicker,openedPicker,pickerBounds,mouse.x,mouse.y,pickerPadInput,previewOrDrag,UI::GetIO()->DeltaTime)) {
                picker=false;UI::ClearActiveID();pad.Controls();pad.focusRoot=false;
            }
            UI::EndDisabled();
            UI::EndChild();UI::EndDisabled();
            if(modelGrid && !picker && hoverPreview.padSelection && pad.area==ClothingPadArea::candidates && !showWorn && !popupNow && !pad.popupOpen)
                UI::ImDrawListManager::AddRect(UI::GetWindowDrawList(),contentMin,{contentMin.x+contentSize.x,contentMin.y+contentSize.y},0xFFFFA040,0,0,2.f);
            const bool gridRunning=modelGrid && !picker && !showWorn && !wornRegion && ready && !popupNow && !pad.popupOpen;
            if(gridRunning)WorldModelThumbnails::Pump(gridVisible,state.session,gridNearby);else WorldModelThumbnails::Pause();
            if(showWorn) {
                hoveredModel=RenderClothingWornPanel(state,wornSelection.rows,wornSelection.historyRows,recentSelection,wornMin,wornMax,pad,ready && !shortcutFrame,padAccept && !shortcutFrame,hoverPreview.padSelection);
                if(hoveredModel)RenderClothingWorldModel(contentMin,{contentMin.x+panelMax.x-panelMin.x,panelMax.y},true);
            } else if(hoveredModel && !picker)RenderClothingWorldModel(panelMin,panelMax);
            if(!hoveredModel && !gridRunning)WorldModel::ClearRequest();
            UI::PopStyleVar();
            UI::BeginDisabled(tryOnCustomPending || saveBusy || command.load()!=0);
            if(picker && UI::Checkbox(EquipmentText("オートプレビュー","Hover preview"),&hoverPreview.enabled)) {
                hoverPreview.Invalidate();if(!hoverPreview.enabled)restoreHover=true;
            }
            if(state.hoverPreview){if(picker)UI::SameLine();UI::TextUnformatted(EquipmentText("仮試着中（クリック／Aで確定）","Temporary preview (click / A to confirm)"));}
            if(pad.focusRoot && focusReady && pad.control==ClothingPadControl::cancel){UI::SetKeyboardFocusHere();pad.focusRoot=false;}
            if(UI::Button(EquipmentText("キャンセルして閉じる","Cancel and close"))) {
                if(ClothingEditActive())ClothingEditRequest(4);else{tryOnCustomVisible=false;clothingEditorInput=false;}
            }
            UI::SameLine(0,UI::GetStyle()->ItemSpacing.x*2.f);
            for(auto order:{ClothingSort::basic,ClothingSort::body,ClothingSort::slot,ClothingSort::name}) {
                if(order!=ClothingSort::basic)UI::SameLine();
                const char* label=order==ClothingSort::basic?EquipmentText("基本","Default order"):order==ClothingSort::body?EquipmentText("部位順","Body order"):order==ClothingSort::slot?EquipmentText("スロット順","Slot order"):EquipmentText("名前順","Name order");
                const bool active=order==sortOrder;
                if(active)UI::PushStyleColor(UI::ImGuiCol_Button,UI::ImVec4{.45f,.34f,.15f,1.f});
                if(UI::Button(label))sortOrder=order;
                if(active)UI::PopStyleColor();
            }
            UI::SameLine();
            const float helpWidth=UI::GetFrameHeight();
            const float footerWidth=helpWidth+UI::CalcTextSize(EquipmentText("元に戻す","Undo")).x+UI::CalcTextSize(EquipmentText("やり直す","Redo")).x+UI::GetStyle()->FramePadding.x*4+UI::GetStyle()->ItemSpacing.x*2;
            UI::SetCursorPosX(std::max(UI::GetCursorPosX(),UI::GetCursorPosX()+UI::GetContentRegionAvail().x-footerWidth));
            UI::PushStyleColor(UI::ImGuiCol_Text,UI::ImVec4{.91f,.78f,.45f,1.f});
            if(UI::Button("?##editorHelp",{helpWidth,0})) {
                editorHelpRequested=true;ready=false;padAccept=false;captureAllowed=false;
                hoverPreview.Invalidate();restoreArea.Reset();
            }
            UI::PopStyleColor();UI::SameLine();
            UI::BeginDisabled(state.history.undo.empty());
            if(UI::Button(EquipmentText("元に戻す","Undo")))ClothingEditRequest(1);
            UI::EndDisabled();UI::SameLine();UI::BeginDisabled(state.history.redo.empty());
            if(UI::Button(EquipmentText("やり直す","Redo")))ClothingEditRequest(2);
            UI::EndDisabled();UI::EndDisabled();
            if(panelOrigin.restoreRoot && ready && !shortcutFrame) {
                UI::SetWindowFocus();UI::SetFocusID(panelOrigin.id,UI::GetCurrentWindow());
                UI::NavRestoreHighlightAfterMove();panelOrigin.restoreRoot=false;
            }
            if(shortcutFrame)UI::PopID();
        }
        UI::End();
        pad.popupOpen=UI::IsPopupOpen(nullptr,UI::ImGuiPopupFlags_AnyPopupId);
        if(lockFocusRequested)pad.focusCandidates=true;
        if(previewToggleFrame) {
            if(pad.area==ClothingPadArea::candidates)pad.focusCandidates=true;
            else if(pad.area==ClothingPadArea::worn)pad.focusWorn=true;
        }

        if(ready && !confirmHold.active && !tryOnCustomPending && !saveBusy && !command.load() && state.error.empty() && !closeFromTitle && titleOpen) {
            if(restoreHover || picker || !hoverPreview.enabled) {
                hoverPreview.Invalidate();restoreArea.Reset();
                if(state.hoverPreview)ClothingEditRequest(11);
                restoreHover=false;
            } else if(!popupNow && !pad.popupOpen && !UI::GetIO()->WantTextInput && !UI::IsAnyItemActive() && !backRequested) {
                if(restoreArea.Update(mouseRestoreZone,UI::GetIO()->DeltaTime,mouseRestoreDelay) && state.hoverPreview) {
                    hoverPreview.Invalidate();ClothingEditRequest(11);
                } else if(auto row=hoverPreview.Update(hoverTarget,UI::GetIO()->DeltaTime,state.revision))ClothingEditRequest(10,*row);
            } else {restoreArea.Reset();hoverPreview.Update({},0,state.revision);}
        }
        if(!titleOpen)closeFromTitle=true;
        if(closeFromTitle && !tryOnCustomPending && !saveBusy && !command.load()) {
            if(ClothingEditActive())ClothingEditRequest(4);
            else {tryOnCustomVisible=false;clothingEditorInput=false;}
            closeFromTitle=false;
        }
    }
}

