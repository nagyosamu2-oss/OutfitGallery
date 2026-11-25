void RenderWeaponPortrait(const Preset& outfit,const Library& links,float maxWidth,float maxHeight) {
    std::string photo=outfit.weaponPhoto;
    const auto label=links.labels.find(outfit.photo);if(label!=links.labels.end() && label->second.weaponPhoto)photo=*label->second.weaponPhoto;
    const bool weaponImage=outfit.weapons || !photo.empty();
    if(photo.empty())photo=outfit.photo;
    const auto path=(std::filesystem::path("Data/SKSE/Plugins/OutfitGallery/Captures")/photo).generic_string();
    if(const auto tex=LoadPortraitView(path)) {
        Microsoft::WRL::ComPtr<ID3D11Resource> resource;
        static_cast<ID3D11ShaderResourceView*>(tex)->GetResource(resource.GetAddressOf());
        Microsoft::WRL::ComPtr<ID3D11Texture2D> texture;
        if(resource && SUCCEEDED(resource.As(&texture))) {
            D3D11_TEXTURE2D_DESC desc{};texture->GetDesc(&desc);
            if(desc.Width && desc.Height) {
                const float weaponFraction=weaponDisplay.portrait?float(weaponDisplay.columns)/ThumbnailColumns(weaponDisplay.columns,true):1.f;
                const float fraction=weaponImage?weaponFraction:(portraitThumbnails?std::clamp(thumbnailVisibleWidth,.01f,1.f):1.f);
                const float aspect=static_cast<float>(desc.Width)/desc.Height*fraction;
                const float height=std::min(maxHeight,maxWidth/aspect);
                UI::Image(tex,{height*aspect,height},{(1.f-fraction)*.5f,0},{(1.f+fraction)*.5f,1});
            }
        }
    }
}
// Renderer-only, values and portrait views only; equipment mutations use commands.
void RenderWeaponLink(const Preset& outfit,Library* draft=nullptr) {
    auto& links=draft?*draft:library;
    auto store=[&](std::string photo){auto next=links;next.labels[outfit.photo].weaponPhoto=std::move(photo);if(draft)*draft=std::move(next);else CommitLibrary(std::move(next));};
    if(outfit.photo.empty() || outfit.weapons || outfit.slotMask || outfit.accessories || outfit.bathingNude)return;
    std::vector<Preset> choices;{std::scoped_lock lock(presetsMutex);for(const auto& p:presets)if(p.weapons)choices.push_back(p);}
    for(auto& p:choices)if(const auto it=links.labels.find(p.photo);it!=links.labels.end() && !it->second.name.empty())p.name=it->second.name;
    std::string photo=outfit.weaponPhoto;
    const auto label=links.labels.find(outfit.photo);if(label!=links.labels.end() && label->second.weaponPhoto)photo=*label->second.weaponPhoto;
    const auto current=std::find_if(choices.begin(),choices.end(),[&](const auto& p){return p.photo==photo;});
    UI::TextUnformatted(Tr("Linked weapons: manual equip, optional automatic equip"));
    UI::SameLine();
    UI::PushID(outfit.photo.c_str());
    if(UI::Button("?##registeredWeaponHelp"))UI::OpenPopup("Registered weapon help");
    UI::SetNextWindowSize({UI::GetIO()->DisplaySize.x*.30f,0},UI::ImGuiCond_Appearing);
    UI::SetNextWindowBgAlpha(1.f);
    if(UI::BeginPopup("Registered weapon help")) {
        UI::TextWrapped("%s",Tr("Choose the weapon set to use with this outfit. Selecting no set keeps current weapons."));
        UI::Spacing();
        UI::TextWrapped("%s",Tr("Automatic outfits keep current weapons unless linked weapons are enabled. Transmog never changes actual weapons."));
        UI::Spacing();
        UI::TextWrapped("%s",Tr("Shields follow the Unequip shields outside the set option."));
        UI::EndPopup();
    }
    UI::PopID();
    UI::SetNextItemWidth(-1.f);
    UI::BeginDisabled(!libraryWritable);
    UI::PushStyleColor(UI::ImGuiCol_PopupBg,{.06f,.065f,.07f,1.f});
    if(UI::BeginCombo("##registeredWeaponSet",current==choices.end()?Tr(photo.empty()?"Keep current weapons":"Linked weapon set unavailable"):current->name.c_str())) {
        if(UI::Selectable(Tr("Keep current weapons"),photo.empty())) {store("");}
        for(const auto& p:choices) {
            const auto it=links.labels.find(p.photo);if(it!=links.labels.end() && it->second.deleted)continue;
            if(UI::Selectable((p.name+"##weapon"+p.photo).c_str(),photo==p.photo)) {store(p.photo);}
        }
        UI::EndCombo();
    }
    UI::PopStyleColor();
    UI::EndDisabled();
}
