// Renderer-owned metadata editor. No equipment commands or engine record access.
namespace WeaponAssignment {
bool open{},rightFocus=true;
unsigned serial{};
int outfitCursor{},weaponCursor{};
WeaponAssignmentLayout layoutSettings;
std::filesystem::path layoutFile="Data/SKSE/Plugins/OutfitGallery/WeaponAssignmentLayout.txt";
bool revealOutfit{},revealWeapon{};
std::string selected,category,message;
std::set<std::string> relatedPhotos;
std::string relatedPhoto,relatedName,autoRelatedSelection;
std::set<std::string> loaded,used;
std::vector<std::string> retired;
char search[160]{};
void Close() {
    retired.insert(retired.end(),loaded.begin(),loaded.end());loaded.clear();used.clear();
    open=false;selected.clear();message.clear();relatedPhotos.clear();relatedPhoto.clear();relatedName.clear();autoRelatedSelection.clear();
}
void SaveLayout();
void Begin() {
    Close();open=true;rightFocus=true;serial=studioOpenSerial.load();
    bool modesLoaded=false;layoutSettings=ReadWeaponAssignmentLayout(layoutFile,&modesLoaded);
    if(!modesLoaded) {
        // Preserve the old appearance once, then keep both panes independent.
        layoutSettings.outfitPortrait=portraitThumbnails;layoutSettings.weaponPortrait=weaponDisplay.portrait;
        SaveLayout();
    }
    revealOutfit=revealWeapon=true;
    outfitCursor=weaponCursor=0;category.clear();search[0]=0;captureAllowed=false;
    framePadEdges=framePadRepeat=0;
}
void NewFrame() {
    // Closing-frame draw commands still reference their textures until now.
    for(const auto& path:retired)DisposePortraitView(path);
    retired.clear();used.clear();
    if(open && (serial!=studioOpenSerial.load() || autoPanel || photoRetakeActive || studioFollower))Close();
    if(open)captureAllowed=false;
}
void FinishFrame() {
    if(!open)return;
    for(const auto& path:loaded)if(!used.contains(path))retired.push_back(path);
    loaded=used;
}
std::vector<Preset> Catalog() {
    std::vector<Preset> result;
    {std::scoped_lock lock(presetsMutex);result=presets;}
    for(auto& p:result)if(const auto it=library.labels.find(p.photo);it!=library.labels.end() && !it->second.name.empty())p.name=it->second.name;
    // Match the main gallery: photos not yet in saved order come first,
    // keeping their existing newest-first load order. Saved positions follow.
    std::map<std::string,int> ranks;
    for(std::size_t n=0;n<library.order.size();++n)ranks[library.order[n]]=static_cast<int>(n);
    const auto rank=[&](const auto& p){const auto it=ranks.find(p.photo);return it==ranks.end()?-1:it->second;};
    std::stable_sort(result.begin(),result.end(),[&](const auto& a,const auto& b){return rank(a)<rank(b);});
    return result;
}
void Store(const std::string& outfit,const std::string& weapon) {
    if(!libraryWritable)return;
    auto next=library;
    if(!WeaponAssignmentPolicy::Assign(next,Catalog(),outfit,weapon)) {message=Tr("Assignment unavailable. Refresh the gallery.");return;}
    if(CommitLibrary(std::move(next)))message=Tr(weapon.empty()?"Weapon assignment removed.":"Weapon assignment saved.");
    else message=Tr("Could not save assignment. Previous settings kept.");
}
void* Texture(const std::string& photo) {
    const auto path=(std::filesystem::path("Data/SKSE/Plugins/OutfitGallery/Captures")/photo).generic_string();
    used.insert(path);loaded.insert(path);return LoadPortraitView(path);
}
void UV(void* tex,float width,float height,UI::ImVec2& a,UI::ImVec2& b) {
    a={0,0};b={1,1};if(!tex)return;
    Microsoft::WRL::ComPtr<ID3D11Resource> resource;
    static_cast<ID3D11ShaderResourceView*>(tex)->GetResource(resource.GetAddressOf());
    Microsoft::WRL::ComPtr<ID3D11Texture2D> image;D3D11_TEXTURE2D_DESC desc{};
    if(resource && SUCCEEDED(resource.As(&image)))image->GetDesc(&desc);
    if(!desc.Width || !desc.Height)return;
    const float source=float(desc.Width)/desc.Height,target=width/height;
    if(source>target) {const float fraction=target/source;a.x=(1-fraction)*.5f;b.x=1-a.x;}
    else {const float fraction=source/target;a.y=(1-fraction)*.5f;b.y=1-a.y;}
}
float PhotoAspect(void* tex,float fallback) {
    if(!tex)return fallback;
    Microsoft::WRL::ComPtr<ID3D11Resource> resource;
    static_cast<ID3D11ShaderResourceView*>(tex)->GetResource(resource.GetAddressOf());
    Microsoft::WRL::ComPtr<ID3D11Texture2D> image;D3D11_TEXTURE2D_DESC desc{};
    if(resource && SUCCEEDED(resource.As(&image)))image->GetDesc(&desc);
    return desc.Width && desc.Height?float(desc.Width)/desc.Height:fallback;
}
void DrawWholePhoto(void* tex,UI::ImVec2 origin,float width,float height,bool bottomRight=false) {
    const auto fit=FitAssignmentPhoto(width,height,PhotoAspect(tex,width/height),bottomRight);
    UI::ImDrawListManager::AddImage(UI::GetWindowDrawList(),tex,
        {origin.x+fit[0],origin.y+fit[1]},{origin.x+fit[0]+fit[2],origin.y+fit[1]+fit[3]},
        {0,0},{1,1},0xFFFFFFFF);
}
void Move(int& cursor,int count,int columns,bool& moved) {
    if(count==0) {cursor=0;return;}
    cursor=std::clamp(cursor,0,count-1);const int old=cursor;
    if(PadPressed(UI::ImGuiKey_GamepadDpadLeft,true))--cursor;
    if(PadPressed(UI::ImGuiKey_GamepadDpadRight,true))++cursor;
    if(PadPressed(UI::ImGuiKey_GamepadDpadUp,true))cursor-=columns;
    if(PadPressed(UI::ImGuiKey_GamepadDpadDown,true))cursor+=columns;
    cursor=std::clamp(cursor,0,count-1);moved=cursor!=old;
}
void SaveLayout() {
    try {WriteWeaponAssignmentLayout(layoutFile,layoutSettings);}
    catch(...) {message=Tr("Display settings changed. Could not save them.");}
}
void ChangeSort() {
    layoutSettings.registeredFirst=!layoutSettings.registeredFirst;
    outfitCursor=0;revealOutfit=true;SaveLayout();
}
void ChangeColumns(bool weapons,int value) {
    int& columns=weapons?layoutSettings.weapons:layoutSettings.outfits;
    value=std::clamp(value,2,8);if(value==columns)return;
    columns=value;(weapons?revealWeapon:revealOutfit)=true;
    SaveLayout();
}
void ChangeMode(bool weapons,bool portrait) {
    bool& mode=weapons?layoutSettings.weaponPortrait:layoutSettings.outfitPortrait;
    if(mode==portrait)return;
    mode=portrait;(weapons?revealWeapon:revealOutfit)=true;SaveLayout();
}
void ModeControl(bool weapons) {
    const float gap=UiPx(8.f);
    const float normalWidth=UI::CalcTextSize(Tr("Normal")).x+UiPx(24.f);
    const float portraitWidth=UI::CalcTextSize(Tr("Portrait")).x+UiPx(24.f);
    const float right=UI::GetCursorPosX()+UI::GetContentRegionAvail().x;
    const float start=right-normalWidth-portraitWidth-gap;
    // Share a header row when it fits; otherwise use a right-aligned new row.
    if(start>=UI::GetItemRectMax().x-UI::GetWindowPos().x+gap)UI::SameLine();
    UI::SetCursorPosX(std::max(UI::GetCursorPosX(),start));
    for(bool portrait:{false,true}) {
        if(portrait)UI::SameLine(0.f,gap);
        const bool active=(weapons?layoutSettings.weaponPortrait:layoutSettings.outfitPortrait)==portrait;
        if(active)UI::PushStyleColor(UI::ImGuiCol_Button,{.55f,.43f,.19f,1.f});
        const auto label=std::string(Tr(portrait?"Portrait":"Normal"))+(weapons?"##assignmentWeaponMode":"##assignmentOutfitMode");
        if(UI::Button(label.c_str(),{portrait?portraitWidth:normalWidth,0}))ChangeMode(weapons,portrait);
        if(active)UI::PopStyleColor();
    }
}
void ColumnControl(bool weapons) {
    const int columns=weapons?layoutSettings.weapons:layoutSettings.outfits;
    char text[120];std::snprintf(text,sizeof(text),Tr("Photos: %d columns"),columns);
    const auto label=std::string(text)+(weapons?"##weaponColumns":"##outfitColumns");
    if(UI::Button(label.c_str()))ChangeColumns(weapons,columns==8?2:columns+1);
    if(UI::IsItemHovered())UI::SetTooltip("%s",Tr("Click to cycle 2-8 columns. More columns make photos smaller. LT/RT adjusts the focused pane."));
}
void Grid(const std::vector<Preset>& cards,bool weapons) {
    int& cursor=weapons?weaponCursor:outfitCursor;
    const bool focused=rightFocus==weapons;
    const float available=UI::GetContentRegionAvail().x;
    const int columns=weapons?layoutSettings.weapons:layoutSettings.outfits;
    const float gap=UiPx(12.f),width=std::max(UiPx(30.f),(available-gap*(columns-1)-UiPx(12.f))/columns);
    const bool portrait=weapons?layoutSettings.weaponPortrait:layoutSettings.outfitPortrait;
    const float height=width/(portrait?.72f:1.f);
    const float stepX=width+gap,stepY=height+(layoutSettings.showNames?UI::GetTextLineHeightWithSpacing()*2:0.f)+UiPx(16.f);
    bool moved=false;
    if(focused)Move(cursor,static_cast<int>(cards.size()),columns,moved);
    bool& reveal=weapons?revealWeapon:revealOutfit;
    moved=moved||reveal;reveal=false;
    if(cards.empty()) {UI::TextWrapped("%s",Tr(weapons?"No weapon sets registered.":"No outfits match this filter."));return;}
    cursor=std::clamp(cursor,0,static_cast<int>(cards.size())-1);
    float scroll=UI::GetScrollY();const float viewport=UI::GetWindowHeight();
    if(moved) {
        const float y=(cursor/columns)*stepY;
        if(y<scroll)scroll=y;else if(y+stepY>scroll+viewport)scroll=y+stepY-viewport;
        UI::SetScrollY(std::max(0.f,scroll));
    }
    const int rows=(static_cast<int>(cards.size())+columns-1)/columns;
    const int first=std::clamp(static_cast<int>(scroll/stepY)-1,0,rows);
    const int last=std::min(rows,first+static_cast<int>(viewport/stepY)+4);
    const float origin=UI::GetCursorPosY();
    for(int row=first;row<last;++row)for(int col=0;col<columns;++col) {
        const int index=row*columns+col;if(index>=static_cast<int>(cards.size()))break;
        const auto& p=cards[index];UI::PushID(p.photo.c_str());
        UI::SetCursorPos({UiPx(6.f)+col*stepX,origin+row*stepY});
        UI::BeginGroup();
        auto* tex=Texture(p.photo);UI::ImVec2 uv0,uv1;UV(tex,width,height,uv0,uv1);
        UI::PushStyleVar(UI::ImGuiStyleVar_FramePadding,UI::ImVec2{0,0});
        UI::SetNextItemAllowOverlap();
        const bool click=tex && portrait?UI::ImageButton("photo",tex,{width,height},uv0,uv1):UI::Button(tex?"##photo":Tr("Missing photo"),{width,height});
        UI::PopStyleVar();
        const auto a=UI::GetItemRectMin(),b=UI::GetItemRectMax();
        const bool hover=UI::IsItemHovered();
        if(tex && !portrait)DrawWholePhoto(tex,a,width,height);
        if((weapons && selected==p.photo) || (focused && cursor==index))
            UI::ImDrawListManager::AddRect(UI::GetWindowDrawList(),a,b,focused && cursor==index?0xFF30C8FF:0xFF55DFFF,0,0,UiPx(3.f));
        if(weapons && UI::BeginDragDropSource()) {
            UI::SetDragDropPayload("OG_WEAPON_ASSIGN",p.photo.c_str(),p.photo.size()+1);
            UI::TextUnformatted(p.name.c_str());UI::EndDragDropSource();
        }
        if(!weapons && UI::BeginDragDropTarget()) {
            if(const auto* payload=UI::AcceptDragDropPayload("OG_WEAPON_ASSIGN"))
                if(payload->Data && payload->DataSize>1 && payload->DataSize<=241 && static_cast<const char*>(payload->Data)[payload->DataSize-1]=='\0')
                    Store(p.photo,std::string(static_cast<const char*>(payload->Data),payload->DataSize-1));
            UI::EndDragDropTarget();
        }
        bool overBadge=false,clear=false;
        const auto linked=weapons?std::string{}:WeaponAssignmentPolicy::Linked(p,library);
        if(!linked.empty()) {
            const float badgeWidth=width*.50f,badgeHeight=height*.50f,side=std::min(UI::GetFrameHeight(),badgeWidth);
            const UI::ImVec2 badge{b.x-badgeWidth,b.y-badgeHeight};
            const auto mouse=UI::GetIO()->MousePos;
            overBadge=mouse.x>=badge.x && mouse.x<=b.x && mouse.y>=badge.y && mouse.y<=b.y;
            const auto label=library.labels.find(linked);
            const bool visible=label==library.labels.end() || !label->second.deleted;
            UI::SetCursorScreenPos(badge);
            auto* badgeTexture=visible?Texture(linked):nullptr;UV(badgeTexture,badgeWidth,badgeHeight,uv0,uv1);
            if(badgeTexture) {UI::Dummy({badgeWidth,badgeHeight});DrawWholePhoto(badgeTexture,badge,badgeWidth,badgeHeight,true);}
            else UI::TextUnformatted("?");
            const auto badgeFit=FitAssignmentPhoto(badgeWidth,badgeHeight,PhotoAspect(badgeTexture,badgeWidth/badgeHeight),true);
            overBadge=mouse.x>=b.x-badgeFit[2] && mouse.x<=b.x && mouse.y>=b.y-badgeFit[3] && mouse.y<=b.y;
            UI::SetCursorScreenPos({b.x-side,b.y-badgeFit[3]});
            clear=UI::Button("X##unlink",{side,side});
            if(UI::IsItemHovered())UI::SetTooltip("%s",Tr("Remove assignment (keep weapon set)"));
        }
        if(hover && !overBadge)UI::SetTooltip("%s",OutfitPhotoTooltip(p,library).c_str());
        const bool activate=focused && cursor==index && PadPressed(UI::ImGuiKey_GamepadFaceDown,false);
        if(clear || (!weapons && focused && cursor==index && RawPadPressed(16384)))Store(p.photo,"");
        else if((click && !overBadge) || activate) {
            cursor=index;
            if(weapons) {selected=p.photo;rightFocus=false;}
            else {if(!selected.empty())Store(p.photo,selected);else message=Tr("Select a weapon photo on the right first.");}
        }
        if(layoutSettings.showNames) {
        UI::SetCursorScreenPos({a.x,b.y+UiPx(4.f)});
        UI::PushTextWrapPos(UI::GetCursorPosX()+width);
        // Limit labels to two lines; full names and registered hands remain in hover.
        UI::BeginChild("name",{width,UI::GetTextLineHeightWithSpacing()*2},0,UI::ImGuiWindowFlags_NoScrollbar|UI::ImGuiWindowFlags_NoScrollWithMouse|UI::ImGuiWindowFlags_NoNavInputs);
        UI::TextWrapped("%s",p.name.c_str());UI::EndChild();UI::PopTextWrapPos();
        }
        UI::EndGroup();UI::PopID();
    }
    UI::SetCursorPos({0,origin+rows*stepY});UI::Dummy({1,1});
}
void ClearRelatedOrder() {
    relatedPhotos.clear();relatedPhoto.clear();relatedName.clear();outfitCursor=0;revealOutfit=true;
}
void FindRelated(const std::vector<Preset>& catalog,const Preset& weapon) {
    relatedPhotos=WeaponAssignmentPolicy::RelatedPhotos(catalog,weapon,library);
    relatedPhoto=weapon.photo;relatedName=weapon.name;outfitCursor=0;revealOutfit=true;
}
void FollowSelectedWeapon(const std::vector<Preset>& catalog,const Preset* weapon) {
    if(!layoutSettings.autoRelated || autoRelatedSelection==selected)return;
    autoRelatedSelection=selected;
    if(weapon)FindRelated(catalog,*weapon);else ClearRelatedOrder();
}
void Left() {
    captureAllowed=false;
    if(PadPressed(UI::ImGuiKey_GamepadL1,false))rightFocus=false;
    if(PadPressed(UI::ImGuiKey_GamepadR1,false))rightFocus=true;
    if(PadPressed(UI::ImGuiKey_GamepadL2,false))ChangeColumns(rightFocus,(rightFocus?layoutSettings.weapons:layoutSettings.outfits)-1);
    if(PadPressed(UI::ImGuiKey_GamepadR2,false))ChangeColumns(rightFocus,(rightFocus?layoutSettings.weapons:layoutSettings.outfits)+1);
    if(!rightFocus && PadPressed(UI::ImGuiKey_GamepadR3,false))ChangeSort();
    if(PadPressed(UI::ImGuiKey_GamepadFaceRight,false) || UI::IsKeyPressed(UI::ImGuiKey_Escape,false)) {Close();return;}
    UI::TextUnformatted(Tr("Assign weapons to outfits"));
    UI::SameLine();if(UI::Button(Tr("Back"))) {Close();return;}
    ModeControl(false);
    UI::TextWrapped("%s",Tr("Select a weapon, then an outfit, or drag it onto an outfit. Equipment stays unchanged."));
    UI::TextWrapped("%s",Tr("LB/RB: pane  A: select/assign  X: unlink  B: back"));
    if(!message.empty())UI::TextWrapped("%s",message.c_str());
    const auto catalog=Catalog();
    const auto weapon=std::find_if(catalog.begin(),catalog.end(),[](const auto& p){return p.weapons && p.photo==selected && WeaponAssignmentPolicy::Visible(p,library);});
    if(weapon==catalog.end())selected.clear();
    FollowSelectedWeapon(catalog,weapon==catalog.end()?nullptr:&*weapon);
    UI::TextWrapped("%s: %s",Tr("Selected weapon"),weapon==catalog.end()?Tr("None"):weapon->name.c_str());
    ColumnControl(false);
    UI::SameLine();
    bool registeredFirst=layoutSettings.registeredFirst;
    if(UI::Checkbox(Tr("Registered weapons first"),&registeredFirst))ChangeSort();
    if(UI::IsItemHovered())UI::SetTooltip("%s",Tr("Show outfits with registered weapons first. Saved gallery order stays unchanged. R3 in the left pane toggles sorting."));
    const float namesWidth=UI::CalcTextSize(Tr("Show preset names")).x+UI::GetFrameHeight()+UiPx(8.f);
    if(UI::GetWindowWidth()-(UI::GetItemRectMax().x-UI::GetWindowPos().x)>namesWidth+UiPx(24.f))UI::SameLine();
    if(UI::Checkbox(Tr("Show preset names"),&layoutSettings.showNames)) {revealOutfit=revealWeapon=true;SaveLayout();}
    const float findWidth=UI::CalcTextSize(Tr("Find outfits")).x+UiPx(24.f);
    if(UI::GetWindowWidth()-(UI::GetItemRectMax().x-UI::GetWindowPos().x)>findWidth+UiPx(24.f))UI::SameLine();
    UI::BeginDisabled(weapon==catalog.end());
    if(UI::Button(Tr("Find outfits")) && weapon!=catalog.end()) {
        FindRelated(catalog,*weapon);
    }
    if(UI::IsItemHovered())UI::SetTooltip("%s",Tr("Move outfits sharing the selected weapon's original plugin to the top. Large packs may include other series. This only sorts candidates; assignments stay manual."));
    UI::EndDisabled();
    const float autoWidth=UI::CalcTextSize(Tr("Auto sort by selected weapon")).x+UI::GetFrameHeight()+UiPx(8.f);
    if(UI::GetWindowWidth()-(UI::GetItemRectMax().x-UI::GetWindowPos().x)>autoWidth+UiPx(24.f))UI::SameLine();
    if(UI::Checkbox(Tr("Auto sort by selected weapon"),&layoutSettings.autoRelated)) {
        autoRelatedSelection=selected;
        if(layoutSettings.autoRelated && weapon!=catalog.end())FindRelated(catalog,*weapon);
        else ClearRelatedOrder();
        SaveLayout();
    }
    if(UI::IsItemHovered())UI::SetTooltip("%s",Tr("When enabled, changing the selected weapon raises outfits sharing its original plugin. Assignments stay manual. Turning this off or resetting search restores browsing order."));
    if(!relatedPhoto.empty()) {
        UI::TextWrapped(Tr("Related source: %s (%zu candidates)"),relatedName.c_str(),relatedPhotos.size());
        UI::SameLine();if(UI::Button(Tr("Reset search order"))) {
            ClearRelatedOrder();autoRelatedSelection.clear();
            if(layoutSettings.autoRelated){layoutSettings.autoRelated=false;SaveLayout();}
        }
    }
    UI::SetNextItemWidth(UI::GetContentRegionAvail().x*.48f);
    const auto tab=std::find_if(library.categories.begin(),library.categories.end(),[](const auto& c){return c.id==category;});
    if(UI::BeginCombo("##outfitFilter",tab==library.categories.end()?Tr("All"):Tr(tab->name.c_str()))) {
        if(UI::Selectable(Tr("All"),category.empty())) {category.clear();outfitCursor=0;}
        for(const auto& c:library.categories)if(!c.accessories && !c.weapons && UI::Selectable(Tr(c.name.c_str()),category==c.id)){category=c.id;outfitCursor=0;}
        UI::EndCombo();
    }
    UI::SameLine();UI::SetNextItemWidth(-1.f);
    if(UI::InputText("##assignmentSearch",search,sizeof(search)))outfitCursor=0;
    if(UI::IsItemHovered())UI::SetTooltip("%s",Tr("Search outfits"));
    std::vector<Preset> cards;
    for(const auto& p:catalog)if(WeaponAssignmentPolicy::Outfit(p) && WeaponAssignmentPolicy::Visible(p,library)) {
        const auto label=library.labels.find(p.photo);
        if(!category.empty() && (label==library.labels.end() || std::find(label->second.categories.begin(),label->second.categories.end(),category)==label->second.categories.end()))continue;
        if(search[0] && p.name.find(search)==std::string::npos)continue;
        cards.push_back(p);
    }
    WeaponAssignmentPolicy::SortRegisteredFirst(cards,library,layoutSettings.registeredFirst);
    WeaponAssignmentPolicy::SortRelatedFirst(cards,relatedPhotos);
    UI::BeginChild("Assignment outfits",{0,0},0,UI::ImGuiWindowFlags_NoNavInputs);
    UI::BeginDisabled(!libraryWritable);Grid(cards,false);UI::EndDisabled();UI::EndChild();
}
void Right(UI::ImVec2 screen) {
    UI::SetNextWindowPos({screen.x*.535f,screen.y*.015f},UI::ImGuiCond_Always);
    UI::SetNextWindowSize({screen.x*.455f,screen.y*.97f},UI::ImGuiCond_Always);
    UI::SetNextWindowBgAlpha(1.f);
    bool shown=true;
    if(UI::Begin(Label("Weapon assignments"),&shown,UI::ImGuiWindowFlags_NoResize|UI::ImGuiWindowFlags_NoMove|UI::ImGuiWindowFlags_NoCollapse|UI::ImGuiWindowFlags_NoNavInputs)) {
        ColumnControl(true);ModeControl(true);
        UI::TextWrapped("%s",Tr("Choose a weapon photo. X on an outfit removes only its assignment."));
        std::vector<Preset> cards;for(const auto& p:Catalog())if(p.weapons && WeaponAssignmentPolicy::Visible(p,library))cards.push_back(p);
        UI::BeginChild("Assignment weapons",{0,0},0,UI::ImGuiWindowFlags_NoNavInputs);
        UI::BeginDisabled(!libraryWritable);Grid(cards,true);UI::EndDisabled();UI::EndChild();
    }
    UI::End();if(!shown)Close();FinishFrame();
}
}
