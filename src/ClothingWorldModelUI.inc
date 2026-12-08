void RenderClothingWorldModel(UI::ImVec2 minimum,UI::ImVec2 maximum,bool left=false) {
    auto* view=WorldModel::View();
    if(!view)return;
    const auto saved=UI::GetCursorScreenPos();
    const float inset=UI::GetStyle()->ScrollbarSize+UI::GetStyle()->ItemSpacing.x;
    const float width=std::min((maximum.x-minimum.x)*.82f,std::max(1.f,maximum.x-minimum.x-inset));
    const float height=std::min(maximum.y-minimum.y,width);
    UI::SetCursorScreenPos({left?minimum.x+inset:maximum.x-inset-width,minimum.y+(maximum.y-minimum.y-height)*.5f});
    UI::PushStyleColor(UI::ImGuiCol_ChildBg,UI::ImVec4{.025f,.025f,.025f,1.f});
    UI::BeginChild("ClothingWorldModel",{width,height},UI::ImGuiChildFlags_AlwaysUseWindowPadding,UI::ImGuiWindowFlags_NoBackground|UI::ImGuiWindowFlags_NoNavInputs|UI::ImGuiWindowFlags_NoInputs);
    const auto frameMin=UI::GetWindowPos(),frameSize=UI::GetWindowSize();
    const UI::ImVec2 frameMax{frameMin.x+frameSize.x,frameMin.y+frameSize.y};
    // Native child decorations can be merged into the parent draw list.
    // Keep the opaque background, image and border together in this overlay.
    UI::PushClipRect(frameMin,frameMax,false);
    UI::ImDrawListManager::AddRectFilled(UI::GetWindowDrawList(),frameMin,frameMax,UI::GetColorU32(UI::ImGuiCol_ChildBg)|0xFF000000u,0,0);
    UI::PopClipRect();
    {
        const auto available=UI::GetContentRegionAvail();
        const float aspect=WorldModel::Aspect();
        const float w=std::min(available.x,available.y*aspect),h=w/aspect;
        UI::SetCursorPosX(UI::GetCursorPosX()+std::max(0.f,(available.x-w)*.5f));
        UI::SetCursorPosY(UI::GetCursorPosY()+std::max(0.f,(available.y-h)*.5f));
        UI::Image(view,{w,h});
    }
    UI::PushClipRect(frameMin,frameMax,false);
    UI::ImDrawListManager::AddRect(UI::GetWindowDrawList(),{frameMin.x+1,frameMin.y+1},{frameMax.x-1,frameMax.y-1},UI::GetColorU32(UI::ImGuiCol_Border)|0xFF000000u,0,0,1.f);
    UI::PopClipRect();
    UI::EndChild();UI::PopStyleColor();UI::SetCursorScreenPos(saved);
}
