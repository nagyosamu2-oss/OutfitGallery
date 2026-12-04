void RenderPresetName(const std::string& name,float width,int lines) {
    if(!lines) {
        UI::PushTextWrapPos(UI::GetCursorPosX()+width);UI::TextWrapped("%s",name.c_str());UI::PopTextWrapPos();return;
    }
    const auto text=FitPresetName(name,width,lines,[](const std::string& value){return UI::CalcTextSize(value.c_str()).x;});
    UI::TextUnformatted(text.c_str());
}
