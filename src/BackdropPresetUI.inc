// Render-thread metadata only. Scene objects still belong to PhotoBackdrop::Update.
template<class T,std::size_t N>struct ScenePresetUIState {
    ScenePresets::Bank<T,N> bank;bool loaded{},writable=true;std::string error;
    void Load(const std::filesystem::path& file){if(loaded)return;loaded=true;try{bank=ScenePresets::Read(file,bank);}catch(const std::exception& e){writable=false;error=e.what();}}
    bool Commit(const std::filesystem::path& file,ScenePresets::Bank<T,N> next){
        if(!writable)return false;
        try{ScenePresets::Write(file,next);bank=std::move(next);error.clear();return true;}
        catch(const std::exception& e){error=e.what();return false;}
    }
};
ScenePresetUIState<PhotoBackdrop::LightSettings,6> backdropLightPresets{ScenePresets::DefaultLights()};
ScenePresetUIState<ScenePresets::BackdropSettings,9> backdropPresets;
float ScenePresetRowWidth(const char* resetLabel,std::size_t count){
    const auto* style=UI::GetStyle();return UI::CalcTextSize(resetLabel).x+style->FramePadding.x*2.f+
        style->ItemSpacing.x*4.f+UI::CalcTextSize(Tr("Presets")).x+count*UI::GetFrameHeight()+(count-1)*style->ItemSpacing.x+style->WindowPadding.x*2.f;
}
template<class T,std::size_t N>bool RenderScenePresetRow(ScenePresetUIState<T,N>& state,const std::filesystem::path& file,const char* id,T& current){
    state.Load(file);bool changed=false;
    const float gap=UI::GetStyle()->ItemSpacing.x,right=UI::GetCursorScreenPos().x+UI::GetContentRegionAvail().x,side=UI::GetFrameHeight();
    if(UI::GetItemRectMax().x+gap*3.f+UI::CalcTextSize(Tr("Presets")).x+gap+side<=right)UI::SameLine(0,gap*3.f);
    UI::AlignTextToFramePadding();UI::TextUnformatted(Tr("Presets"));
    static std::string editing;static char name[128]{};
    for(std::size_t i=0;i<N;++i){
        if(UI::GetItemRectMax().x+gap+side<=right)UI::SameLine();
        UI::PushID(static_cast<int>(i));
        const auto& slot=state.bank.slots[i];const bool selected=slot.settings && ScenePresets::Matches(*slot.settings,current);
        UI::BeginDisabled(!state.writable);
        if(selected)UI::PushStyleColor(UI::ImGuiCol_Button,{.55f,.43f,.19f,1.f});
        const std::string label=std::to_string(i+1)+"##"+id;
        if(UI::Button(label.c_str(),{side,side}) && slot.settings){ScenePresets::Apply(current,*slot.settings);changed=true;}
        if(selected)UI::PopStyleColor();
        if(UI::IsItemHovered()){
            const auto caption=slot.name.empty()?std::string(Tr(slot.settings?"Preset":"Empty preset. Right-click to register.")):std::string(Tr(slot.name.c_str()));
            UI::SetTooltip("%s",caption.c_str());
        }
        const auto popup=std::string("##scenePresetActions-")+id;
        if(UI::BeginPopupContextItem(popup.c_str())){
            const auto key=std::string(id)+std::to_string(i);
            if(editing!=key){editing=key;strcpy_s(name,Tr(slot.name.c_str()));}
            UI::Text("%s %u",Tr("Preset"),static_cast<unsigned>(i+1));
            if(UI::Button(Label("Save current settings to preset"))){
                auto next=state.bank;next.slots[i].settings=ScenePresets::Codec<T>::Decode(ScenePresets::Codec<T>::Encode(current));
                if(state.Commit(file,std::move(next)))UI::CloseCurrentPopup();
            }
            UI::InputText(Label("Preset name"),name,sizeof(name));
            UI::BeginDisabled(!ScenePresets::ValidName(name));
            if(UI::Button(Label("Rename preset"))){auto next=state.bank;next.slots[i].name=name;if(state.Commit(file,std::move(next)))UI::CloseCurrentPopup();}
            UI::EndDisabled();UI::EndPopup();
        }
        UI::EndDisabled();UI::PopID();
    }
    if(!state.error.empty())UI::TextWrapped("%s",state.error.c_str());
    return changed;
}
