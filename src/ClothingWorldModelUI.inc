void RenderClothingWorldModel(UI::ImVec2 minimum,UI::ImVec2 maximum,bool left=false) {
    auto* view=WorldModel::View();
    if(!view)return;
    const auto saved=UI::GetCursorScreenPos();
    const float inset=UI::GetStyle()->ScrollbarSize+UI::GetStyle()->ItemSpacing.x;
    const float width=std::min((maximum.x-minimum.x)*.82f,std::max(1.f,maximum.x-minimum.x-inset));
    const float height=std::min(maximum.y-minimum.y,width);
    UI::SetCursorScreenPos({left?minimum.x+inset:maximum.x-inset-width,minimum.y+(maximum.y-minimum.y-height)*.5f});
    UI::PushStyleColor(UI::ImGuiCol_ChildBg,UI::ImVec4{.025f,.025f,.025f,1.f});
    UI::BeginChild("ClothingWorldModel",{width,height},1,UI::ImGuiWindowFlags_NoNavInputs|UI::ImGuiWindowFlags_NoInputs);
    {
        const auto available=UI::GetContentRegionAvail();
        const float aspect=WorldModel::Aspect();
        const float w=std::min(available.x,available.y*aspect),h=w/aspect;
        UI::SetCursorPosX(UI::GetCursorPosX()+std::max(0.f,(available.x-w)*.5f));
        UI::SetCursorPosY(UI::GetCursorPosY()+std::max(0.f,(available.y-h)*.5f));
        UI::Image(view,{w,h});
    }
    UI::EndChild();UI::PopStyleColor();UI::SetCursorScreenPos(saved);
}
