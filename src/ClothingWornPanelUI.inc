// Child overlay drawn after the main candidate child; it never changes the
// candidate width and stays in the editor's root window for input/z ordering.
bool ClothingWornPanelHovered(UI::ImVec2 minimum,UI::ImVec2 maximum) {
    const auto mouse=UI::GetIO()->MousePos;
    return mouse.x>=minimum.x && mouse.x<maximum.x && mouse.y>=minimum.y && mouse.y<maximum.y &&
        !UI::IsPopupOpen(nullptr,UI::ImGuiPopupFlags_AnyPopupId) &&
        UI::IsWindowHovered(UI::ImGuiHoveredFlags_RootAndChildWindows|UI::ImGuiHoveredFlags_AllowWhenBlockedByActiveItem);
}
bool RenderClothingWornPanel(const TryOnCustomState& state,const std::vector<std::size_t>& rows,const std::vector<std::size_t>& historyRows,ClothingRecentSelection& recent,UI::ImVec2 minimum,UI::ImVec2 maximum,ClothingEditorPadState& pad,bool ready,bool accept,bool padNavigation) {
    const auto saved=UI::GetCursorScreenPos();
    UI::SetCursorScreenPos(minimum);
    UI::PushStyleColor(UI::ImGuiCol_ChildBg,UI::ImVec4{.035f,.035f,.035f,1.f});
    UI::BeginChild("ClothingWornPanel",{maximum.x-minimum.x,maximum.y-minimum.y},1,0);
    if(pad.focusWorn && ready)UI::SetWindowFocus();
    const bool enteringFromFrame=!pad.worn && padNavigation && UI::IsWindowFocused();
    if(!pad.focusRoot && UI::IsWindowFocused()) {pad.area=ClothingPadArea::worn;if(padNavigation)pad.worn=true;}
    UI::TextUnformatted(EquipmentText("現在の装備ON/OFF","Current equipment ON/OFF"));
    UI::Separator();
    UI::BeginDisabled(tryOnCustomPending || !state.ready || saveBusy || command.load()!=0);
    // Membership/order are captured when this panel opens. Continue recording
    // MRU touches, but apply their ordering/filtering only at the next opening.
    auto preferred=pad.wornRow;bool preferredHistory=pad.wornHistory;
    const auto contains=[&](const auto& list){return std::find(list.begin(),list.end(),preferred)!=list.end();};
    if(!(preferredHistory?contains(historyRows):contains(rows))) {
        // On reopening a part may belong to the other section. Preserve its
        // identity then; check/uncheck while open never transfers its focus.
        if(contains(preferredHistory?rows:historyRows)) {
            preferredHistory=!preferredHistory;
            if(pad.worn)pad.focusWorn=true;
        } else {
            preferredHistory=rows.empty();
            const auto& list=preferredHistory?historyRows:rows;
            if(!list.empty())preferred=list.front();
        }
    }
    bool any=false,modelRequested=false;
    std::size_t mouseModel=state.rows.size(),focusModel=state.rows.size();
    const auto renderRow=[&](std::size_t n,bool history) {
        if(n>=state.rows.size() || n>=state.history.slots.size())return;
        const bool selected=n<state.history.current.selected.size() && state.history.current.selected[n];
        if(!history)any=true;
        UI::PushID(static_cast<int>(n));bool checked=selected;
        const auto label="["+TryOnSlotLabel(state.history.slots[n])+"] "+state.rows[n].name;
        const bool restoring=pad.focusWorn && ready && n==preferred && history==preferredHistory;
        if(restoring)UI::SetKeyboardFocusHere();
        const bool changed=UI::Checkbox((label+(history?"##recentPart":"##wornPart")).c_str(),&checked);
        const bool padToggle=accept && !enteringFromFrame && pad.worn && (restoring || UI::IsItemFocused());
        if((changed && !enteringFromFrame) || padToggle) {
            ClothingEditSetChecked(n,padToggle?!selected:checked);recent.Touch(n);
            if(accept){pad.wornRow=n;pad.wornHistory=history;pad.Worn();}
        }
        if(UI::IsItemFocused()){pad.wornRow=n;pad.wornHistory=history;}
        if(UI::IsItemHovered())mouseModel=n;
        if(UI::IsItemFocused())focusModel=n;
        if(pad.focusWorn && n==pad.wornRow && history==pad.wornHistory)UI::ImDrawListManager::AddRect(UI::GetWindowDrawList(),UI::GetItemRectMin(),UI::GetItemRectMax(),0xFF30C8FF,0,0,2.f);
        UI::PopID();
    };
    for(auto n:rows)renderRow(n,false);
    if(!any)UI::TextWrapped("%s",EquipmentText("現在の見た目に装備はありません","No clothing in the current appearance"));
    UI::Separator();
    UI::TextUnformatted(EquipmentText("選択履歴","Selection history"));
    UI::Separator();
    for(auto n:historyRows)renderRow(n,true);
    if(historyRows.empty())UI::TextWrapped("%s",EquipmentText("選択した未装着の装備がここに残ります","Previously selected unequipped parts appear here"));
    const auto modelRow=mouseModel<state.rows.size()?mouseModel:focusModel;
    if(modelRow<state.rows.size()){WorldModel::Request(state.rows[modelRow],state.session);modelRequested=true;}
    if(pad.focusWorn && ready && !accept)pad.focusWorn=false;
    UI::EndDisabled();UI::EndChild();UI::PopStyleColor();
    UI::SetCursorScreenPos(saved);return modelRequested;
}
