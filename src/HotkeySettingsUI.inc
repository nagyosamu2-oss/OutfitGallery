// Shared presentation for Gallery and automatic-outfit shortcuts. Binding
// capture modes and validated persistence stay in the existing input backend.
void StartShortcutBinding(unsigned mode) {bindingMode=mode;bindingDeadline=GetTickCount64()+10000;}
void SaveShortcutEdit(const InputSettings& settings) {
    try{SaveInputSettings(settings);}catch(const std::exception& e){SetStatus(e.what());}
}
std::string PrimaryShortcutLabel(unsigned key,unsigned mods) {
    std::string text;
    if(mods&HotkeyChord::Ctrl)text+="Ctrl + ";
    if(mods&HotkeyChord::Shift)text+="Shift + ";
    if(mods&HotkeyChord::Alt)text+="Alt + ";
    return text+KeyLabel(key);
}
void ShortcutHelp(bool automatic=false) {
    UI::SameLine();if(UI::Button("?##shortcutHelp"))UI::OpenPopup("Shortcut help");
    UI::SetNextWindowSize({UI::GetIO()->DisplaySize.x*.32f,0},UI::ImGuiCond_Appearing);
    UI::SetNextWindowBgAlpha(1.f);
    if(UI::BeginPopup("Shortcut help")) {
        UI::TextWrapped("%s",Tr("Click the current key or button to change it. Subkeys are optional: hold the subkey first, then press the main key."));
        UI::Spacing();UI::TextWrapped("%s",Tr("Hold the subkey before pressing the action key. Using a combination cancels its single-button hold until release. A shared keyboard key activates its single-key action on release."));
        UI::Spacing();UI::TextWrapped("%s",Tr("Supports Ctrl, Shift and Alt combinations. Bind a key alone to remove modifiers. Other mods may still react to the same key."));
        UI::Spacing();UI::TextWrapped("%s",Tr("Short gamepad presses pass through. Another mod may also react during a long press; choose an unused button if needed."));
        UI::Spacing();UI::TextWrapped("%s",Tr(automatic?"Toggle automatic outfit changes ON/OFF. A paused system resumes when switched ON.":"Navigation buttons are reserved. Disable a conflicting capture binding before assigning it."));
        UI::EndPopup();
    }
}
void ShortcutRows(unsigned index) {
    UI::PushID(static_cast<int>(index)+7340);
    const auto current=CurrentInputSettings();
    const auto key=index?current.autoKeyboard:current.keyboard;
    const auto mods=index?current.autoModifiers:current.keyboardModifiers;
    const auto pad=index?current.autoGamepad:current.gamepad;
    UI::PushID("keyboard");
    if(UI::Button((std::string(Tr("Keyboard"))+": "+PrimaryShortcutLabel(key,mods)).c_str()))StartShortcutBinding(index?9:1);
    // Gallery retains its required keyboard entry point; automatic activation
    // may be disabled through the same validated settings path as before.
    if(index) {UI::SameLine();if(UI::Button(Tr("Disable keyboard"))){auto next=current;next.autoKeyboard=0;next.autoModifiers=0;SaveShortcutEdit(next);}}
    UI::SameLine(0.f,UI::GetStyle()->ItemSpacing.x*3.f);
    if(UI::Button((std::string(Tr("Subkey"))+": "+KeyLabel(current.keyboardSubkeys[index])).c_str()))StartShortcutBinding(11+index*2);
    UI::SameLine();if(UI::Button(Tr("Clear subkey"))){auto next=current;next.keyboardSubkeys[index]=0;SaveShortcutEdit(next);}
    UI::PopID();
    UI::PushID("gamepad");
    if(UI::Button((std::string(Tr("Gamepad"))+": "+Tr(PadLabel(pad).c_str())).c_str()))StartShortcutBinding(index?10:2);
    UI::SameLine();if(UI::Button(Tr("Disable gamepad"))){auto next=current;if(index)next.autoGamepad=0;else next.gamepad=0;SaveShortcutEdit(next);}
    UI::SameLine(0.f,UI::GetStyle()->ItemSpacing.x*3.f);
    if(UI::Button((std::string(Tr("Subkey"))+": "+Tr(PadLabel(current.gamepadSubkeys[index]).c_str())).c_str()))StartShortcutBinding(12+index*2);
    UI::SameLine();if(UI::Button(Tr("Clear subkey"))){auto next=current;next.gamepadSubkeys[index]=0;SaveShortcutEdit(next);}
    UI::PopID();
    float seconds=index?autoHoldSeconds.load():padHoldSeconds.load();
    if(UI::SliderFloat(Label("Gamepad hold duration"),&seconds,.4f,3.f,"%.1f s")) {if(index)autoHoldSeconds=seconds;else padHoldSeconds=seconds;}
    if(UI::IsItemDeactivatedAfterEdit())SaveShortcutEdit(CurrentInputSettings());
    UI::PopID();
}
void ShortcutCapturePrompt() {
    if(!bindingMode)return;
    UI::TextWrapped("%s",Tr((bindingMode==1 || bindingMode==9)?"Hold Ctrl, Shift or Alt and press a key, or press a key alone. Escape cancels.":"Press the new key/button. Escape or Cancel stops capture."));
    if(UI::Button(Label("Cancel binding")))bindingMode=0;
}
void RenderHotkeys() {
    UI::TextUnformatted(Tr("Open Gallery"));ShortcutHelp();
    ShortcutRows(0);
    UI::Separator();UI::TextUnformatted(Tr("Photo registration shortcuts"));
    const char* names[]{"Save outfit","Save headgear","Save accessories"};
    for(unsigned n=0;n<3;++n) {
        UI::PushID(static_cast<int>(n)+7400);
        UI::TextUnformatted(Tr(names[n]));UI::SameLine();
        if(UI::Button((std::string(Tr("Keyboard"))+": "+KeyLabel(captureKeys[n])).c_str()))StartShortcutBinding(3+n*2);
        UI::SameLine();if(UI::Button((std::string(Tr("Gamepad"))+": "+Tr(PadLabel(capturePads[n]).c_str())).c_str()))StartShortcutBinding(4+n*2);
        UI::SameLine();if(UI::Button(Tr("Disable"))){auto next=CurrentInputSettings();next.captureKeys[n]=0;next.capturePads[n]=0;SaveShortcutEdit(next);}
        UI::PopID();
    }
    if(UI::Button(Label("Reset capture keys"))){auto next=CurrentInputSettings();next.captureKeys={67,68,87};next.capturePads={32768,16384,64};SaveShortcutEdit(next);}
    ShortcutCapturePrompt();UI::Separator();
}
void RenderAutoHotkeys() {
    UI::PushID("autoHotkeys");
    UI::TextUnformatted(Tr("Automatic outfit shortcut"));ShortcutHelp(true);
    ShortcutRows(1);ShortcutCapturePrompt();UI::PopID();
}
