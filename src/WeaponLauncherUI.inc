namespace Launcher {
std::vector<Preset> catalog;
unsigned catalogPresets=~0u,catalogLibrary=~0u,editorSerial{};
int cursor{};bool positionRequested=true,lastOpen{};
unsigned mouseSettleFrames{};
std::set<std::string> loaded,used;std::vector<std::string> retired;
void NewFrame() {
    if(!opened)lastOpen=false;
    for(const auto& path:retired)DisposePortraitView(path);retired.clear();
    for(const auto& path:loaded)if(!used.contains(path))retired.push_back(path);
    loaded=used;used.clear();
    if(!active && editor){editor=false;binding=0;SaveIfDue(true);}
}
void RefreshCatalog(bool force=false) {
    if(!force && catalogPresets==presetRevision && catalogLibrary==libraryRevision)return;
    catalog=WeaponAssignment::Catalog();
    std::erase_if(catalog,[](const auto& p){const auto it=library.labels.find(p.photo);return !p.weapons || (it!=library.labels.end() && it->second.deleted);});
    catalogPresets=presetRevision;catalogLibrary=libraryRevision;
}
void Changed(){dirty=GetTickCount64();PublishKeys();}
bool KeyConflict(unsigned value,unsigned mods) {
    return value && ((value==hotkey && mods==keyboardModifiers) || (value==autoKeyboard && mods==autoModifiers));
}
bool PadConflict(unsigned value) {
    return value && (value==gamepadHotkey || value==autoGamepad);
}
void ProcessBinding() {
    const auto value=captured.exchange(0);if(!value)return;
    const unsigned kind=value>>16,code=value&0xFFFFu,mods=capturedMods;
    auto next=settings;
    if(kind==1){next.key=code;next.modifiers=mods;}
    else next.pad=code;
    try {
        ValidateLauncherSettings(next);
        if((kind==1 && KeyConflict(code,mods)) || (kind==2 && PadConflict(code)))throw std::runtime_error("Launcher key conflicts with an existing Outfit Gallery binding.");
        settings=std::move(next);Changed();Message("Launcher hotkey saved.");
    }catch(const std::exception& e){Message(e.what());}
}
void BeginEditor() {
    ResetGalleryPadInput("launcher-editor-open");
    WeaponAssignment::Close();RefreshCatalog(true);editor=true;editorSerial=studioOpenSerial;
    positionRequested=true;cursor=0;binding=0;bindingMode=0;capturedBinding=0;captureAllowed=false;Message("Drag weapon photos into the launcher preview.");
}
void* Texture(const std::string& photo) {
    const auto path=(std::filesystem::path("Data/SKSE/Plugins/OutfitGallery/Captures")/photo).generic_string();
    used.insert(path);return LoadPortraitView(path);
}
std::string Details(const Preset& p) {
    std::string right,left;
    for(const auto& item:p.items) {
        auto* text=item.hand=="right"?&right:item.hand=="left"?&left:nullptr;
        if(text){if(!text->empty())*text+=" / ";*text+=item.name;}
    }
    return right+(right.empty() || left.empty()?"":"\n")+left;
}
void FocusDetails(const Preset& p,UI::ImVec2 a,UI::ImVec2 b) {
    const auto screen=UI::GetIO()->DisplaySize;
    const float width=std::min(UiPx(380.f),screen.x*.40f);const auto text=Details(p);
    if(text.empty())return;
    const auto extent=UI::CalcTextSize(text.c_str(),nullptr,false,width);
    const float estimate=extent.y+UI::GetStyle()->WindowPadding.y*2.f;
    const float boxWidth=std::min(width,extent.x)+UI::GetStyle()->WindowPadding.x*2.f;
    const float y=b.y+estimate+UiPx(8.f)<screen.y?b.y+UiPx(6.f):std::max(0.f,a.y-estimate);
    UI::SetNextWindowPos({std::clamp(a.x,0.f,std::max(0.f,screen.x-boxWidth-UiPx(12.f))),y},UI::ImGuiCond_Always);
    UI::BeginTooltip();UI::PushTextWrapPos(UI::GetCursorPosX()+width);UI::TextUnformatted(text.c_str());UI::PopTextWrapPos();UI::EndTooltip();
}
bool Photo(const Preset& p,float width,float height,bool portrait,bool selected,bool tooltip=true) {
    auto* texture=Texture(p.photo);UI::ImVec2 uv0,uv1;WeaponAssignment::UV(texture,width,height,uv0,uv1);
    if(selected)UI::PushStyleColor(UI::ImGuiCol_Button,{.55f,.43f,.19f,1.f});
    UI::PushStyleVar(UI::ImGuiStyleVar_FramePadding,UI::ImVec2{0,0});
    const bool click=texture && portrait?UI::ImageButton("photo",texture,{width,height},uv0,uv1):UI::Button(texture?"##photo":Tr("Missing photo"),{width,height});
    UI::PopStyleVar();if(selected)UI::PopStyleColor();
    const auto a=UI::GetItemRectMin(),b=UI::GetItemRectMax();
    if(texture && !portrait)WeaponAssignment::DrawWholePhoto(texture,a,width,height);
    if(selected)UI::ImDrawListManager::AddRect(UI::GetWindowDrawList(),a,b,0xFF30C8FF,0,0,2.f);
    if(settings.showWeaponNames && tooltip && UI::IsItemHovered()) {
        const auto names=Details(p);if(!names.empty())UI::SetTooltip("%s",names.c_str());
    }return click;
}
void Source(const std::string& photo,bool placed=false) {
    if(UI::BeginDragDropSource()) {
        UI::SetDragDropPayload(placed?"OG_WEAPON_LAUNCHER_PLACED":"OG_WEAPON_LAUNCHER",photo.c_str(),photo.size()+1);
        UI::TextUnformatted(photo.c_str());UI::EndDragDropSource();
    }
}
void AcceptPhoto(const std::string& before={}) {
    for(const auto* type:{"OG_WEAPON_LAUNCHER","OG_WEAPON_LAUNCHER_PLACED"})if(const auto* payload=UI::AcceptDragDropPayload(type)) {
        if(payload->Delivery && payload->Data && payload->DataSize>1 && payload->DataSize<=241 && static_cast<const char*>(payload->Data)[payload->DataSize-1]==0) {
            const std::string photo(static_cast<const char*>(payload->Data),payload->DataSize-1);
            if(std::any_of(catalog.begin(),catalog.end(),[&](const auto& p){return p.photo==photo;}) && LauncherInsert(settings,photo,before))Changed();
        }
    }
}
void Target(const std::string& before={}) {
    if(!writable || !UI::BeginDragDropTarget())return;
    AcceptPhoto(before);UI::EndDragDropTarget();
}
void BackgroundTarget() {
    if(!writable || !UI::GetDragDropPayload())return;
    const auto pos=UI::GetWindowPos(),size=UI::GetWindowSize();
    if(UI::BeginDragDropTargetCustom({pos,{pos.x+size.x,pos.y+size.y}},UI::GetID("Launcher background drop"))) {
        AcceptPhoto();UI::EndDragDropTarget();
    }
}
void CatalogRemovalTarget() {
    if(!writable || !UI::GetDragDropPayload())return;
    const auto pos=UI::GetWindowPos(),size=UI::GetWindowSize();
    if(UI::BeginDragDropTargetCustom({pos,{pos.x+size.x,pos.y+size.y}},UI::GetID("Launcher catalog removal"))) {
        if(const auto* payload=UI::AcceptDragDropPayload("OG_WEAPON_LAUNCHER_PLACED")) {
            if(payload->Delivery && payload->Data && payload->DataSize>1 && payload->DataSize<=241 && static_cast<const char*>(payload->Data)[payload->DataSize-1]==0) {
                const std::string photo(static_cast<const char*>(payload->Data),payload->DataSize-1);
                if(std::erase(settings.photos,photo))Changed();
            }
        }
        UI::EndDragDropTarget();
    }
}
void QueueSelection(const std::string& photo) {
    std::scoped_lock lock(requestMutex);requestedPhoto=photo;
}
void Panel(bool editing) {
    RefreshCatalog();const auto screen=UI::GetIO()->DisplaySize;
    if(positionRequested) {
        UI::SetNextWindowPos({screen.x*std::clamp(settings.rect[0],0.f,1.f-settings.rect[2]),screen.y*std::clamp(settings.rect[1],0.f,1.f-settings.rect[3])},UI::ImGuiCond_Always);
        UI::SetNextWindowSize({screen.x*settings.rect[2],screen.y*settings.rect[3]},UI::ImGuiCond_Always);positionRequested=false;
    }
    UI::SetNextWindowSizeConstraints({screen.x*.15f,screen.y*.15f},screen);
    UI::SetNextWindowBgAlpha(settings.opacity);bool visible=true;
    const auto flags=UI::ImGuiWindowFlags_NoCollapse|UI::ImGuiWindowFlags_NoNavInputs|
        (editing?0:UI::ImGuiWindowFlags_NoTitleBar|UI::ImGuiWindowFlags_NoMove|UI::ImGuiWindowFlags_NoResize);
    if(UI::Begin(editing?Tr("Launcher preview"):Tr("Weapon launcher"),editing?nullptr:&visible,flags)) {
        if(!editing) {
            const auto a=UI::GetWindowPos(),size=UI::GetWindowSize();const UI::ImVec2 b{a.x+size.x,a.y+size.y};
            UI::ImDrawListManager::AddRect(UI::GetWindowDrawList(),a,b,0xAAC0C0C0,0,0,1.f);
            const auto mouse=UI::GetIO()->MousePos;
            const bool inside=mouse.x>=a.x && mouse.y>=a.y && mouse.x<b.x && mouse.y<b.y;
            if(!mouseSettleFrames && UI::IsMouseClicked(0) && !inside)closeRequested=true;
            if(!mouseSettleFrames && (UI::GetIO()->MouseDelta.x || UI::GetIO()->MouseDelta.y || UI::IsMouseClicked(0)))padMode=false;
        }
        if(editing) {
            const auto pos=UI::GetWindowPos(),size=UI::GetWindowSize();
            std::array<float,4> rect{std::clamp(pos.x/screen.x,0.f,.95f),std::clamp(pos.y/screen.y,0.f,.95f),
                std::clamp(size.x/screen.x,.15f,1.f),std::clamp(size.y/screen.y,.15f,1.f)};
            bool moved=false;for(unsigned i=0;i<4;++i)moved|=std::abs(rect[i]-settings.rect[i])>.001f;
            if(moved){settings.rect=rect;Changed();}
        }
        std::vector<Preset> cards;
        for(const auto& photo:settings.photos) {
            const auto it=std::find_if(catalog.begin(),catalog.end(),[&](const auto& p){return p.photo==photo;});if(it!=catalog.end())cards.push_back(*it);
        }
        const auto edges=editing?0u:padEvents.exchange(0);const int count=static_cast<int>(cards.size());
        if(edges)padMode=true;
        cursor=std::clamp(cursor,0,std::max(0,count-1));
        if(edges&1)cursor-=settings.columns;if(edges&2)cursor+=settings.columns;if(edges&4)--cursor;if(edges&8)++cursor;
        cursor=std::clamp(cursor,0,std::max(0,count-1));
        const float gap=UiPx(8.f),width=std::max(UiPx(28.f),(UI::GetContentRegionAvail().x-(settings.columns-1)*gap)/settings.columns);
        const float height=width/(settings.portrait?.65f:1.f);
        const auto origin=UI::GetCursorPos();std::optional<std::string> remove;
        if(!editing && !padMode && UI::IsWindowHovered()) {
            const auto start=UI::GetCursorScreenPos(),mouse=UI::GetIO()->MousePos;
            const float x=mouse.x-start.x,y=mouse.y-start.y;
            if(x>=0 && y>=0) {
                const int col=static_cast<int>(x/(width+gap)),row=static_cast<int>(y/(height+gap)),index=row*settings.columns+col;
                if(col<settings.columns && index<count && x-col*(width+gap)<width && y-row*(height+gap)<height)cursor=index;
            }
        }
        const Preset* focus{};UI::ImVec2 focusA{},focusB{};
        const float scroll=UI::GetScrollY(),viewport=UI::GetWindowHeight();
        if(edges && count) {
            const float row=origin.y+(cursor/settings.columns)*(height+gap);
            if(row<scroll)UI::SetScrollY(row);else if(row+height>scroll+viewport)UI::SetScrollY(row+height-viewport);
        }
        for(int i=0;i<count;++i) {
            const float row=origin.y+(i/settings.columns)*(height+gap);
            if(row+height<scroll || row>scroll+viewport)continue;
            const auto& p=cards[i];UI::PushID(p.photo.c_str());
            UI::SetCursorPos({origin.x+(i%settings.columns)*(width+gap),origin.y+(i/settings.columns)*(height+gap)});
            const bool click=Photo(p,width,height,settings.portrait,!editing && i==cursor,editing || !padMode);
            if(!editing && i==cursor){focus=&p;focusA=UI::GetItemRectMin();focusB=UI::GetItemRectMax();}
            if(!editing && (click || ((edges&4096) && i==cursor))){if(click)cursor=i;QueueSelection(p.photo);}
            if(!editing && edges && i==cursor)UI::SetScrollHereY(.5f);
            if(editing) {
                Source(p.photo,true);Target(p.photo);
                if(UI::BeginPopupContextItem("Launcher photo actions")) {
                    if(UI::MenuItem(Tr("Remove from launcher"),nullptr,false,writable))remove=p.photo;
                    UI::EndPopup();
                }
            }
            UI::PopID();
        }
        if(remove){std::erase(settings.photos,*remove);Changed();}
        UI::SetCursorPos({origin.x,origin.y+((count+settings.columns-1)/settings.columns)*(height+gap)});
        UI::Dummy({1,1});
        if(editing){if(cards.empty())UI::TextWrapped("%s",Tr("Drag weapon photos into the launcher preview."));BackgroundTarget();}
        else if(cards.empty())UI::TextWrapped("%s",Tr("Add weapon photos in launcher settings first."));
        if(!editing && hasSelection){std::scoped_lock lock(messageMutex);UI::TextWrapped("%s",StatusText(message).c_str());}
        if(!editing && settings.showWeaponNames && padMode && focus)FocusDetails(*focus,focusA,focusB);
    }UI::End();if(!visible)closeRequested=true;
}
void __stdcall RenderWindow() {
    if(!opened)return;
    const auto screen=UI::GetIO()->DisplaySize;ScopedGalleryScale scale(screen,uiZoom);
    if(!lastOpen){positionRequested=true;cursor=0;mouseSettleFrames=2;RefreshCatalog(true);}lastOpen=true;
    Panel(false);if(mouseSettleFrames)--mouseSettleFrames;
}
void RenderEditor() {
    if(editorSerial!=studioOpenSerial){editor=false;binding=0;return;}
    captureAllowed=false;ProcessBinding();const auto screen=UI::GetIO()->DisplaySize;ScopedGalleryScale scale(screen,uiZoom);
    UI::SetNextWindowPos({screen.x*.01f,screen.y*.015f},UI::ImGuiCond_Always);
    UI::SetNextWindowSize({screen.x*.55f,screen.y*.97f},UI::ImGuiCond_Always);
    if(UI::Begin(Tr("Weapon launcher settings"),nullptr,UI::ImGuiWindowFlags_NoResize|UI::ImGuiWindowFlags_NoMove|UI::ImGuiWindowFlags_NoCollapse)) {
        if(UI::Button(Tr("Back"))){editor=false;binding=0;ResetGalleryPadInput("launcher-editor-close");SaveIfDue(true);}
        UI::TextWrapped("%s",Tr("Click or drag weapon photos to add. Drag in the preview to reorder; right-click or drag back to the left list to remove. Move and resize the preview to save its position."));
        if(!writable) {
            UI::TextWrapped("%s",Tr("Launcher settings could not be read. Reset is required before saving."));
            if(UI::Button(Tr("Reset launcher settings"))){settings={};writable=true;positionRequested=true;Changed();}
        }
        UI::BeginDisabled(!writable);
        if(UI::SliderInt(Tr("Catalog columns"),&settings.catalogColumns,2,10))Changed();
        UI::EndDisabled();
        UI::SetNextItemOpen(settings.optionsOpen,UI::ImGuiCond_Always);
        const bool options=UI::CollapsingHeader(Tr("Launcher options"));
        if(options!=settings.optionsOpen){settings.optionsOpen=options;if(!options)binding=0;Changed();}
        if(options) {
        UI::BeginDisabled(!writable);
        if(KeyConflict(settings.key,settings.modifiers) || PadConflict(settings.pad))UI::TextWrapped("%s",Tr("Launcher key conflicts with an existing Outfit Gallery binding."));
        std::string chord;
        if(settings.modifiers&HotkeyChord::Ctrl)chord+="Ctrl + ";if(settings.modifiers&HotkeyChord::Shift)chord+="Shift + ";if(settings.modifiers&HotkeyChord::Alt)chord+="Alt + ";
        if(UI::Button((std::string(Tr("Keyboard"))+": "+chord+KeyLabel(settings.key)).c_str()))binding=1;
        UI::SameLine();if(UI::Button(Tr("Disable keyboard"))){settings.key=0;settings.modifiers=0;Changed();}
        if(UI::Button((std::string(Tr("Gamepad"))+": "+PadLabel(settings.pad)).c_str()))binding=2;
        UI::SameLine();if(UI::Button(Tr("Disable gamepad"))){settings.pad=0;Changed();}
        if(binding)UI::TextWrapped("%s",Tr("Press a key or button. Escape cancels. Choose an unused binding."));
        if(UI::SliderFloat(Tr("Gamepad hold duration"),&settings.hold,0.f,3.f,"%.1f s"))Changed();
        if(UI::Checkbox(Tr("Close after selecting a weapon"),&settings.closeAfter))Changed();
        if(UI::Checkbox(Tr("Add missing equipment (launcher)"),&settings.addMissing))Changed();
        if(UI::Checkbox(Tr("Replenish ammunition to 20 (launcher)"),&settings.replenishAmmo))Changed();
        if(UI::IsItemHovered())UI::SetTooltip("%s",Tr("OFF by default. Replenish registered arrows or bolts up to 20 carried, adding only the deficit. Added ammunition is not reclaimed and remains in your inventory."));
        if(UI::Checkbox(Tr("Show weapon name popup"),&settings.showWeaponNames))Changed();
        if(UI::Button(Tr("Normal"))){settings.portrait=false;Changed();}UI::SameLine();
        if(UI::Button(Tr("Portrait"))){settings.portrait=true;Changed();}
        if(UI::SliderInt(Tr("Launcher columns"),&settings.columns,2,8))Changed();
        if(UI::SliderFloat(Tr("Background opacity"),&settings.opacity,0.f,1.f,"%.2f"))Changed();
        if(UI::Button(Tr("Reset launcher position"))){settings.rect={.60f,.15f,.38f,.60f};positionRequested=true;Changed();}
        UI::EndDisabled();
        }
        {std::scoped_lock lock(messageMutex);UI::TextWrapped("%s",StatusText(message).c_str());}
        UI::Separator();RefreshCatalog();
        if(UI::BeginChild("Launcher weapon catalog",{0,0},0)) {
            const int columns=settings.catalogColumns;
            const float gap=UiPx(8.f),width=std::max(24.f,(UI::GetContentRegionAvail().x-gap*(columns-1))/columns);const auto origin=UI::GetCursorPos();
            const float scroll=UI::GetScrollY(),viewport=UI::GetWindowHeight();
            for(std::size_t i=0;i<catalog.size();++i) {
                const float row=origin.y+(i/columns)*(width+gap);if(row+width<scroll || row>scroll+viewport)continue;
                const auto& p=catalog[i];UI::PushID(p.photo.c_str());
                UI::SetCursorPos({origin.x+(i%columns)*(width+gap),row});
                if(Photo(p,width,width,false,false) && writable && std::find(settings.photos.begin(),settings.photos.end(),p.photo)==settings.photos.end() && LauncherInsert(settings,p.photo))Changed();
                if(writable)Source(p.photo);UI::PopID();
            }
            UI::SetCursorPos({origin.x,origin.y+((catalog.size()+columns-1)/columns)*(width+gap)});UI::Dummy({1,1});
            CatalogRemovalTarget();
        }UI::EndChild();
    }UI::End();if(editor)Panel(true);
}
}
