#include "BackdropPresetUI.inc"
// UI only; changes take effect through the existing game-thread camera tick.
void RenderBackdropLightToggle(){
    auto snapshot=photoBackdrop.Read();auto settings=snapshot.settings;
    if(UI::Checkbox(EquipmentText("背景ライト","Backdrop light"),&settings.light.enabled))
        photoBackdrop.Publish(snapshot.revision,settings);
}
void RenderPhotoBackdropControls() {
    if(!UI::CollapsingHeader(EquipmentText("撮影背景","Studio backdrop"),UI::ImGuiTreeNodeFlags_DefaultOpen))return;
    auto snapshot=photoBackdrop.Read();auto settings=snapshot.settings;bool changed=false;
    const float available=UI::GetContentRegionAvail().x;
    const float colourRowRight=UI::GetCursorScreenPos().x+available;
    const char* effectsLabel=EquipmentText("撮影エフェクト","Photo effects");
    const float effectsWidth=UI::CalcTextSize(effectsLabel).x+UI::GetStyle()->FramePadding.x*2.f;
    const auto rowWidth=[&](const char* floorLabel,const char* customLabel){return
        UI::CalcTextSize(EquipmentText("撮影背景を表示","Show backdrop")).x+
        UI::CalcTextSize(floorLabel).x+
        UI::CalcTextSize(EquipmentText("グレー","Grey")).x+UI::CalcTextSize(EquipmentText("黒","Black")).x+
        UI::CalcTextSize(EquipmentText("ピンク","Pink")).x+UI::CalcTextSize(EquipmentText("白","White")).x+
        UI::CalcTextSize(EquipmentText("石壁","Stone wall")).x+
        UI::CalcTextSize(customLabel).x+
        UI::GetFrameHeight()*3.f+UI::GetStyle()->FramePadding.x*12.f+UI::GetStyle()->ItemSpacing.x*10.f;};
    const bool compact=available<rowWidth(EquipmentText("背景の床を表示","Show backdrop floor"),EquipmentText("カスタム","Custom colour"))+effectsWidth+UI::GetStyle()->ItemSpacing.x*2.f;
    const char* floorLabel=compact?EquipmentText("背景の床を表示","Show floor"):EquipmentText("背景の床を表示","Show backdrop floor");
    const char* customLabel=compact?EquipmentText("カスタム","Custom"):EquipmentText("カスタム","Custom colour");
    if(compact)UI::PushStyleVar(UI::ImGuiStyleVar_ItemSpacing,{UI::GetStyle()->ItemSpacing.x*.75f,UI::GetStyle()->ItemSpacing.y});
    const float colourRowWidth=rowWidth(floorLabel,customLabel);
    changed|=UI::Checkbox(EquipmentText("撮影背景を表示","Show backdrop"),&settings.enabled);
    if(UI::IsItemHovered()) {
        UI::BeginTooltip();UI::PushTextWrapPos(UI::GetFontSize()*28.f);
        UI::TextWrapped("%s",EquipmentText("カメラから見て人物の背後へ自動配置します。壁・地面との重なりは位置で調整してください。Galleryを閉じると撤去します。","Positioned behind the subject relative to the camera. Adjust placement to avoid walls/ground. Removed when Gallery closes."));
        UI::PopTextWrapPos();UI::EndTooltip();
    }
    UI::SameLine();changed|=UI::Checkbox(floorLabel,&settings.floor);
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
    UI::SameLine();colourButton(EquipmentText("石壁","Stone wall"),PhotoBackdrop::Colour::StoneWall);
    if(UI::IsItemHovered()) {
        UI::BeginTooltip();UI::PushTextWrapPos(UI::GetFontSize()*28.f);
        UI::TextWrapped("%s",EquipmentText("ホワイトランの城壁を使用します。導入済みのモデル・テクスチャ置換も反映されます。","Uses the Whiterun city wall. Installed mesh and texture replacers also apply."));
        UI::PopTextWrapPos();UI::EndTooltip();
    }
    UI::SameLine();colourButton(customLabel,PhotoBackdrop::Colour::Custom);
    UI::SameLine();
    float rgb[]{settings.customColour[0],settings.customColour[1],settings.customColour[2]};
    if(UI::ColorEdit3("##backdropCustomColour",rgb,UI::ImGuiColorEditFlags_NoInputs)){
        settings.customColour={rgb[0],rgb[1],rgb[2]};settings.colour=PhotoBackdrop::Colour::Custom;changed=true;
    }
    if(UI::GetItemRectMax().x+UI::GetStyle()->ItemSpacing.x*2.f+effectsWidth<=colourRowRight)
        UI::SameLine(0,UI::GetStyle()->ItemSpacing.x*2.f);
    UI::SetCursorPosX(UI::GetCursorPosX()+std::max(0.f,UI::GetContentRegionAvail().x-effectsWidth));
    if(UI::Button(effectsLabel)) {showPhotoEffects=true;focusPhotoEffects=true;}
    if(compact)UI::PopStyleVar();
    UI::PushItemWidth(UI::GetContentRegionAvail().x*.60f);
    changed|=UI::SliderFloat(EquipmentText("背景の大きさ","Backdrop size"),&settings.size,.5f,2.f,"%.2f");
    changed|=UI::SliderFloat(EquipmentText("背後の距離（m）","Distance behind (m)"),&settings.depth,.5f,4.f,"%.2f");
    changed|=UI::SliderFloat(EquipmentText("背景の左右（m）","Backdrop horizontal (m)"),&settings.horizontal,-2.f,2.f,"%.2f");
    changed|=UI::SliderFloat(EquipmentText("床の高さ（m）","Floor height (m)"),&settings.height,-1.f,1.f,"%.2f");
    UI::PopItemWidth();
    if(UI::Button(EquipmentText("背景位置をリセット","Reset backdrop placement"))){PhotoBackdrop::ResetPlacement(settings);changed=true;}
    auto backdropPreset=ScenePresets::CaptureBackdrop(settings);
    if(RenderScenePresetRow(backdropPresets,ScenePresets::BackdropFile,"backdropPreset",backdropPreset)){ScenePresets::Apply(settings,backdropPreset);changed=true;}
    if(snapshot.status!=PhotoBackdrop::Status::Off && snapshot.status!=PhotoBackdrop::Status::Updated)
        UI::TextWrapped("%s",snapshot.status==PhotoBackdrop::Status::LightUnavailable?EquipmentText("背景ライトを作成できませんでした。再度ONにしてください。","Backdrop light unavailable. Enable it again to retry."):
            snapshot.status==PhotoBackdrop::Status::ModelUnavailable?EquipmentText("背景モデルを読み込めません。NIFとテクスチャを含む試験版全体を導入してください。","Backdrop model unavailable. Install the full trial including its mesh and textures."):
            EquipmentText("対象やセルが変わったため背景を停止しました。再度ONにしてください。","Backdrop stopped after a target or scene change. Enable it again to retry."));
    if(changed)photoBackdrop.Publish(snapshot.revision,settings);
}
void RenderBackdropLightWindow(){
    if(!showPhotoLighting||!active)return;
    auto snapshot=photoBackdrop.Read();auto settings=snapshot.settings;
    if(!settings.light.enabled)return;
    const auto display=UI::GetIO()->DisplaySize;
    const float width=std::min(std::max(UI::GetFontSize()*18.f,ScenePresetRowWidth(EquipmentText("初期値に戻す","Reset backdrop light"),6)),display.x*.8f);
    UI::SetNextWindowPos({std::max(0.f,std::min(display.x*.25f,display.x-width)),display.y*.33f},UI::ImGuiCond_FirstUseEver);
    UI::SetNextWindowSizeConstraints({width,0},{std::max(width,display.x*.8f),display.y*.9f});
    UI::PushStyleColor(UI::ImGuiCol_WindowBg,{.035f,.04f,.05f,1.f});UI::SetNextWindowBgAlpha(.90f);
    bool open=true,changed=false;
    if(UI::Begin(EquipmentText("背景ライト###ogBackdropLight","Backdrop light###ogBackdropLight"),&open,
        UI::ImGuiWindowFlags_AlwaysAutoResize|UI::ImGuiWindowFlags_NoCollapse|UI::ImGuiWindowFlags_NoNavInputs)){
        UI::BeginDisabled(saveBusy);
        UI::BeginGroup();
        const auto slider=[&](const char* label,float& value,float lo,float hi,const char* format){
            UI::SetNextItemWidth(UI::GetFontSize()*10.f);return UI::SliderFloat(label,&value,lo,hi,format);
        };
        changed|=slider(EquipmentText("強さ","Backdrop light strength"),settings.light.strength,0.f,PhotoBackdrop::MaxLightStrength,"%.2f");
        changed|=slider(EquipmentText("広がり","Backdrop light spread"),settings.light.range,.45f,3.f,"%.2f m");
        changed|=slider(EquipmentText("左右","Backdrop light horizontal"),settings.light.horizontal,-2.f,2.f,"%+.2f m");
        changed|=slider(EquipmentText("高さ","Backdrop light height"),settings.light.height,0.f,3.f,"%.2f m");
        UI::EndGroup();UI::SameLine(0,UI::GetStyle()->ItemSpacing.x*2.f);
        const char* colours[]{EquipmentText("白","White light"),EquipmentText("暖色","Warm light"),EquipmentText("青","Blue light"),EquipmentText("カスタム","Custom")};
        float colourWidth=0;for(auto* label:colours)colourWidth=std::max(colourWidth,UI::CalcTextSize(label).x);
        colourWidth+=UI::GetStyle()->FramePadding.x*2.f;
        UI::BeginGroup();
        UI::PushStyleVar(UI::ImGuiStyleVar_ButtonTextAlign,{.5f,.5f});
        for(unsigned i=0;i<4;++i){
            const auto colour=static_cast<PhotoBackdrop::LightColour>(i);const bool selected=settings.light.colour==colour;
            if(selected)UI::PushStyleColor(UI::ImGuiCol_Button,{.55f,.43f,.19f,1.f});
            if(UI::Button(colours[i],{colourWidth,UI::GetFrameHeight()})){
                PhotoBackdrop::SelectLightColour(settings.light,colour);changed=true;
                if(colour==PhotoBackdrop::LightColour::Custom)UI::OpenPopup("##backdropLightColourPicker");
            }
            if(selected)UI::PopStyleColor();
        }
        UI::PopStyleVar();
        if(UI::BeginPopup("##backdropLightColourPicker")){
            UI::SetNextItemWidth(UI::GetFontSize()*14.f);
            float rgb[]{settings.light.customTint[0],settings.light.customTint[1],settings.light.customTint[2]};
            if(UI::ColorPicker3("##backdropLightTint",rgb)){
                settings.light.customTint={rgb[0],rgb[1],rgb[2]};settings.light.colour=PhotoBackdrop::LightColour::Custom;changed=true;
            }
            UI::EndPopup();
        }
        UI::EndGroup();
        if(UI::Button(EquipmentText("初期値に戻す","Reset backdrop light"))){PhotoBackdrop::ResetLight(settings.light);changed=true;}
        changed|=RenderScenePresetRow(backdropLightPresets,ScenePresets::LightFile,"backdropLightPreset",settings.light);
        UI::EndDisabled();
    }
    UI::End();UI::PopStyleColor();
    if(!open){settings.light.enabled=false;changed=true;}
    if(changed)photoBackdrop.Publish(snapshot.revision,settings);
}
