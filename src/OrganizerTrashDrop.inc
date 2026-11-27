// Accept only organizer photo drags. Queue the same end-of-frame draft edit as
// the context menu; hovering never mutates the library or changes the filter.
void OrganizerTrashDropTarget(bool enabled,const std::vector<std::string>& visible,
        const std::set<std::string>& selected,std::vector<std::string>& queued) {
    const auto* incoming=UI::GetDragDropPayload();
    if(!enabled || !incoming || std::strcmp(incoming->DataType,"OUTFIT_ORGANIZE")!=0 ||
       !incoming->Data || incoming->DataSize!=sizeof(int))return;
    const auto targets=Organize::TrashTargets(visible,selected);
    if(targets.empty() || !UI::BeginDragDropTarget())return;
    if(const auto* payload=UI::AcceptDragDropPayload("OUTFIT_ORGANIZE",UI::ImGuiDragDropFlags_AcceptBeforeDelivery)) {
        UI::SetTooltip("%s (%u)",Tr("Move to Trash"),static_cast<unsigned>(targets.size()));
        if(payload->Delivery)queued=targets;
    }
    UI::EndDragDropTarget();
}
