void RenderClothingFavorites(const TryOnCustomState& state,bool backRequested,bool& picker,bool focus=false) {
    static std::string target;
    if(focus)UI::SetKeyboardFocusHere();
    if(UI::Button(EquipmentText("お気に入りプラグイン","Favorite plugins"))) {target=state.plugin;UI::OpenPopup("editHistory");}
    if(UI::IsPopupOpen("editHistory"))UI::SetNextWindowSizeConstraints({std::min(UI::GetFontSize()*32,UI::GetIO()->DisplaySize.x*.5f),0},{UI::GetIO()->DisplaySize.x*.50f,UI::GetIO()->DisplaySize.y*.65f});
    if(UI::BeginPopup("editHistory")) {
        if(backRequested)UI::CloseCurrentPopup();
        if(state.sourcePlugins.size()>1 && UI::BeginCombo(EquipmentText("登録対象","Plugin to add"),target.c_str())) {
            for(const auto& source:state.sourcePlugins)if(UI::Selectable(source.c_str(),source==target))target=source;
            UI::EndCombo();
        } else if(!target.empty())UI::TextWrapped("%s",target.c_str());
        UI::BeginDisabled(!ValidFavoritePlugin(target) || HasFavoritePlugin(favoritePlugins,target) || favoritePlugins.size()>=FavoritePluginLimit);
        if(UI::Button(EquipmentText("選択プラグインを登録","Add selected plugin"))) {
            if(AddFavoritePlugin(favoritePlugins,target))SaveSettingsIfDue(true);
        }
        UI::EndDisabled();UI::Separator();
        if(favoritePlugins.empty())UI::TextUnformatted(EquipmentText("お気に入りはまだありません","No favorite plugins yet"));
        std::optional<std::size_t> remove;
        const float h=UI::GetFrameHeight();
        UI::BeginChild("FavoritePluginRows",{0,std::min(UI::GetIO()->DisplaySize.y*.4f,UI::GetFrameHeightWithSpacing()*std::max(1.f,float(favoritePlugins.size()))) });
        for(std::size_t n=0;n<favoritePlugins.size();++n) {
            UI::PushID(static_cast<int>(n));
            if(UI::Selectable(favoritePlugins[n].c_str(),state.plugin==favoritePlugins[n],0,{std::max(40.f,UI::GetContentRegionAvail().x-h-UI::GetStyle()->ItemSpacing.x),h})) {
                {std::scoped_lock lock(randomTryOnMutex);tryOnCustom.plugin=favoritePlugins[n];}
                ClothingEditRequest(6);picker=false;UI::CloseCurrentPopup();
            }
            if(UI::IsItemHovered())UI::SetTooltip("%s",favoritePlugins[n].c_str());
            UI::SameLine();if(UI::Button("X##removeFavorite",{h,h}))remove=n;
            if(UI::IsItemHovered())UI::SetTooltip("%s",EquipmentText("お気に入りから解除","Remove from favorites"));
            UI::PopID();
        }
        UI::EndChild();
        if(remove){favoritePlugins.erase(favoritePlugins.begin()+*remove);SaveSettingsIfDue(true);}
        UI::EndPopup();
    }
}
