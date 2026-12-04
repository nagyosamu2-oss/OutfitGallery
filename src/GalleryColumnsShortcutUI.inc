// Shared by the main gallery and the editor's photo chooser. Keep release-only
// short-press timing, reserved bindings, column cycle and settings identical.
bool CycleGalleryColumnsWithView(PadInputPolicy::ShortPress& tap,bool available) {
    const bool viewAllowed=available && !SinglePadShortcut(32,autoGamepad,gamepadSubkeys[1]) && capturePads[0]!=32 && capturePads[1]!=32 && capturePads[2]!=32 &&
        (!SinglePadShortcut(32,gamepadHotkey,gamepadSubkeys[0]) || padHoldSeconds.load()>0);
    const auto tapLimit=SinglePadShortcut(32,gamepadHotkey,gamepadSubkeys[0])?static_cast<std::uint64_t>(padHoldSeconds.load()*1000.f):500ull;
    if(!tap.Update(RawPadPressed(32,false),(physicalPadHeld.load()&32)!=0,viewAllowed,GetTickCount64(),tapLimit))return false;
    GalleryColumns()=GalleryColumns()==6?2:GalleryColumns()+1;SaveSettingsIfDue(true);return true;
}
bool ClothingEditorCycleColumns(bool available) {
    static PadInputPolicy::ShortPress tap;static unsigned session=~0u;
    if(session!=studioOpenSerial.load()){session=studioOpenSerial.load();tap.Reset();}
    return CycleGalleryColumnsWithView(tap,available);
}
