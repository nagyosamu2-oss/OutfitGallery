// Pose-only metadata. Render-thread storage; native animation ownership stays in PosePresets.
bool posePanelOpening=true;
PosePanelNotice poseNotice;
const char* poseGuide="Click a photo to play. Right-click for details or retake. Drag photos to tabs or Trash. Right-click a tab to rename or add one.";
PoseTabs::Data poseTabs;
bool poseTabsLoaded{},poseTabsWritable=true;
std::string poseTab="1",poseTabError;
bool CommitPoseTabs(PoseTabs::Data next,const std::vector<PosePresets::Entry>& saved) {
    if(!poseTabsWritable)return false;
    poseNotice.BeginAction();
    std::set<std::string> live;for(const auto& entry:saved)live.insert(PoseTabs::Key(entry));
    std::erase_if(next.labels,[&](const auto& row){return !live.contains(row.first);});
    try{PoseTabs::NormalizeOrder(next,saved);PoseTabs::Write(next);poseTabs=std::move(next);poseTabError.clear();return true;}
    catch(const std::exception& e){poseTabError=e.what();return false;}
}

void RequestPoseFromPanel(PosePresets::Action action,std::size_t index=0,std::string source={}){poseNotice.BeginAction();PosePresets::Request(action,index,std::move(source));}
void RenderPosePresetButton(float side) {
    const bool opened=showPosePresets;
    if(opened)UI::PushStyleColor(UI::ImGuiCol_Button,{.55f,.43f,.19f,1.f});
    if(UI::Button("P##posePresets",{side,side})) {
        showPosePresets=!opened;
        if(!opened){showPhotoLighting=false;posePanelOpening=true;}
    }
    if(opened)UI::PopStyleColor();
    if(UI::IsItemHovered())UI::SetTooltip("%s",Tr("Pose presets"));
}
// Text-free buttons keep the triangles centered at every font scale.
bool RenderPoseStepButton(bool next) {
    const float side=UI::GetFrameHeight();
    const bool pressed=UI::Button(next?"##poseNext":"##posePrevious",{side,side});
    const auto a=UI::GetItemRectMin();const auto color=UI::GetColorU32(UI::ImGuiCol_Text);
    const float tip=next?.72f:.28f,base=next?.30f:.70f;
    UI::ImDrawListManager::AddTriangleFilled(UI::GetWindowDrawList(),{a.x+side*tip,a.y+side*.50f},{a.x+side*base,a.y+side*.24f},{a.x+side*base,a.y+side*.76f},color);
    if(UI::IsItemHovered())UI::SetTooltip("%s",Tr(next?"Next pose":"Previous pose"));
    return pressed;
}
void RenderPosePresetPanel() {
    auto snapshot=PosePresets::Read();
    if(!poseTabsLoaded){poseTabsLoaded=true;try{poseTabs=PoseTabs::Read();}catch(const std::exception& e){poseTabsWritable=false;poseTabError=e.what();}}
    static std::string registrationTab="1";
    static std::set<std::string> known;
    static bool knownInitialized{};
    if(knownInitialized)for(const auto& entry:snapshot.saved)if(!known.contains(PoseTabs::Key(entry))){auto next=poseTabs;PoseTabs::Move(next,entry,registrationTab);CommitPoseTabs(std::move(next),snapshot.saved);}
    known.clear();for(const auto& entry:snapshot.saved)known.insert(PoseTabs::Key(entry));knownInitialized=true;
    if(posePanelOpening){poseNotice.Open(snapshot.message);posePanelOpening=false;}
    poseNotice.Observe(snapshot.message);
    static std::optional<PosePresets::Entry> deleting;
    bool openDelete=false,openEmptyTrash=false;
    static std::vector<PosePresets::Entry> emptyTrash;
    UI::BeginDisabled(saveBusy);
    const auto heading=UI::GetCursorScreenPos();
    const float headingWidth=UI::GetContentRegionAvail().x,headingHeight=UI::GetFrameHeight();
    UI::ImDrawListManager::AddRectFilled(UI::GetWindowDrawList(),heading,
        {heading.x+headingWidth,heading.y+headingHeight},UI::GetColorU32(UI::ImGuiCol_Header),0,0);
    UI::BeginGroup();UI::AlignTextToFramePadding();UI::TextUnformatted(Tr("Pose presets"));
    UI::SetCursorScreenPos({heading.x+std::max(0.f,headingWidth-headingHeight*2.f-UI::GetStyle()->ItemSpacing.x),heading.y});
    if(UI::Button("?##poseHelp",{headingHeight,headingHeight}))UI::OpenPopup("##poseHelpPopup");
    if(UI::IsItemHovered())UI::SetTooltip("%s",Tr("Pose help"));
    UI::SetCursorScreenPos({heading.x+std::max(0.f,headingWidth-headingHeight),heading.y});
    const bool closeHeading=UI::Button("X##closePosePanelTitle",{headingHeight,headingHeight});
    if(UI::IsItemHovered())UI::SetTooltip("%s",Tr("Close pose panel"));
    UI::EndGroup();UI::EndDisabled();
    if(closeHeading){showPosePresets=false;return;}
    if(UI::BeginPopup("##poseHelpPopup")){
        UI::PushTextWrapPos(UI::GetCursorPosX()+UI::GetFontSize()*30.f);
        UI::TextWrapped("%s",Tr("Choose a pose mod or All, then use Random or the triangles to browse. Register current pose saves it with a photo."));
        UI::Separator();UI::TextWrapped("%s",Tr(poseGuide));UI::TextWrapped("%s",Tr("Drag photos onto another photo to reorder. Right-click Trash to empty it."));UI::PopTextWrapPos();UI::EndPopup();
    }
    UI::BeginDisabled(saveBusy || snapshot.busy || verificationTicks.load()!=0 || photoRetakeActive);
    const float playbackRight=UI::GetCursorScreenPos().x+UI::GetContentRegionAvail().x;
    static std::string randomSource;
    const auto chosen=std::find_if(snapshot.randomSources.begin(),snapshot.randomSources.end(),[&](const auto& source){return source.id==randomSource;});
    if(chosen==snapshot.randomSources.end())randomSource.clear();
    UI::SetNextItemWidth(std::min(UiPx(260.f),UI::GetContentRegionAvail().x*.35f));
    if(UI::BeginCombo(Label("Pose mod"),randomSource.empty()?Tr("All pose mods"):randomSource.c_str())){
        if(UI::Selectable(Tr("All pose mods"),randomSource.empty())){randomSource.clear();poseNotice.BeginAction();}
        for(const auto& source:snapshot.randomSources){
            const auto label=source.id+" ("+std::to_string(source.count)+")";
            if(UI::Selectable(label.c_str(),source.id==randomSource)){randomSource=source.id;poseNotice.BeginAction();}
        }UI::EndCombo();
    }
    UI::SameLine();UI::BeginDisabled(snapshot.randomSources.empty());
    if(UI::Button(Label("Random pose")))RequestPoseFromPanel(PosePresets::Action::Random,0,randomSource);
    UI::SameLine();if(RenderPoseStepButton(false))RequestPoseFromPanel(PosePresets::Action::Previous,0,randomSource);
    UI::SameLine();if(RenderPoseStepButton(true))RequestPoseFromPanel(PosePresets::Action::Next,0,randomSource);
    UI::EndDisabled();
    if(UI::GetItemRectMax().x+UI::GetStyle()->ItemSpacing.x*2.f+UiPx(180.f)<=playbackRight)UI::SameLine(0,UI::GetStyle()->ItemSpacing.x*2.f);
    UI::AlignTextToFramePadding();UI::TextWrapped("%s: %s",Tr("Current pose"),snapshot.playingPoseName.empty()?"--":snapshot.playingPoseName.c_str());
    UI::BeginDisabled(!snapshot.writable);
    if(UI::Button(Label("Register current pose"))){registrationTab=poseTab=="#trash"?"1":poseTab;RequestPoseFromPanel(PosePresets::Action::Save);}
    if(UI::IsItemHovered())UI::SetTooltip("%s",Tr("Detect the current supported pose and register it with an example photo."));
    UI::EndDisabled();UI::SameLine();UI::BeginDisabled(!snapshot.owned);
    if(UI::Button(Label("Stop pose")))RequestPoseFromPanel(PosePresets::Action::Stop);
    UI::EndDisabled();
    const float toolbarWidth=UI::GetContentRegionAvail().x;
    const float toolbarRight=UI::GetCursorScreenPos().x+toolbarWidth;
    auto place=[&](float width,float gap){if(UI::GetItemRectMax().x+gap+width<=toolbarRight)UI::SameLine(0,gap);};
    auto accept=[&](const std::string& tab){
        UI::BeginDisabled(!poseTabsWritable || !snapshot.writable);
        if(UI::BeginDragDropTarget()){
            if(const auto* payload=UI::AcceptDragDropPayload("OG_POSE_CARD"))if(payload->Data && payload->DataSize>1 && payload->DataSize<=1201 && static_cast<const char*>(payload->Data)[payload->DataSize-1]=='\0'){
                const std::string key(static_cast<const char*>(payload->Data),payload->DataSize-1);
                auto found=std::find_if(snapshot.saved.begin(),snapshot.saved.end(),[&](const auto& e){return PoseTabs::Key(e)==key;});
                if(found!=snapshot.saved.end()){auto next=poseTabs;PoseTabs::Move(next,*found,tab);if(CommitPoseTabs(std::move(next),snapshot.saved))poseDisplayLayoutChanged=true;}
            }
            UI::EndDragDropTarget();
        }UI::EndDisabled();
    };
    const auto tabRows=poseTabs.tabs;static char tabName[128]{};static std::string editingTab;
    for(std::size_t n=0;n<tabRows.size();++n){
        const auto& tab=tabRows[n];const std::string caption=(tab.name=="Tab 1" || tab.name=="Tab 2")?Tr(tab.name.c_str()):tab.name;
        const float width=std::min(toolbarWidth,UI::CalcTextSize(caption.c_str()).x+UI::GetStyle()->FramePadding.x*2);
        place(width,UI::GetStyle()->ItemSpacing.x*(n?1.f:3.f));UI::PushID(tab.id.c_str());
        if(poseTab==tab.id)UI::PushStyleColor(UI::ImGuiCol_Button,{.55f,.43f,.19f,1.f});
        const bool clicked=UI::Button(caption.c_str(),{width,0});if(poseTab==tab.id)UI::PopStyleColor();
        if(clicked){poseTab=tab.id;poseDisplayLayoutChanged=true;poseNotice.BeginAction();}
        accept(tab.id);
        if(UI::BeginPopupContextItem("##poseTabActions")){
            poseNotice.BeginAction();
            if(editingTab!=tab.id){editingTab=tab.id;strcpy_s(tabName,tab.name.c_str());}
            UI::BeginDisabled(!poseTabsWritable || !snapshot.writable);
            UI::InputText(Label("Tab name"),tabName,sizeof(tabName));
            UI::BeginDisabled(!PoseTabs::ValidName(tabName));
            if(UI::Button(Label("Rename pose tab"))){
                auto next=poseTabs;PoseTabs::Rename(next,tab.id,tabName);if(CommitPoseTabs(std::move(next),snapshot.saved)){editingTab.clear();UI::CloseCurrentPopup();}
            }
            UI::EndDisabled();
            UI::BeginDisabled(poseTabs.tabs.size()>=12);
            if(UI::Button(Label("Create tab"))){auto next=poseTabs;auto id=PoseTabs::Add(next,std::string(Tr("Tab"))+" "+std::to_string(next.tabs.size()+1));if(CommitPoseTabs(std::move(next),snapshot.saved)){poseTab=id;poseDisplayLayoutChanged=true;UI::CloseCurrentPopup();}}
            UI::EndDisabled();UI::EndDisabled();UI::EndPopup();
        }UI::PopID();
    }
    const float trashSize=UI::GetFrameHeight();place(trashSize,UI::GetStyle()->ItemSpacing.x);
    if(poseTab=="#trash")UI::PushStyleColor(UI::ImGuiCol_Button,{.55f,.43f,.19f,1.f});
    const bool trashClicked=UI::Button("##poseTrash",{trashSize,trashSize});if(poseTab=="#trash")UI::PopStyleColor();
    if(trashClicked){poseTab="#trash";poseDisplayLayoutChanged=true;poseNotice.BeginAction();}
    const auto trashMin=UI::GetItemRectMin();auto* trashDraw=UI::GetWindowDrawList();const float u=trashSize/24.f,x=trashMin.x,y=trashMin.y;const auto color=UI::GetColorU32(UI::ImGuiCol_Text);
    UI::ImDrawListManager::AddRect(trashDraw,{x+7*u,y+8*u},{x+17*u,y+20*u},color,0,0,2.f);
    UI::ImDrawListManager::AddLine(trashDraw,{x+5*u,y+6*u},{x+19*u,y+6*u},color,2.f);
    UI::ImDrawListManager::AddLine(trashDraw,{x+9*u,y+3*u},{x+15*u,y+3*u},color,2.f);
    for(int k:{10,14})UI::ImDrawListManager::AddLine(trashDraw,{x+k*u,y+10*u},{x+k*u,y+18*u},color,1.5f);
    if(UI::IsItemHovered())UI::SetTooltip("%s",Tr("Trash"));accept("#trash");
    if(UI::BeginPopupContextItem("##poseTrashActions")){
        poseNotice.BeginAction();
        const bool hasTrash=std::any_of(snapshot.saved.begin(),snapshot.saved.end(),[&](const auto& entry){return PoseTabs::Get(poseTabs,entry).deleted;});
        UI::BeginDisabled(!hasTrash || !poseTabsWritable || !snapshot.writable);
        if(UI::Button(Label("Empty Trash"))){emptyTrash.clear();for(const auto& entry:snapshot.saved)if(PoseTabs::Get(poseTabs,entry).deleted)emptyTrash.push_back(entry);openEmptyTrash=!emptyTrash.empty();UI::CloseCurrentPopup();}
        UI::EndDisabled();UI::EndPopup();
    }
    if(!poseTabError.empty())UI::TextWrapped("%s",poseTabError.c_str());
    const bool routine=snapshot.message=="Changing pose..." || snapshot.message=="Saved pose is playing." || snapshot.message=="Random pose is playing. Register it if you like.";
    if(poseNotice.guide && snapshot.writable)UI::TextWrapped("%s",Tr(poseGuide));
    if(!snapshot.message.empty() && !routine && (poseNotice.status || !snapshot.writable))UI::TextWrapped("%s",Tr(snapshot.message.c_str()));
    if(UI::CollapsingHeader(Label("Pose diagnostics"))) {
        if(UI::Button(Label("Refresh pose diagnostics")))RequestPoseFromPanel(PosePresets::Action::Inspect);
        for(const auto& row:snapshot.references) {
            UI::TextWrapped("%s: %s",Tr("Original animation path"),row.original.c_str());
            if(!row.path.empty())UI::TextWrapped("%s: %s",Tr("Runtime animation path"),row.path.c_str());
            UI::TextWrapped("%s",Tr(PosePresets::ReferenceStatusText(row.status)));
        }
        UI::TextWrapped("%s",Tr("Diagnostic only. Runtime references cannot be registered or replayed in this trial."));
    }
    static std::optional<PosePresets::Entry> selected;
    static unsigned serial=~0u;static std::size_t previousCount{};
    if(serial!=studioOpenSerial.load()){serial=studioOpenSerial.load();selected.reset();previousCount=snapshot.saved.size();}
    if(snapshot.saved.size()>previousCount)selected=snapshot.saved.back();
    previousCount=snapshot.saved.size();
    const auto cards=PoseTabs::Ordered(poseTabs,snapshot.saved,poseTab);
    if(UI::BeginChild("PosePresets",{0,std::max(UiPx(80.f),UI::GetContentRegionAvail().y)},false,
        UI::ImGuiWindowFlags_NoNavInputs|UI::ImGuiWindowFlags_AlwaysVerticalScrollbar)) {
        if(poseDisplayLayoutChanged){UI::SetScrollY(0);poseDisplayLayoutChanged=false;}
        const auto screen=uiLayoutScreen;
        const auto layout=MakeThumbnailLayout(UI::GetContentRegionAvail().x,screen.x,screen.y,poseDisplay.columns,poseDisplay.portrait,uiFrameScale);
        thumbnailVisibleWidth=layout.uvRight-layout.uvLeft;
        const int columns=ThumbnailColumns(poseDisplay.columns,poseDisplay.portrait);
        const float stepY=layout.height+UiPx(16.f),origin=UI::GetCursorPosY();
        const int rows=(static_cast<int>(cards.size())+columns-1)/columns;
        const int first=std::clamp(static_cast<int>(UI::GetScrollY()/stepY)-1,0,rows);
        const int last=std::min(rows,first+static_cast<int>(UI::GetWindowHeight()/stepY)+4);
        if(cards.empty())UI::TextUnformatted(Tr(poseTab=="#trash"?"Trash is empty.":"No saved poses yet."));
        for(int row=first;row<last;++row)for(int col=0;col<columns;++col) {
            const auto card=static_cast<std::size_t>(row*columns+col);if(card>=cards.size())break;const auto i=cards[card];
            const auto& entry=snapshot.saved[i];
            UI::SetCursorPos({UiPx(8.f)+col*layout.stepX,origin+row*stepY});UI::PushID(static_cast<int>(i));
            const auto path=PosePhotoPath(entry.photo);void* texture=path.empty()?nullptr:LoadPortraitView(path);
            const bool highlight=selected && PosePresets::SamePose(*selected,entry);
            if(highlight)UI::PushStyleColor(UI::ImGuiCol_Button,{.55f,.43f,.19f,1.f});
            UI::PushStyleVar(UI::ImGuiStyleVar_FramePadding,UI::ImVec2{UiPx(3.f),UiPx(3.f)});
            const bool clicked=texture?UI::ImageButton("##posePhoto",texture,{layout.width,layout.height},{layout.uvLeft,0},{layout.uvRight,1}):
                UI::Button(Tr("No pose photo"),{layout.width+UiPx(6.f),layout.height+UiPx(6.f)});
            UI::PopStyleVar();if(highlight)UI::PopStyleColor();
            const auto a=UI::GetItemRectMin(),b=UI::GetItemRectMax();auto* draw=UI::GetWindowDrawList();
            if(highlight) {
                UI::ImDrawListManager::AddRect(draw,{a.x+UiPx(3.f),a.y+UiPx(3.f)},{b.x-UiPx(3.f),b.y-UiPx(3.f)},0xFF171717,0,0,UiPx(7.f));
                UI::ImDrawListManager::AddRect(draw,{a.x+UiPx(3.f),a.y+UiPx(3.f)},{b.x-UiPx(3.f),b.y-UiPx(3.f)},0xFF70C6E8,0,0,UiPx(4.f));
            }
            const bool hovered=UI::IsItemHovered();
            if(clicked && poseTab!="#trash" && !UI::GetDragDropPayload()){selected=entry;RequestPoseFromPanel(PosePresets::Action::Play,i);}
            if(hovered)UI::SetTooltip("%s",entry.name.c_str());
            if(poseTabsWritable && snapshot.writable && UI::IsMouseDragging(0,std::max(UiPx(36.f),UI::GetIO()->MouseDragThreshold)) && UI::BeginDragDropSource()){
                const auto key=PoseTabs::Key(entry);UI::SetDragDropPayload("OG_POSE_CARD",key.c_str(),key.size()+1);UI::TextUnformatted(entry.name.c_str());
                if(texture)UI::Image(texture,{layout.width*.5f,layout.height*.5f},{layout.uvLeft,0},{layout.uvRight,1});UI::EndDragDropSource();
            }
            if(poseTabsWritable && snapshot.writable && UI::BeginDragDropTarget()){
                if(const auto* payload=UI::AcceptDragDropPayload("OG_POSE_CARD",UI::ImGuiDragDropFlags_AcceptBeforeDelivery|UI::ImGuiDragDropFlags_AcceptNoDrawDefaultRect)){
                    if(payload->Data && payload->DataSize>1 && payload->DataSize<=1201 && static_cast<const char*>(payload->Data)[payload->DataSize-1]=='\0'){
                        const std::string source(static_cast<const char*>(payload->Data),payload->DataSize-1);const auto target=PoseTabs::Key(entry);
                        const bool after=UI::GetIO()->MousePos.x>(a.x+b.x)*.5f;
                        if(source!=target && payload->Preview){const float edge=after?b.x-UiPx(5.f):a.x+UiPx(5.f);UI::ImDrawListManager::AddLine(draw,{edge,a.y+UiPx(5.f)},{edge,b.y-UiPx(5.f)},0xFF171717,UiPx(9.f));UI::ImDrawListManager::AddLine(draw,{edge,a.y+UiPx(5.f)},{edge,b.y-UiPx(5.f)},0xFF70E8FF,UiPx(5.f));}
                        if(payload->Delivery){auto next=poseTabs;if(PoseTabs::Reorder(next,snapshot.saved,poseTab,source,target,after) && CommitPoseTabs(std::move(next),snapshot.saved)){
                            const auto moved=std::find_if(snapshot.saved.begin(),snapshot.saved.end(),[&](const auto& e){return PoseTabs::Key(e)==source;});if(moved!=snapshot.saved.end())selected=*moved;
                        }}
                    }
                }UI::EndDragDropTarget();
            }
            if(UI::BeginPopupContextItem("##poseActions")) {
                poseNotice.BeginAction();
                UI::TextWrapped("%s",entry.name.c_str());if(entry.name!=entry.event)UI::TextUnformatted(entry.event.c_str());UI::Separator();
                UI::BeginDisabled(!snapshot.writable);
                if(poseTab=="#trash"){
                    UI::BeginDisabled(!poseTabsWritable);
                    if(UI::Button(Label("Restore from Trash"))){auto next=poseTabs;PoseTabs::Move(next,entry,PoseTabs::Get(next,entry).tab);CommitPoseTabs(std::move(next),snapshot.saved);UI::CloseCurrentPopup();}
                    UI::EndDisabled();
                    if(UI::Button(Label("Delete pose preset"))){deleting=entry;openDelete=true;UI::CloseCurrentPopup();}
                }else {
                    if(UI::Button(Label("Retake pose photo"))){RequestPoseFromPanel(PosePresets::Action::Photo,i);UI::CloseCurrentPopup();}
                    UI::BeginDisabled(!poseTabsWritable);
                    if(UI::Button(Label("Move to Trash"))){auto next=poseTabs;PoseTabs::Move(next,entry,"#trash");CommitPoseTabs(std::move(next),snapshot.saved);UI::CloseCurrentPopup();}
                    UI::EndDisabled();
                }UI::EndDisabled();
                if(UI::CollapsingHeader(Label("Detected animation files")))UI::TextWrapped("%s",entry.path.c_str());UI::EndPopup();
            }
            UI::PopID();
        }
        if(rows){UI::SetCursorPosY(origin+rows*stepY);UI::Dummy({1,1});}
    }
    UI::EndChild();
    if(openEmptyTrash)UI::OpenPopup("##confirmEmptyPoseTrash");
    if(UI::BeginPopup("##confirmEmptyPoseTrash")){
        UI::PushTextWrapPos(UI::GetCursorPosX()+UI::GetFontSize()*28.f);
        UI::TextWrapped(Tr("Permanently delete %u pose presets and their photos?"),static_cast<unsigned>(emptyTrash.size()));UI::PopTextWrapPos();
        UI::BeginChild("##poseTrashDeleteList",{UI::GetFontSize()*28.f,UI::GetTextLineHeightWithSpacing()*std::min(8.f,static_cast<float>(emptyTrash.size())+1.f)},true);
        for(const auto& entry:emptyTrash)UI::TextUnformatted(entry.name.c_str());UI::EndChild();
        UI::BeginDisabled(emptyTrash.empty() || !snapshot.writable || !poseTabsWritable);
        if(UI::Button(Label("Empty Trash"))){poseNotice.BeginAction();PosePresets::RequestDeleteBatch(emptyTrash);emptyTrash.clear();UI::CloseCurrentPopup();}
        UI::EndDisabled();UI::SameLine();if(UI::Button(Label("Cancel"))){emptyTrash.clear();UI::CloseCurrentPopup();}
        UI::EndPopup();
    }
    if(openDelete)UI::OpenPopup("##confirmDeletePose");
    if(UI::BeginPopup("##confirmDeletePose")){
        if(deleting){UI::TextWrapped("%s",deleting->name.c_str());UI::TextWrapped("%s",Tr("Permanently delete this pose preset and its photo?"));
            if(UI::Button(Label("Delete pose preset"))){auto found=std::find_if(snapshot.saved.begin(),snapshot.saved.end(),[&](const auto& e){return PosePresets::SamePose(e,*deleting);});if(found!=snapshot.saved.end())RequestPoseFromPanel(PosePresets::Action::Delete,std::distance(snapshot.saved.begin(),found));deleting.reset();UI::CloseCurrentPopup();}}
        UI::EndPopup();
    }UI::EndDisabled();
}
