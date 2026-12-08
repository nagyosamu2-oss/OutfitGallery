// Manual grid navigation owns the four directions; these directions are not
// the text-list lock/right-panel shortcuts in model-image mode.
void MoveClothingModelGrid(const std::vector<std::size_t>& rows,ClothingEditorPadState& pad,bool allowed,bool sortFrame) {
    if(rows.empty() || !allowed)return;
    auto found=std::find(rows.begin(),rows.end(),pad.row);
    const std::size_t index=found==rows.end()?0:static_cast<std::size_t>(found-rows.begin());
    if(found==rows.end()){pad.row=rows.front();if(pad.area==ClothingPadArea::candidates)pad.focusCandidates=true;}
    const auto pressed=[](UI::ImGuiKey dpad,UI::ImGuiKey stick){return ClothingPickerPad(dpad,true) || ClothingPickerPad(stick,true);};
    const bool left=pressed(UI::ImGuiKey_GamepadDpadLeft,UI::ImGuiKey_GamepadLStickLeft);
    const bool right=pressed(UI::ImGuiKey_GamepadDpadRight,UI::ImGuiKey_GamepadLStickRight);
    const bool up=pressed(UI::ImGuiKey_GamepadDpadUp,UI::ImGuiKey_GamepadLStickUp);
    const bool down=pressed(UI::ImGuiKey_GamepadDpadDown,UI::ImGuiKey_GamepadLStickDown);
    if(pad.area!=ClothingPadArea::candidates)return;
    if(sortFrame)pad.Candidates();
    const int dy=int(down)-int(up),dx=dy?0:int(right)-int(left);
    if(!dx && !dy)return;
    if(const auto target=MoveClothingModelCursor(index,rows.size(),editorModelColumns,dx,dy)) {
        pad.row=rows[*target];pad.Candidates();
    } else pad.Controls();
}
std::optional<std::size_t> RenderClothingModelGrid(const TryOnCustomState& state,const std::vector<std::size_t>& rows,
        ClothingRecentSelection& recent,std::vector<Item>& visible,std::vector<Item>& nearby,ClothingEditorPadState& pad,ClothingHoverPreview& preview,bool allowInput,bool accept,bool lockAccept) {
    std::optional<std::size_t> hovered;
    const auto preferred=pad.row;const bool restoreFocus=pad.focusCandidates && pad.area==ClothingPadArea::candidates && allowInput;
    const float available=UI::GetContentRegionAvail().x;
    const int columns=std::clamp(editorModelColumns,ModelColumnMinimum,ModelColumnMaximum);
    const float side=std::max(32.f,std::floor((available-UI::GetStyle()->ItemSpacing.x*(columns+1))/columns));
    std::size_t firstVisible=rows.size(),lastVisible=rows.size();
    if(UI::BeginTable("ClothingModelGrid",columns)) {
        for(std::size_t index=0;index<rows.size();++index) {
            const auto n=rows[index];
            UI::TableNextColumn();UI::PushID(static_cast<int>(n));
            const auto& item=state.rows[n];const bool worn=state.history.current.selected[n];
            const bool locked=ClothingPartLocked(state.locked,state.history.current.selected,n);
            if(worn) {
                UI::PushStyleColor(UI::ImGuiCol_Button,UI::ImVec4{.25f,.13f,.03f,1.f});
                UI::PushStyleColor(UI::ImGuiCol_ButtonHovered,UI::ImVec4{.4f,.22f,.05f,1.f});
                UI::PushStyleColor(UI::ImGuiCol_ButtonActive,UI::ImVec4{.5f,.28f,.06f,1.f});
            }
            const bool restoring=restoreFocus && n==preferred;
            if(restoring){UI::SetKeyboardFocusHere();UI::NavRestoreHighlightAfterMove();}
            const bool clicked=UI::Button("##modelThumb",{side,side});
            if(worn)UI::PopStyleColor(3);
            const auto a=UI::GetItemRectMin();
            const bool pointed=UI::IsItemHovered();
            const bool onScreen=UI::IsItemVisible();
            if(onScreen){visible.push_back(item);if(firstVisible==rows.size())firstVisible=index;lastVisible=index;}
            auto* view=onScreen?WorldModelThumbnails::View(item):nullptr;
            if(allowInput && !pad.focusRoot && UI::IsItemFocused() && (!restoreFocus || n==preferred)){pad.row=n;pad.area=ClothingPadArea::candidates;}
            // Native focus keeps the card visible at the nearest edge.
            if(pointed && (UI::IsMouseClicked(0) || UI::IsMouseClicked(1)))preview.Input(true,false);
            const bool selectedByPad=preview.padSelection && pad.area==ClothingPadArea::candidates && n==pad.row;
            if(selectedByPad && lockAccept && allowInput) {
                ClothingEditRequest(14,n);recent.Touch(n);pad.row=n;pad.Candidates();preview.Invalidate();
            } else if(((clicked && !preview.padSelection) || (selectedByPad && accept)) && allowInput) {
                ClothingEditRequest(0,n);recent.Touch(n);pad.row=n;
                preview.Invalidate();if(accept)pad.Candidates();
            }
            if(pointed && allowInput) {
                hovered=n;
                if(worn && UI::IsItemClicked(1))ClothingEditRequest(12,n);
                auto tip=item.name+"\n"+item.plugin;
                if(worn)tip+="\n"+std::string(locked?EquipmentText("[ロック] ","[Locked] "):EquipmentText("[装着中] ","[Worn] "));
                UI::SetTooltip("%s",tip.c_str());
            }
            auto* draw=UI::GetWindowDrawList();
            if(view) {
                const float ratio=WorldModelThumbnails::Aspect(item);const float room=std::max(1.f,side-8.f);
                const float width=std::min(room,room*ratio),height=width/ratio;
                const UI::ImVec2 start{a.x+(side-width)*.5f,a.y+(side-height)*.5f};
                UI::ImDrawListManager::AddImage(draw,view,start,{start.x+width,start.y+height},{0,0},{1,1},0xFFFFFFFF);
            } else {
                const auto* text=WorldModelThumbnails::Skipped(item)?EquipmentText("画像なし","No image"):EquipmentText("準備中…","Preparing...");
                UI::ImDrawListManager::AddText(draw,UI::GetFont(),UI::GetFontSize(),{a.x+8.f,a.y+side*.45f},UI::GetColorU32(UI::ImGuiCol_Text),text);
            }
            // Draw status after the image and native hover styling. Equipment
            // state remains orange even when the pointer/focus is on the card.
            if(worn) {
                UI::ImDrawListManager::AddRect(draw,a,{a.x+side,a.y+side},0xFF2699FF,0,0,3.f);
                // A small font-independent square leaves the model unobscured.
                const float mark=std::floor(std::min(side-12.f,UI::GetFontSize()*.75f+8.f));
                const UI::ImVec2 end{a.x+side-4,a.y+side-4},start{end.x-mark,end.y-mark};
                UI::ImDrawListManager::AddRectFilled(draw,start,end,0xFF2699FF,0,0);
                const float stroke=std::max(1.5f,mark*.075f);
                const auto at=[&](float x,float y){return UI::ImVec2{start.x+mark*x,start.y+mark*y};};
                if(locked) {
                    UI::ImDrawListManager::AddCircle(draw,at(.5f,.38f),mark*.22f,0xFF101010,20,stroke);
                    UI::ImDrawListManager::AddRectFilled(draw,at(.22f,.4f),at(.78f,.83f),0xFF101010,0,0);
                    UI::ImDrawListManager::AddLine(draw,at(.5f,.55f),at(.5f,.71f),0xFF2699FF,stroke);
                } else {
                    UI::ImDrawListManager::AddLine(draw,at(.2f,.51f),at(.42f,.72f),0xFF101010,stroke);
                    UI::ImDrawListManager::AddLine(draw,at(.42f,.72f),at(.8f,.28f),0xFF101010,stroke);
                }
            }
            if(selectedByPad && allowInput) {
                const float inset=worn?6.f:0.f;
                UI::ImDrawListManager::AddRect(draw,{a.x+inset,a.y+inset},{a.x+side-inset,a.y+side-inset},0xFFFFA040,0,0,2.f);
            }
            if(editorModelNameLines>=0) {
                if(worn)UI::PushStyleColor(UI::ImGuiCol_Text,UI::ImVec4{1.f,.6f,.15f,1.f});
                RenderPresetName(item.name,side,editorModelNameLines);
                if(worn)UI::PopStyleColor();
            }
            UI::PopID();
        }
        UI::EndTable();
    }
    for(auto index:ModelThumbnailNearRows(rows.size(),firstVisible,lastVisible,columns))nearby.push_back(state.rows[rows[index]]);
    if(restoreFocus && !accept)pad.focusCandidates=false;
    if(preview.padSelection)return pad.area==ClothingPadArea::candidates && allowInput && std::find(rows.begin(),rows.end(),pad.row)!=rows.end()?std::optional<std::size_t>{pad.row}:std::nullopt;
    return hovered;
}
