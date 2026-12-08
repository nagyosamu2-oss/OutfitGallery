void RenderClothingModelSettings(bool backRequested) {
    if(!UI::BeginPopup("ClothingModelSettings"))return;
    if(backRequested)UI::CloseCurrentPopup();
    UI::TextUnformatted(EquipmentText("モデル画像の表示設定","Model image display"));
    UI::Separator();
    UI::SetNextItemWidth(UI::GetFontSize()*12.f);
    if(UI::SliderInt(EquipmentText("画像の列数","Image columns"),&editorModelColumns,3,8))SaveSettingsIfDue(true);
    if(UI::IsItemHovered())UI::SetTooltip("%s",EquipmentText("待機ボタンの短押しでも変更できます。写真一覧のサイズとは独立しています。","A short press of the Wait button also cycles sizes. This is independent of gallery photos."));
    const char* preview=editorModelNameLines<0?EquipmentText("なし","None"):editorModelNameLines==0?EquipmentText("無制限","Unlimited"):
        editorModelNameLines==1?EquipmentText("1行","1 line"):EquipmentText("2行","2 lines");
    UI::SetNextItemWidth(UI::GetFontSize()*12.f);
    if(UI::BeginCombo(EquipmentText("装備名の行数","Equipment name lines"),preview)) {
        for(int lines:{0,1,2,-1}) {
            const char* label=lines<0?EquipmentText("なし","None"):lines==0?EquipmentText("無制限","Unlimited"):
                lines==1?EquipmentText("1行","1 line"):EquipmentText("2行","2 lines");
            if(UI::Selectable(label,editorModelNameLines==lines)){editorModelNameLines=lines;SaveSettingsIfDue(true);}
        }
        UI::EndCombo();
    }
    UI::Separator();
    const auto stats=WorldModelThumbnails::Statistics();
    UI::Text(EquipmentText("画像 %zu / スキップ %zu / 直近の待ち %u ms","Images %zu / skipped %zu / last wait %u ms"),stats.ready,stats.skipped,stats.lastMs);
    UI::EndPopup();
}
