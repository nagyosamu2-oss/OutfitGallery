// The footer owns the question-mark button; keep the centered help content here.
bool RenderClothingEditorHelp(float screenWidth,float screenHeight,bool backRequested,bool requested) {
    const auto name=EquipmentText("着替え編集の使い方###clothingEditorHelp","Outfit editor help###clothingEditorHelp");
    if(requested)UI::OpenPopup(name);
    const bool showing=UI::IsPopupOpen(name);
    if(showing) {
        const float width=std::min(screenWidth*.86f,std::max(UiPx(480.f),UI::GetFontSize()*30.f));
        UI::SetNextWindowPos({screenWidth*.5f,screenHeight*.5f},UI::ImGuiCond_Always,{.5f,.5f});
        UI::SetNextWindowSizeConstraints({width,0},{width,screenHeight*.84f});
    }
    bool open=true;
    if(UI::BeginPopupModal(name,&open,UI::ImGuiWindowFlags_AlwaysAutoResize|UI::ImGuiWindowFlags_NoSavedSettings|UI::ImGuiWindowFlags_NoCollapse|UI::ImGuiWindowFlags_NoMove)) {
        UI::TextUnformatted(EquipmentText("操作","Controls"));UI::Separator();
        UI::TextWrapped("%s",EquipmentText("左クリック：決定","Left click: confirm"));
        UI::TextWrapped("%s",EquipmentText("右クリック：装備一覧ではロック切替／画像一覧では戻る","Right click: toggle lock in the equipment list / back in photos"));
        UI::Spacing();UI::TextUnformatted(EquipmentText("ゲームパッド","Gamepad"));
        UI::TextWrapped("%s",EquipmentText("A：決定　B：戻る／キャンセル","A: confirm   B: back / cancel"));
        UI::TextWrapped("%s",EquipmentText("文字の装備一覧で左：ロック切替","Left in the text equipment list: toggle lock"));
        UI::TextWrapped("%s",EquipmentText("L1：上部操作　R1：現在装備パネル　画像一覧ではL1/R1：タブ移動","L1: upper controls   R1: equipment panel   L1/R1 in photos: tabs"));
        UI::TextWrapped("%s",EquipmentText("L2/R2：頭装備／小物の画像一覧","L2/R2: headgear / accessory photos"));
        UI::TextWrapped("%s",EquipmentText("R3：オートプレビュー切替","R3: toggle hover preview"));
        UI::TextWrapped("%s",EquipmentText("Start：装備一覧の並び順","Start: equipment sort order"));
        UI::TextWrapped("%s",EquipmentText("待機：モデル画像／写真のサイズ（それぞれ独立）","View / Back: model image / photo size (saved separately)"));
        UI::TextWrapped("%s",EquipmentText("装備一覧ではAを0.6秒長押しでロック切替。R1で現在装備パネルを開閉します。Bでも閉じられ、閉じる時は表示チェックも外れます。","Equipment lists: hold A for 0.6 seconds to toggle lock. R1 opens or closes the equipment panel. B also closes it; closing clears the panel checkbox."));
        UI::TextWrapped("%s",EquipmentText("「…」でモデル画像の列数と装備名の行数を設定できます。","Use ... for model image columns and equipment name lines."));
        UI::TextWrapped("%s",EquipmentText("モデル画像：一覧の枠を選んでAで入ります。A短押しで試着、0.6秒長押しでロック切替（未装着なら装着してロック）。キャンセルで上部操作へ戻ります。","Model images: select the list frame and press A to enter. Tap A to try on; hold A for 0.6 seconds to toggle lock (unworn items equip and lock). Cancel returns to the controls."));
        UI::Spacing();UI::TextUnformatted(EquipmentText("機能","Features"));UI::Separator();
        UI::TextWrapped("%s",EquipmentText("オートプレビュー：カーソルを約0.3秒留めると仮試着。クリック／Aで確定。","Hover preview: pause on a part for about 0.3s to try it on. Click / A confirms."));
        UI::TextWrapped("%s",EquipmentText("装備のロック：同スロットでの上書きを防止。右欄のOFFでは解除できます。","Equipment lock: prevents replacement in the same slots. Unchecking in the right panel still removes it."));
        UI::Spacing();UI::TextUnformatted(EquipmentText("現在装備・履歴","Current equipment / history"));UI::Separator();
        UI::TextWrapped("%s",EquipmentText("「現在装備パネル」にカーソルを留めると表示し、チェックすると固定します。文字一覧は右側からも開けます。","Hover over Equipment panel to open it; check to keep it open. Text lists also open from the right side."));
        UI::TextWrapped("%s",EquipmentText("選んだ装備が履歴に残ります。並びは開き直すと更新されます。","Previously chosen parts stay in history. Reopen the panel to refresh its order."));
        UI::Spacing();
        if(UI::Button(EquipmentText("閉じる##editorHelpClose","Close##editorHelpClose")) || backRequested)UI::CloseCurrentPopup();
        UI::SetItemDefaultFocus();
        UI::EndPopup();
    }
    return showing;
}
