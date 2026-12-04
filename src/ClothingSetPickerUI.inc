// Uses the main gallery's category policy, ordering, dimensions and pad mapping.
void DrawClothingScopeIcon(bool accessories) {
    const auto a=UI::GetItemRectMin(),b=UI::GetItemRectMax();
    auto* draw=UI::GetWindowDrawList();const float h=b.y-a.y,x=(a.x+b.x)*.5f;
    const float r=h*(accessories?.23f:.16f);
    UI::ImDrawListManager::AddCircle(draw,{x,a.y+h*(accessories?.61f:.28f)},r,0xFFE0E0E0,20,2.f);
    if(accessories) {
        const float y=a.y+h*.22f,d=h*.10f;
        UI::ImDrawListManager::AddLine(draw,{x-d,y},{x,y-d},0xFFE0E0E0,2.f);
        UI::ImDrawListManager::AddLine(draw,{x,y-d},{x+d,y},0xFFE0E0E0,2.f);
        UI::ImDrawListManager::AddLine(draw,{x+d,y},{x,y+d},0xFFE0E0E0,2.f);
        UI::ImDrawListManager::AddLine(draw,{x,y+d},{x-d,y},0xFFE0E0E0,2.f);
    } else {
        UI::ImDrawListManager::AddLine(draw,{x-r*1.8f,a.y+h*.82f},{x-r,a.y+h*.55f},0xFFE0E0E0,2.f);
        UI::ImDrawListManager::AddLine(draw,{x-r,a.y+h*.55f},{x+r,a.y+h*.55f},0xFFE0E0E0,2.f);
        UI::ImDrawListManager::AddLine(draw,{x+r,a.y+h*.55f},{x+r*1.8f,a.y+h*.82f},0xFFE0E0E0,2.f);
    }
}
std::optional<Preset> RenderClothingSetPicker(std::string& category,const char* search,ClothingPhotoCache& cache,float screenWidth,float screenHeight,bool allowInput=true,const TryOnCustomState* state=nullptr,ClothingPickerBounds* bounds=nullptr) {
    const auto& library=ClothingPickerLibrary();
    const auto tabs=ClothingPickerTabs(library);
    auto active=std::find_if(tabs.begin(),tabs.end(),[&](const auto& c){return c.id==category;});
    if(active==tabs.end()){category.clear();active=tabs.begin();}
    static bool tabsFocused=true;static int cursor{};static std::string previous;
    const int columns=ThumbnailColumns(GalleryColumns(),GalleryPortrait());
    bool changed=previous!=category+"|"+search+"|"+std::to_string(columns),moved=false;
    const bool navigate=allowInput && !UI::GetIO()->WantTextInput && !UI::IsPopupOpen(nullptr,UI::ImGuiPopupFlags_AnyPopupId);
    const auto pad=[&](auto key,bool repeat=false){return navigate && ClothingPickerPad(key,repeat);};
    const bool left=pad(UI::ImGuiKey_GamepadDpadLeft,true)||pad(UI::ImGuiKey_GamepadLStickLeft,true);
    const bool right=pad(UI::ImGuiKey_GamepadDpadRight,true)||pad(UI::ImGuiKey_GamepadLStickRight,true);
    const bool up=pad(UI::ImGuiKey_GamepadDpadUp,true)||pad(UI::ImGuiKey_GamepadLStickUp,true);
    const bool down=pad(UI::ImGuiKey_GamepadDpadDown,true)||pad(UI::ImGuiKey_GamepadLStickDown,true);
    const bool accept=pad(UI::ImGuiKey_GamepadFaceDown,false);
    const bool lb=pad(UI::ImGuiKey_GamepadL1),rb=pad(UI::ImGuiKey_GamepadR1);
    if(lb || rb || (tabsFocused && (left || right))) {
        int index=static_cast<int>(active-tabs.begin());index=(index+((rb||right)?1:static_cast<int>(tabs.size())-1))%static_cast<int>(tabs.size());
        category=tabs[index].id;changed=true;if(lb||rb)tabsFocused=false;
    }
    if(pad(UI::ImGuiKey_GamepadL2)){category="#head";changed=true;tabsFocused=false;}
    if(pad(UI::ImGuiKey_GamepadR2)){category=NextAccessoryTab(category,library);changed=true;tabsFocused=false;}
    const float stripHeight=UI::GetFrameHeightWithSpacing()+UI::GetStyle()->ScrollbarSize+UI::GetStyle()->WindowPadding.y*2;
    UI::BeginChild("ClothingPickerTabs",{0,stripHeight},0,UI::ImGuiWindowFlags_HorizontalScrollbar|UI::ImGuiWindowFlags_NoNavInputs);
    for(std::size_t n=0;n<tabs.size();++n) {
        if(n)UI::SameLine();const auto& tab=tabs[n];
        const bool icon=tab.id=="#head"||tab.id=="#accessories";
        const auto label=icon?"##clothingTab"+tab.id:CategoryTitle(tab)+"##clothingTab"+tab.id;
        const bool selected=tab.id==category;
        if(selected)UI::PushStyleColor(UI::ImGuiCol_Button,UI::ImVec4{.55f,.38f,.10f,1.f});
        if(UI::Button(label.c_str(),icon?UI::ImVec2{UI::GetFrameHeight(),UI::GetFrameHeight()}:UI::ImVec2{})){category=tab.id;changed=true;tabsFocused=true;}
        if(selected)UI::PopStyleColor();
        if(icon)DrawClothingScopeIcon(tab.id=="#accessories");
        if(UI::IsItemHovered())UI::SetTooltip("%s",CategoryTitle(tab).c_str());
        if(changed && tab.id==category)UI::SetScrollHereX(.5f);
    }
    UI::EndChild();
    std::vector<Preset> all;{std::scoped_lock lock(presetsMutex);all=presets;}
    auto catalog=ClothingPickerCatalog(std::move(all),library,category);
    const auto query=RandomTryOn::LowerAscii(search);
    std::erase_if(catalog,[&](const auto& p){return RandomTryOn::LowerAscii(p.name).find(query)==std::string::npos;});
    const auto filter=category+"|"+search+"|"+std::to_string(columns);
    if(previous!=filter){previous=filter;cursor=0;changed=true;}
    bool entered=false;
    if(tabsFocused && (down||accept)){tabsFocused=false;cursor=0;entered=true;moved=true;}
    if(!tabsFocused && !changed && !entered) {
        if(right){++cursor;moved=true;}if(left){--cursor;moved=true;}
        if(down){cursor+=columns;moved=true;}
        if(up){if(cursor<columns)tabsFocused=true;else cursor-=columns;moved=true;}
    }
    cursor=std::clamp(cursor,0,std::max(0,static_cast<int>(catalog.size())-1));
    std::optional<Preset> chosen;
    UI::BeginChild("ClothingPickerPhotos",{0,0},0,UI::ImGuiWindowFlags_NoNavInputs|UI::ImGuiWindowFlags_AlwaysVerticalScrollbar);
    if(bounds) {
        const auto pos=UI::GetWindowPos(),size=UI::GetWindowSize();
        *bounds={pos.x,pos.y,pos.x+size.x,pos.y+size.y};
    }
    if(changed)UI::SetScrollY(0);
    const auto layout=MakeThumbnailLayout(UI::GetContentRegionAvail().x,screenWidth,screenHeight,GalleryColumns(),GalleryPortrait(),UiPx(1.f));
    struct PhotoFrame {UI::ImVec2 minimum,maximum;bool worn{};};
    std::vector<PhotoFrame> photoFrames;
    // This picker handles pad navigation itself. Do not overlay ImGui's
    // separate native focus outline on its cursor/worn-state decoration.
    UI::PushStyleColor(UI::ImGuiCol_NavHighlight,UI::ImVec4{0,0,0,0});
    if(UI::BeginTable("editSetPhotos",columns)) {
        for(std::size_t n=0;n<catalog.size();++n) {
            const auto& preset=catalog[n];UI::TableNextColumn();UI::PushID(preset.photo.c_str());
            const auto path=(std::filesystem::path("Data/SKSE/Plugins/OutfitGallery/Captures")/preset.photo).generic_string();
            auto* texture=cache.View(path,UI::IsRectVisible({layout.width,layout.height}),[](const auto& file){return LoadClothingPhotoView(file);},[](const auto& file){DisposeClothingPhotoView(file);});
            const float cardTop=UI::GetCursorScreenPos().y;
            // Match the main gallery's bounded photo padding. Theme padding
            // must not enlarge a card into the next column or clip its frame.
            UI::PushStyleVar(UI::ImGuiStyleVar_FramePadding,UI::ImVec2{UiPx(3.f),UiPx(3.f)});
            const bool click=texture?UI::ImageButton("photo",texture,{layout.width,layout.height},{layout.uvLeft,0},{layout.uvRight,1}):UI::Button(preset.name.c_str(),{layout.width+UiPx(6.f),layout.height+UiPx(6.f)});
            UI::PopStyleVar();
            bool worn=false;
            if(state) {
                const auto known=state->photoRows.find(preset.photo);
                worn=known!=state->photoRows.end() && state->history.AllSelected(known->second);
            }
            photoFrames.push_back({UI::GetItemRectMin(),UI::GetItemRectMax(),worn});
            if(!tabsFocused && static_cast<int>(n)==cursor && accept && !entered && !changed)chosen=preset;
            if(click){cursor=static_cast<int>(n);tabsFocused=false;chosen=preset;}
            if(UI::IsItemHovered())UI::SetTooltip("%s",preset.name.c_str());
            if(editorShowNames)RenderPresetName(preset.name,layout.width,std::max(1,presetNameLines));
            if(moved && !tabsFocused && static_cast<int>(n)==cursor) {
                // Like the main gallery, scroll only when the selected card leaves the viewport.
                const float cardBottom=UI::GetItemRectMax().y;
                const float viewTop=UI::GetWindowPos().y+UI::GetStyle()->WindowPadding.y;
                const float viewBottom=UI::GetWindowPos().y+UI::GetWindowHeight()-UI::GetStyle()->WindowPadding.y;
                const float scroll=UI::GetScrollY();
                if(cardTop<viewTop)UI::SetScrollY(std::max(0.f,scroll+cardTop-viewTop));
                else if(cardBottom>viewBottom)UI::SetScrollY(scroll+cardBottom-viewBottom);
            }
            UI::PopID();
        }
        UI::EndTable();
    }
    // Draw only after clicks have updated the cursor, so one click cannot
    // leave an old cursor on another card for this frame. Cursor yellow wins
    // over worn blue; the colours are never painted over each other.
    for(std::size_t n=0;n<photoFrames.size();++n) {
        const bool cursorHere=!tabsFocused && static_cast<int>(n)==cursor;
        const auto& frame=photoFrames[n];if(!cursorHere && !frame.worn)continue;
        const UI::ImVec2 a{frame.minimum.x+UiPx(3.f),frame.minimum.y+UiPx(3.f)},b{frame.maximum.x-UiPx(3.f),frame.maximum.y-UiPx(3.f)};
        auto* draw=UI::GetWindowDrawList();
        UI::ImDrawListManager::AddRect(draw,a,b,0xFF171717,0,0,UiPx(7.f));
        UI::ImDrawListManager::AddRect(draw,a,b,cursorHere?0xFF70C6E8:0xFFFFB030,0,0,UiPx(4.f));
    }
    UI::PopStyleColor();
    if(catalog.empty())UI::TextUnformatted(EquipmentText("該当する装備セットがありません","No matching outfit sets"));
    UI::EndChild();return chosen;
}
