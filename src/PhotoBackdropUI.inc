// UI only; changes take effect through the existing game-thread camera tick.
void RenderPhotoBackdropControls() {
    if(!UI::CollapsingHeader(EquipmentText("撮影背景","Studio backdrop"),UI::ImGuiTreeNodeFlags_DefaultOpen))return;
    auto snapshot=photoBackdrop.Read();auto settings=snapshot.settings;bool changed=false;
    const float available=UI::GetContentRegionAvail().x;
    const float colourRowRight=UI::GetCursorScreenPos().x+available;
    const float colourRowWidth=UI::CalcTextSize(EquipmentText("撮影背景を表示","Show backdrop")).x+
        UI::CalcTextSize(EquipmentText("背景の床を表示","Show backdrop floor")).x+
        UI::CalcTextSize(EquipmentText("グレー","Grey")).x+UI::CalcTextSize(EquipmentText("黒","Black")).x+
        UI::CalcTextSize(EquipmentText("ピンク","Pink")).x+UI::CalcTextSize(EquipmentText("白","White")).x+
        UI::GetFrameHeight()*2.f+UI::GetStyle()->FramePadding.x*8.f+UI::GetStyle()->ItemSpacing.x*7.f;
    changed|=UI::Checkbox(EquipmentText("撮影背景を表示","Show backdrop"),&settings.enabled);
    if(UI::IsItemHovered()) {
        UI::BeginTooltip();UI::PushTextWrapPos(UI::GetFontSize()*28.f);
        UI::TextWrapped("%s",EquipmentText("カメラから見て人物の背後へ自動配置します。壁・地面との重なりは位置で調整してください。Galleryを閉じると撤去します。","Positioned behind the subject relative to the camera. Adjust placement to avoid walls/ground. Removed when Gallery closes."));
        UI::PopTextWrapPos();UI::EndTooltip();
    }
    UI::SameLine();changed|=UI::Checkbox(EquipmentText("背景の床を表示","Show backdrop floor"),&settings.floor);
    const auto colourButton=[&](const char* text,PhotoBackdrop::Colour colour) {
        const bool selected=settings.colour==colour;
        if(selected)UI::PushStyleColor(UI::ImGuiCol_Button,{.55f,.43f,.19f,1.f});
        if(UI::Button(text)&&!selected){settings.colour=colour;changed=true;}
        if(selected)UI::PopStyleColor();
    };
    if(available>=colourRowWidth)UI::SameLine(0,UI::GetStyle()->ItemSpacing.x*2.f);
    colourButton(EquipmentText("グレー","Grey"),PhotoBackdrop::Colour::Grey);UI::SameLine();
    colourButton(EquipmentText("黒","Black"),PhotoBackdrop::Colour::Black);UI::SameLine();
    colourButton(EquipmentText("白","White"),PhotoBackdrop::Colour::White);UI::SameLine();
    colourButton(EquipmentText("ピンク","Pink"),PhotoBackdrop::Colour::Pink);
    const char* effectsLabel=EquipmentText("撮影エフェクト","Photo effects");
    const float effectsWidth=UI::CalcTextSize(effectsLabel).x+UI::GetStyle()->FramePadding.x*2.f;
    if(UI::GetItemRectMax().x+UI::GetStyle()->ItemSpacing.x*2.f+effectsWidth<=colourRowRight)
        UI::SameLine(0,UI::GetStyle()->ItemSpacing.x*2.f);
    UI::SetCursorPosX(UI::GetCursorPosX()+std::max(0.f,UI::GetContentRegionAvail().x-effectsWidth));
    if(UI::Button(effectsLabel)) {showPhotoEffects=true;focusPhotoEffects=true;}
    UI::PushItemWidth(UI::GetContentRegionAvail().x*.60f);
    changed|=UI::SliderFloat(EquipmentText("背景の大きさ","Backdrop size"),&settings.size,.5f,2.f,"%.2f");
    changed|=UI::SliderFloat(EquipmentText("背後の距離（m）","Distance behind (m)"),&settings.depth,.5f,4.f,"%.2f");
    changed|=UI::SliderFloat(EquipmentText("背景の左右（m）","Backdrop horizontal (m)"),&settings.horizontal,-2.f,2.f,"%.2f");
    changed|=UI::SliderFloat(EquipmentText("床の高さ（m）","Floor height (m)"),&settings.height,-1.f,1.f,"%.2f");
    UI::PopItemWidth();
    if(UI::Button(EquipmentText("背景位置をリセット","Reset backdrop placement"))){const bool enabled=settings.enabled;const auto colour=settings.colour;settings={};settings.enabled=enabled;settings.colour=colour;changed=true;}
    if(snapshot.status!=PhotoBackdrop::Status::Off && snapshot.status!=PhotoBackdrop::Status::Updated)
        UI::TextWrapped("%s",snapshot.status==PhotoBackdrop::Status::ModelUnavailable?EquipmentText("背景モデルを読み込めません。NIFとテクスチャを含む試験版全体を導入してください。","Backdrop model unavailable. Install the full trial including its mesh and textures."):
            EquipmentText("対象やセルが変わったため背景を停止しました。再度ONにしてください。","Backdrop stopped after a target or scene change. Enable it again to retry."));
    if(changed)photoBackdrop.Publish(snapshot.revision,settings);
}
