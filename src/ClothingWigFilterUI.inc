bool RenderClothingWigFilter(bool backRequested,bool* sourcesChanged=nullptr,ClothingEditorPadState* pad=nullptr,bool focusReady=false,bool restoring=false) {
    if(pad)FocusClothingAction(*pad,ClothingPadControl::wigs,focusReady);
    bool changed=UI::Checkbox(EquipmentText("ウィッグを含める","Include wigs"),&editorIncludeWigs);
    if(pad)TrackClothingAction(*pad,ClothingPadControl::wigs,restoring);
    if(UI::IsItemHovered())UI::SetTooltip("%s",EquipmentText("同じ装備セットの候補と参照元にウィッグを含めます。現在の髪は外しません。","Include wig candidates and source plugins in Same outfit sources. Does not remove your equipped hair."));
    bool sourceChange=changed;
    UI::SameLine();if(pad)FocusClothingAction(*pad,ClothingPadControl::wigOptions,focusReady);
    if(UI::Button("...##wigSlots"))UI::OpenPopup("editorWigSlots");
    if(pad)TrackClothingAction(*pad,ClothingPadControl::wigOptions,restoring);
    if(UI::BeginPopup("editorWigSlots")) {
        if(backRequested)UI::CloseCurrentPopup();
        UI::TextUnformatted(EquipmentText("ウィッグとして扱うスロット","Slots treated as wigs"));
        UI::TextWrapped("%s",EquipmentText("胴（32）を含む装備は除外しません。","Outfits including body slot 32 remain included."));
        for(unsigned n=0;n<32;++n) {
            if(n%4)UI::SameLine();
            bool enabled=(editorWigSlots&(1u<<n))!=0;
            if(UI::Checkbox(std::to_string(n+30).c_str(),&enabled)) {
                if(enabled)editorWigSlots|=1u<<n;else editorWigSlots&=~(1u<<n);changed=true;sourceChange=true;
            }
        }
        if(UI::Button(EquipmentText("初期値（31・41）","Default (31, 41)"))){editorWigSlots=DefaultEditorWigSlots;changed=true;sourceChange=true;}
        UI::Separator();
        if(UI::Checkbox(EquipmentText("種族対応のみ表示","Race-compatible only"),&editorRaceOnly))changed=true;
        if(UI::IsItemHovered())UI::SetTooltip("%s",EquipmentText("OFFにすると非対応と判定された候補も表示します。現在選択中の装備は常に残します。","Turn off to show candidates that fail compatibility checks. Selected equipment always remains listed."));
        if(UI::Checkbox(EquipmentText("本編・DLCを除外","Exclude base game and DLC"),&editorExcludeOfficial)){changed=true;sourceChange=true;}
        if(UI::IsItemHovered())UI::SetTooltip("%s",EquipmentText("「同じ装備セット」の候補だけに適用します。プラグインを直接選んだ場合と、現在選択中の装備には適用しません。","Applies only to Same outfit sources. Direct plugin browsing and selected equipment remain available."));
        UI::EndPopup();
    }
    if(sourcesChanged)*sourcesChanged=sourceChange;
    if(changed)SaveSettingsIfDue(true);
    return changed;
}
