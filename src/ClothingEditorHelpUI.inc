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
        UI::TextWrapped("%s",EquipmentText("装備一覧で左：ロック切替","Left in the equipment list: toggle lock"));
        UI::TextWrapped("%s",EquipmentText("L/R：上部操作・画像タブの移動","L/R: upper controls / photo tabs"));
        UI::TextWrapped("%s",EquipmentText("L2/R2：頭装備／小物の画像一覧","L2/R2: headgear / accessory photos"));
        UI::TextWrapped("%s",EquipmentText("R3：オートプレビュー切替","R3: toggle hover preview"));
        UI::TextWrapped("%s",EquipmentText("Start：装備一覧の並び順","Start: equipment sort order"));
        UI::TextWrapped("%s",EquipmentText("待機：画像一覧のサムネイルサイズ","View / Back: thumbnail size in photos"));
        UI::Spacing();UI::TextUnformatted(EquipmentText("機能","Features"));UI::Separator();
        UI::TextWrapped("%s",EquipmentText("オートプレビュー：カーソルを約0.3秒留めると仮試着。クリック／Aで確定。","Hover preview: pause on a part for about 0.3s to try it on. Click / A confirms."));
        UI::TextWrapped("%s",EquipmentText("装備のロック：同スロットでの上書きを防止。右欄のOFFでは解除できます。","Equipment lock: prevents replacement in the same slots. Unchecking in the right panel still removes it."));
        UI::Spacing();UI::TextUnformatted(EquipmentText("現在装備・履歴","Current equipment / history"));UI::Separator();
        UI::TextWrapped("%s",EquipmentText("装備欄の右側にカーソルを留めると表示。チェックで装着／解除できます。","Pause on the right side of the equipment list to open it. Check / uncheck to equip or remove."));
        UI::TextWrapped("%s",EquipmentText("選んだ装備が履歴に残ります。並びは開き直すと更新されます。","Previously chosen parts stay in history. Reopen the panel to refresh its order."));
        UI::Spacing();
        if(UI::Button(EquipmentText("閉じる##editorHelpClose","Close##editorHelpClose")) || backRequested)UI::CloseCurrentPopup();
        UI::SetItemDefaultFocus();
        UI::EndPopup();
    }
    return showing;
}
