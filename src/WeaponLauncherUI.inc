namespace Launcher {
std::vector<Preset> catalog;
std::map<std::string,std::array<LauncherSpellIcon,2>> spellHands;
unsigned catalogPresets=~0u,catalogLibrary=~0u,editorSerial{};
int cursor{};bool positionRequested=true,lastOpen{};
unsigned mouseSettleFrames{};bool pageScrollReset{},catalogScrollReset{};
std::string catalogCategory="#weapons";
int renamePage=-1,deletePage=-1;char pageName[128]{};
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
    spellHands.clear();
    for(const auto& preset:catalog)spellHands.emplace(preset.photo,LauncherSpellHands(preset,ResolveLauncherSpellIcon));
    catalogPresets=presetRevision;catalogLibrary=libraryRevision;
}
void Changed(){dirty=GetTickCount64();PublishKeys();}
bool KeyConflict(unsigned value,unsigned mods,unsigned sub) {
    return HotkeyChord::SameBinding(value,mods,sub,hotkey,keyboardModifiers,keyboardSubkeys[0]) || HotkeyChord::SameBinding(value,mods,sub,autoKeyboard,autoModifiers,keyboardSubkeys[1]);
}
bool PadConflict(unsigned value,unsigned sub) {
    return value && ((value==gamepadHotkey && sub==gamepadSubkeys[0]) || (value==autoGamepad && sub==gamepadSubkeys[1]));
}
void PageChanged() {
    cursor=0;pageScrollReset=true;pageCount=LauncherPageCount(settings);
    dirty=GetTickCount64();SaveIfDue(true); // explicit low-frequency action; remember even if closed immediately
}
void SwitchPage(unsigned page){if(LauncherSelectPage(settings,page))PageChanged();}
void AddPage(){if(writable && LauncherCreatePage(settings))PageChanged();}
void PageTabs() {
    std::optional<unsigned> rename,remove;bool create=false;
    const auto next=[&](float width,bool first=false) {
        UI::SameLine(0.f,first?UiPx(40.f):UI::GetStyle()->ItemSpacing.x);
        if(UI::GetCursorPosX()+width>UI::GetWindowWidth()-UI::GetStyle()->WindowPadding.x)UI::NewLine();
    };
    for(unsigned page=0;page<LauncherPageCount(settings);++page) {
        const auto& name=LauncherPageName(settings,page);
        const float tabWidth=std::min(UiPx(240.f),UI::CalcTextSize(name.c_str()).x+UI::GetStyle()->FramePadding.x*2);next(tabWidth,page==0);
        const auto id="Launcher page "+std::to_string(page);UI::PushID(id.c_str());
        const bool selected=page==settings.activePage;
        if(selected)UI::PushStyleColor(UI::ImGuiCol_Button,{.55f,.43f,.19f,1.f});
        if(UI::Button(name.c_str(),{tabWidth,0}))SwitchPage(page);
        if(UI::IsItemHovered())UI::SetTooltip("%s",name.c_str());
        if(selected)UI::PopStyleColor();
        if(UI::BeginPopupContextItem("Launcher page actions")) {
            if(UI::MenuItem(Tr("Rename page"),nullptr,false,writable))rename=page;
            if(UI::MenuItem(Tr("Create page"),nullptr,false,writable && LauncherPageCount(settings)<launcherMaxPages))create=true;
            if(UI::MenuItem(Tr("Delete page"),nullptr,false,writable && LauncherPageCount(settings)>1))remove=page;
            UI::EndPopup();
        }
        UI::PopID();
    }
    const auto* add=Tr("+ Add page");next(UI::CalcTextSize(add).x+UI::GetStyle()->FramePadding.x*2);
    UI::BeginDisabled(!writable || LauncherPageCount(settings)>=launcherMaxPages);
    if(UI::Button(add))create=true;UI::EndDisabled();
    if(create)AddPage();
    if(rename){renamePage=static_cast<int>(*rename);std::snprintf(pageName,sizeof(pageName),"%s",LauncherPageName(settings,*rename).c_str());UI::OpenPopup(Tr("Rename launcher page"));}
    if(remove){deletePage=static_cast<int>(*remove);UI::OpenPopup(Tr("Delete launcher page"));}
    if(UI::BeginPopupModal(Tr("Rename launcher page"),nullptr,UI::ImGuiWindowFlags_AlwaysAutoResize)) {
        UI::TextUnformatted(Tr("Page name"));UI::InputText("##launcherPageName",pageName,sizeof(pageName));
        UI::BeginDisabled(!writable || renamePage<0 || !LauncherPageNameValid(pageName));
        if(UI::Button(Tr("Save"))){if(LauncherRenamePage(settings,static_cast<unsigned>(renamePage),pageName))PageChanged();renamePage=-1;UI::CloseCurrentPopup();}UI::EndDisabled();
        UI::SameLine();if(UI::Button(Tr("Cancel"))){renamePage=-1;UI::CloseCurrentPopup();}UI::EndPopup();
    }
    if(UI::BeginPopupModal(Tr("Delete launcher page"),nullptr,UI::ImGuiWindowFlags_AlwaysAutoResize)) {
        if(deletePage>=0 && static_cast<unsigned>(deletePage)<LauncherPageCount(settings))UI::TextUnformatted(LauncherPageName(settings,static_cast<unsigned>(deletePage)).c_str());
        UI::TextWrapped("%s",Tr("Delete this launcher page? Original weapon sets and photos are kept."));
        UI::BeginDisabled(!writable || deletePage<0 || LauncherPageCount(settings)<2);
        if(UI::Button(Tr("Delete page"))){if(LauncherDeletePage(settings,static_cast<unsigned>(deletePage)))PageChanged();deletePage=-1;UI::CloseCurrentPopup();}UI::EndDisabled();
        UI::SameLine();if(UI::Button(Tr("Cancel"))){deletePage=-1;UI::CloseCurrentPopup();}UI::EndPopup();
    }
}
void PageHeader() {
    const auto origin=UI::GetCursorPos();const float width=UI::GetContentRegionAvail().x;
    const float button=UI::CalcTextSize("<").y+UI::GetStyle()->FramePadding.y*2;
    if(UI::Button("<##launcherPreviousPage",{button,button}) && LauncherStepPage(settings,-1))PageChanged();
    UI::SameLine();std::string name=LauncherPageName(settings,settings.activePage),shown=name;
    const float available=std::max(1.f,width-2*button-UiPx(24.f));bool clipped=false;
    while(!shown.empty() && UI::CalcTextSize((shown+(clipped?"...":"")).c_str()).x>available) {
        auto end=shown.size()-1;while(end && (static_cast<unsigned char>(shown[end])&0xC0)==0x80)--end;
        shown.resize(end);clipped=true;
    }
    if(clipped)shown+="...";
    UI::SetCursorPosX(origin.x+std::max(button+UiPx(8.f),(width-UI::CalcTextSize(shown.c_str()).x)*.5f));
    UI::TextUnformatted(shown.c_str());if(clipped && UI::IsItemHovered())UI::SetTooltip("%s",name.c_str());
    UI::SameLine();UI::SetCursorPosX(origin.x+width-button);
    if(UI::Button(">##launcherNextPage",{button,button}) && LauncherStepPage(settings,1))PageChanged();
    UI::Separator();
}
void ProcessBinding() {
    const auto value=captured.exchange(0);if(!value)return;
    const unsigned kind=value>>16,code=value&0xFFFFu,mods=capturedMods;
    auto next=settings;
    if(kind==1){next.key=code;next.modifiers=mods;}
    else if(kind==2)next.pad=code;else if(kind==3)next.keySub=code;else if(kind==4)next.padSub=code;
    try {
        ValidateLauncherSettings(next);
        if(KeyConflict(next.key,next.modifiers,next.keySub) || PadConflict(next.pad,next.padSub))throw std::runtime_error("Launcher key conflicts with an existing Outfit Gallery binding.");
        settings=std::move(next);Changed();Message("Launcher hotkey saved.");
    }catch(const std::exception& e){Message(e.what());}
}
void BeginEditor() {
    ResetGalleryPadInput("launcher-editor-open");
    WeaponAssignment::Close();RefreshCatalog(true);editor=true;editorSerial=studioOpenSerial;
    positionRequested=true;cursor=0;binding=0;bindingMode=0;capturedBinding=0;captureAllowed=false;
    catalogCategory="#weapons";catalogScrollReset=true;Message("");
}
void* Texture(const std::string& photo) {
    const auto path=(std::filesystem::path("Data/SKSE/Plugins/OutfitGallery/Captures")/photo).generic_string();
    used.insert(path);return LoadPortraitView(path);
}
std::string Details(const Preset& p) {
    std::string right,left,ammo;
    for(const auto& item:p.items) {
        auto* text=item.kind=="ammo"?&ammo:item.hand=="right"?&right:item.hand=="left"?&left:nullptr;
        if(text && !item.name.empty()){if(!text->empty())*text+=" / ";*text+=item.name;}
    }
    if(p.shout){if(!ammo.empty())ammo+='\n';ammo+=p.shout->name;}
    std::string result;
    for(const auto* names:{&right,&left,&ammo})if(!names->empty()) {
        if(!result.empty())result+='\n';result+=*names;
    }
    return result;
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
void SpellIcons(const Preset& p,UI::ImVec2 a,UI::ImVec2 b) {
    const auto found=spellHands.find(p.photo);if(found==spellHands.end())return;
    for(const auto& path:DrawRegisteredHandIcons(p,a,b,found->second))used.insert(path);
}

bool Photo(const Preset& p,float width,float height,bool portrait,bool selected,bool tooltip=true) {
    auto* texture=Texture(p.photo);UI::ImVec2 uv0,uv1;WeaponAssignment::UV(texture,width,height,uv0,uv1);
    if(selected)UI::PushStyleColor(UI::ImGuiCol_Button,{.55f,.43f,.19f,1.f});
    UI::PushStyleVar(UI::ImGuiStyleVar_FramePadding,UI::ImVec2{0,0});
    const bool click=texture && portrait?UI::ImageButton("photo",texture,{width,height},uv0,uv1):UI::Button(texture?"##photo":Tr("Missing photo"),{width,height});
    UI::PopStyleVar();if(selected)UI::PopStyleColor();
    const auto a=UI::GetItemRectMin(),b=UI::GetItemRectMax();
    if(texture && !portrait)WeaponAssignment::DrawWholePhoto(texture,a,width,height);
    SpellIcons(p,a,b);
    if(const auto path=DrawRegisteredVoiceIcon(p,a,b);!path.empty())used.insert(path);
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
                if(std::erase(LauncherPhotos(settings),photo))Changed();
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
        unsigned edges=editing?0u:padEvents.exchange(0);
        if(edges)padMode=true;
        if(LauncherStepPage(settings,LauncherPageDelta(edges))){PageChanged();edges&=~4096u;}
        const bool paged=LauncherPageCount(settings)>1;
        if(paged)PageHeader();
        const bool contents=!paged || UI::BeginChild("Launcher page content",{0,0},0);
        if(contents) {
        if(pageScrollReset){UI::SetScrollY(0);pageScrollReset=false;}
        std::vector<Preset> cards;
        for(const auto& photo:LauncherPhotos(settings)) {
            const auto it=std::find_if(catalog.begin(),catalog.end(),[&](const auto& p){return p.photo==photo;});if(it!=catalog.end())cards.push_back(*it);
        }
        const int count=static_cast<int>(cards.size());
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
        if(remove){std::erase(LauncherPhotos(settings),*remove);Changed();}
        UI::SetCursorPos({origin.x,origin.y+((count+settings.columns-1)/settings.columns)*(height+gap)});
        UI::Dummy({1,1});
        if(editing){if(cards.empty())UI::TextWrapped("%s",Tr("Drag weapon photos into the launcher preview."));BackgroundTarget();}
        else if(cards.empty())UI::TextWrapped("%s",Tr("Add weapon photos in launcher settings first."));
        if(!editing && hasSelection){std::scoped_lock lock(messageMutex);UI::TextWrapped("%s",StatusText(message).c_str());}
        if(!editing && settings.showWeaponNames && padMode && focus)FocusDetails(*focus,focusA,focusB);
        }
        if(paged)UI::EndChild();
        if(editing && paged)BackgroundTarget();
    }UI::End();if(!visible)closeRequested=true;
}
void __stdcall RenderWindow() {
    if(!opened)return;
    const auto screen=UI::GetIO()->DisplaySize;ScopedGalleryScale scale(screen,uiZoom);
    if(!lastOpen){positionRequested=true;cursor=0;mouseSettleFrames=2;RefreshCatalog(true);}lastOpen=true;
    Panel(false);if(mouseSettleFrames)--mouseSettleFrames;
}
void CatalogTabs() {
    const auto tabs=LauncherCatalogTabs(library);
    const auto select=[&](const std::string& id) {
        if(catalogCategory!=id){catalogCategory=id;catalogScrollReset=true;}
    };
    if(std::none_of(tabs.begin(),tabs.end(),[&](const auto& tab){return tab.id==catalogCategory;}))select("#weapons");
    if(!binding && !UI::GetIO()->WantTextInput && !UI::IsAnyItemActive() && !UI::IsPopupOpen(nullptr,UI::ImGuiPopupFlags_AnyPopupId)) {
        const bool previous=PadPressed(UI::ImGuiKey_GamepadL1,false),next=PadPressed(UI::ImGuiKey_GamepadR1,false);
        if(previous!=next)select(LauncherCatalogStep(tabs,catalogCategory,previous?-1:1));
    }
    bool first=true;
    for(const auto& tab:tabs) {
        const auto title=tab.id=="#weapons"?std::string(Tr("Weapons")):tab.name;
        const float width=std::min(UiPx(240.f),UI::CalcTextSize(title.c_str()).x+UI::GetStyle()->FramePadding.x*2.f);
        if(!first) {
            UI::SameLine();
            if(UI::GetCursorPosX()+width>UI::GetWindowWidth()-UI::GetStyle()->WindowPadding.x)UI::NewLine();
        }first=false;
        const bool selected=tab.id==catalogCategory;
        UI::PushID(("Launcher catalog tab "+tab.id).c_str());
        if(selected)UI::PushStyleColor(UI::ImGuiCol_Button,{.55f,.43f,.19f,1.f});
        if(UI::Button(title.c_str(),{width,0}))select(tab.id);
        if(selected)UI::PopStyleColor();
        if(UI::IsItemHovered())UI::SetTooltip("%s",title.c_str());
        UI::PopID();
    }
}
void EditorHelp() {
    UI::TextWrapped("%s",Tr("Place photos in the launcher to switch weapons in game with a shortcut."));
    UI::SameLine();if(UI::Button("?##launcherEditorHelp"))UI::OpenPopup("Launcher editor help");
    UI::SetNextWindowSize({UI::GetIO()->DisplaySize.x*.32f,0},UI::ImGuiCond_Appearing);
    UI::SetNextWindowBgAlpha(1.f);
    if(UI::BeginPopup("Launcher editor help")) {
        UI::TextWrapped("%s",Tr("Click or drag weapon photos to add. Drag in the preview to reorder; right-click or drag back to the left list to remove. Move and resize the preview to save its position."));
        UI::Spacing();UI::TextWrapped("%s",Tr("Click a weapon tab or press LB/RB (L/R) to filter the left list. This does not change launcher pages or placed photos."));
        UI::Spacing();UI::TextWrapped("%s",Tr("Set the launcher shortcut in options. In game, open the launcher and select a photo to switch weapons. With multiple pages, use the arrows or LB/RB (L/R) to change pages."));
        UI::EndPopup();
    }
}
void RenderEditor() {
    if(editorSerial!=studioOpenSerial){editor=false;binding=0;return;}
    captureAllowed=false;ProcessBinding();const auto screen=UI::GetIO()->DisplaySize;ScopedGalleryScale scale(screen,uiZoom);
    UI::SetNextWindowPos({screen.x*.01f,screen.y*.015f},UI::ImGuiCond_Always);
    UI::SetNextWindowSize({screen.x*.55f,screen.y*.97f},UI::ImGuiCond_Always);
    if(uiBackgroundOpacity>=0.f)UI::SetNextWindowBgAlpha(NormalizeUiBackgroundOpacity(uiBackgroundOpacity));
    if(UI::Begin(Tr("Weapon launcher settings"),nullptr,UI::ImGuiWindowFlags_NoResize|UI::ImGuiWindowFlags_NoMove|UI::ImGuiWindowFlags_NoCollapse)) {
        if(UI::Button(Tr("Back"))){editor=false;binding=0;ResetGalleryPadInput("launcher-editor-close");SaveIfDue(true);}
        PageTabs();
        EditorHelp();
        CatalogTabs();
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
        if(KeyConflict(settings.key,settings.modifiers,settings.keySub) || PadConflict(settings.pad,settings.padSub))UI::TextWrapped("%s",Tr("Launcher key conflicts with an existing Outfit Gallery binding."));
        std::string chord;
        if(settings.modifiers&HotkeyChord::Ctrl)chord+="Ctrl + ";if(settings.modifiers&HotkeyChord::Shift)chord+="Shift + ";if(settings.modifiers&HotkeyChord::Alt)chord+="Alt + ";
        UI::PushID("Launcher keyboard bindings");
        if(UI::Button((std::string(Tr("Keyboard"))+": "+chord+KeyLabel(settings.key)).c_str()))binding=1;
        UI::SameLine();if(UI::Button(Tr("Disable keyboard"))){settings.key=0;settings.modifiers=0;Changed();}
        UI::SameLine(0.f,UI::GetStyle()->ItemSpacing.x*3.f);if(UI::Button((std::string(Tr("Subkey"))+": "+KeyLabel(settings.keySub)).c_str()))binding=3;
        UI::SameLine();if(UI::Button(Tr("Clear subkey"))){captured=3u<<16;ProcessBinding();}
        UI::PopID();
        UI::PushID("Launcher gamepad bindings");
        if(UI::Button((std::string(Tr("Gamepad"))+": "+PadLabel(settings.pad)).c_str()))binding=2;
        UI::SameLine();if(UI::Button(Tr("Disable gamepad"))){settings.pad=0;Changed();}
        UI::SameLine(0.f,UI::GetStyle()->ItemSpacing.x*3.f);if(UI::Button((std::string(Tr("Subkey"))+": "+Tr(PadLabel(settings.padSub).c_str())).c_str()))binding=4;
        UI::SameLine();if(UI::Button(Tr("Clear subkey"))){captured=4u<<16;ProcessBinding();}
        UI::PopID();
        if(binding)UI::TextWrapped("%s",Tr("Press a key or button. Escape cancels. Choose an unused binding."));
        if(UI::SliderFloat(Tr("Gamepad hold duration"),&settings.hold,0.f,3.f,"%.1f s"))Changed();
        if(UI::Checkbox(Tr("Close after selecting a weapon"),&settings.closeAfter))Changed();
        bool clearMagic=clearUnspecifiedSpells.load();
        if(UI::Checkbox(Tr("Unequip spells outside the weapon set"),&clearMagic)) {clearUnspecifiedSpells=clearMagic;SaveSettingsIfDue(true);}
        if(UI::IsItemHovered())UI::SetTooltip("%s",Tr("On by default. When selecting a weapon set manually or in the launcher, clear spells from hands not specified by the set. OFF keeps those spells. Does not forget or dispel magic, change unregistered shouts/powers, or affect automatic weapon changes."));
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
        {std::scoped_lock lock(messageMutex);if(!message.empty())UI::TextWrapped("%s",StatusText(message).c_str());}
        UI::Separator();RefreshCatalog();
        std::vector<const Preset*> visibleCatalog;
        for(const auto& preset:catalog)if(LauncherCatalogContains(library,catalogCategory,preset))visibleCatalog.push_back(&preset);
        if(UI::BeginChild("Launcher weapon catalog",{0,0},0)) {
            if(catalogScrollReset){UI::SetScrollY(0);catalogScrollReset=false;}
            const int columns=settings.catalogColumns;
            const float gap=UiPx(8.f),width=std::max(24.f,(UI::GetContentRegionAvail().x-gap*(columns-1))/columns);const auto origin=UI::GetCursorPos();
            const float scroll=UI::GetScrollY(),viewport=UI::GetWindowHeight();
            for(std::size_t i=0;i<visibleCatalog.size();++i) {
                const float row=origin.y+(i/columns)*(width+gap);if(row+width<scroll || row>scroll+viewport)continue;
                const auto& p=*visibleCatalog[i];UI::PushID(p.photo.c_str());
                UI::SetCursorPos({origin.x+(i%columns)*(width+gap),row});
                if(Photo(p,width,width,false,false) && writable && std::find(LauncherPhotos(settings).begin(),LauncherPhotos(settings).end(),p.photo)==LauncherPhotos(settings).end() && LauncherInsert(settings,p.photo))Changed();
                if(writable)Source(p.photo);UI::PopID();
            }
            UI::SetCursorPos({origin.x,origin.y+((visibleCatalog.size()+columns-1)/columns)*(width+gap)});UI::Dummy({1,1});
            CatalogRemovalTarget();
        }UI::EndChild();
    }UI::End();if(editor)Panel(true);
}
}
