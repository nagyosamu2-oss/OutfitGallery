// UI thread only. Engine objects never enter these controls.
void RenderPhotoLightingButton(float side) {
    const bool opened=showPhotoLighting;
    if(opened)UI::PushStyleColor(UI::ImGuiCol_Button,{.55f,.43f,.19f,1.f});
    if(UI::Button("##photoLighting",{side,side})) {
        showPhotoLighting=!opened;
        if(!opened){showPosePresets=false;photoLighting.EnableLighting();}
    }
    if(opened)UI::PopStyleColor();
    const auto a=UI::GetItemRectMin();auto* draw=UI::GetWindowDrawList();
    const auto color=UI::GetColorU32(UI::ImGuiCol_Text);const float stroke=std::max(1.f,side*.05f);
    UI::ImDrawListManager::AddCircle(draw,{a.x+side*.5f,a.y+side*.40f},side*.22f,color,20,stroke);
    for(float y:{.65f,.75f})UI::ImDrawListManager::AddLine(draw,{a.x+side*.38f,a.y+side*y},{a.x+side*.62f,a.y+side*y},color,stroke);
    if(UI::IsItemHovered())UI::SetTooltip("%s",Tr("Photo lighting"));
}
void RenderPhotoLightingPanel() {
    auto snapshot=photoLighting.Read();auto settings=snapshot.settings;bool changed=false;
    UI::BeginDisabled(saveBusy);
    const auto heading=UI::GetCursorScreenPos();
    const float headingWidth=UI::GetContentRegionAvail().x,headingHeight=UI::GetFrameHeight();
    UI::ImDrawListManager::AddRectFilled(UI::GetWindowDrawList(),heading,
        {heading.x+headingWidth,heading.y+headingHeight},UI::GetColorU32(UI::ImGuiCol_Header),0,0);
    UI::BeginGroup();
    UI::AlignTextToFramePadding();UI::TextUnformatted(Tr("Photo lighting"));
    UI::SetCursorScreenPos({heading.x+std::max(0.f,headingWidth-headingHeight),heading.y});
    const bool closeHeading=UI::Button("X##closePhotoLightingTitle",{headingHeight,headingHeight});
    if(UI::IsItemHovered())UI::SetTooltip("%s",Tr("Close lighting panel"));
    UI::EndGroup();
    if(closeHeading){showPhotoLighting=false;UI::EndDisabled();return;}
    changed|=UI::Checkbox(Label("Lighting enabled"),&settings.enabled);
    const float checkGap=UI::GetStyle()->ItemSpacing.x*3.f;
    UI::SameLine(0,checkGap);changed|=UI::Checkbox(Label("Main light"),&settings.mainEnabled);
    UI::SameLine(0,checkGap);changed|=UI::Checkbox(Label("Face light"),&settings.faceEnabled);
    UI::SameLine(0,checkGap);RenderBackdropLightToggle();
    PhotoLighting::Layout::FaceLabels faceLabels;
    faceLabels.launcher=Tr("Face light settings");faceLabels.title=Tr("Face light (no shadows)");
    faceLabels.color=Tr("Face light colour");faceLabels.custom=Tr("Custom colour");
    faceLabels.strength=Tr("Face light strength");faceLabels.range=Tr("Face light range");faceLabels.height=Tr("Face light height");
    faceLabels.presets={Tr("White light"),Tr("Warm light"),Tr("Cool light"),Tr("Candle light")};
    if(snapshot.status!=PhotoLighting::Status::Updated && snapshot.status!=PhotoLighting::Status::Off)
        UI::TextWrapped("%s",Tr("Light stopped: target or scene unavailable. Enable it again to retry."));
    UI::Separator();
    const float faceDividerY=UI::GetItemRectMin().y;
    const float side=UI::GetFrameHeight();
    auto* draw=UI::GetWindowDrawList();const auto color=UI::GetColorU32(UI::ImGuiCol_Text);
    PhotoLighting::Layout::Labels labels;
    labels.subject=Tr("Subject");labels.lightSelection=Tr("Light selection");labels.cameraSide=Tr("Camera side");
    labels.presets={Tr("Studio white"),Tr("Studio warm"),Tr("Studio blue"),Tr("Candle light")};
    labels.directions={Tr("Back light"),Tr("Back right light"),Tr("Right light"),Tr("Front right light"),Tr("Front light"),Tr("Front left light"),Tr("Left light"),Tr("Back left light")};
    changed|=PhotoLighting::Layout::DrawPlacementAndColors(settings,labels,[&](float width) {
        bool edited=false;
        const float labelWidth=std::max(UI::CalcTextSize(Tr("Light strength")).x,UI::CalcTextSize(Tr("Light colour")).x);
        UI::PushItemWidth(std::max(side*2.f,width-labelWidth-UI::GetStyle()->ItemInnerSpacing.x));
        UI::Spacing();
        edited|=UI::SliderFloat(Label("Light strength"),&settings.strength,0,PhotoLighting::kMaxStrength,"%.2f");
        float rgb[]{settings.tint.red,settings.tint.green,settings.tint.blue};
        if(UI::ColorEdit3(Label("Light colour"),rgb)) {settings.tint={rgb[0],rgb[1],rgb[2]};edited=true;}
        UI::PopItemWidth();return edited;
    },faceLabels,faceDividerY);
    UI::TextWrapped("%s",Tr("The ring is fixed to the camera direction when the main light is first enabled."));
    if(UI::CollapsingHeader(Label("Fine position"),UI::ImGuiTreeNodeFlags_DefaultOpen)) {
        const float available=UI::GetContentRegionAvail().x;
        const float gap=UI::GetStyle()->ItemSpacing.x*2.f;
        const bool columns=available>=side*11.f;
        const float padSide=std::min(available,side*6.f);
        UI::BeginGroup();
        const auto pad=UI::GetCursorScreenPos();
        UI::InvisibleButton("##lightPositionPad",{padSide,padSide});
        UI::SetItemKeyOwner(UI::ImGuiKey_MouseWheelY,0);
        const float ppm=PhotoLighting::PadPixelsPerMetre(padSide,padSide);
        if(UI::IsItemActive() || UI::IsItemHovered()) {
            const auto* io=UI::GetIO();const bool dragging=UI::IsItemActive() && UI::IsMouseDragging(0);
            const float wheel=UI::IsItemHovered()?io->MouseWheel:0.f;
            if(dragging || wheel!=0.f) {settings.fine=PhotoLighting::MoveOnPad(settings.fine,dragging?io->MouseDelta.x:0.f,dragging?io->MouseDelta.y:0.f,wheel,ppm);changed=true;}
        }
        UI::ImDrawListManager::AddRect(draw,pad,{pad.x+padSide,pad.y+padSide},color,0,0,1.f);
        const UI::ImVec2 mid{pad.x+padSide*.5f,pad.y+padSide*.5f};
        UI::ImDrawListManager::AddLine(draw,{mid.x,pad.y},{mid.x,pad.y+padSide},color,1.f);
        UI::ImDrawListManager::AddLine(draw,{pad.x,mid.y},{pad.x+padSide,mid.y},color,1.f);
        UI::ImDrawListManager::AddCircleFilled(draw,{mid.x+settings.fine.horizontal*ppm,mid.y-settings.fine.vertical*ppm},5.f,color,16);
        UI::EndGroup();
        if(columns)UI::SameLine(0,gap);
        UI::BeginGroup();
        const float width=columns?available-padSide-gap:available;
        const float labelWidth=std::max({UI::CalcTextSize(Tr("Horizontal (m)")).x,UI::CalcTextSize(Tr("Vertical (m)")).x,UI::CalcTextSize(Tr("Depth (m)")).x});
        UI::PushItemWidth(std::max(side*2.f,width-labelWidth-UI::GetStyle()->ItemInnerSpacing.x));
        changed|=UI::SliderFloat(Label("Horizontal (m)"),&settings.fine.horizontal,-1,1,"%.2f");
        changed|=UI::SliderFloat(Label("Vertical (m)"),&settings.fine.vertical,-1,1,"%.2f");
        changed|=UI::SliderFloat(Label("Depth (m)"),&settings.fine.depth,-1,1,"%.2f");
        if(UI::Button(Label("Reset light position"))) {settings.fine={};changed=true;}
        UI::PopItemWidth();
        UI::TextWrapped("%s",Tr("Drag the pad to move the light. Mouse wheel adjusts depth."));
        UI::EndGroup();
    }
    RenderPhotoBackdropControls();
    UI::TextWrapped("%s",Tr("Lighting controls use the mouse."));
    if(UI::Button(Label("Close lighting panel")))showPhotoLighting=false;
    UI::EndDisabled();
    if(changed)photoLighting.Publish(snapshot.revision,settings);
}
