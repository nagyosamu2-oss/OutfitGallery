bool RenderUpgradeChoice() {
    if(!NeedsUpgradePrompt())return false;
    static unsigned serial{};static int selected{};static bool pendingSkip{};
    if(serial!=studioOpenSerial.load()){serial=studioOpenSerial.load();selected=defaultUpgradeReproduction.load()?0:1;pendingSkip=skipUpgradePrompt.load();}
    if(PadPressed(UI::ImGuiKey_GamepadDpadUp,false) || PadPressed(UI::ImGuiKey_GamepadLStickUp,false))selected=MoveFirstUseSelection(selected,-1);
    if(PadPressed(UI::ImGuiKey_GamepadDpadDown,false) || PadPressed(UI::ImGuiKey_GamepadLStickDown,false))selected=MoveFirstUseSelection(selected,1);
    if(selected>=3 && (PadPressed(UI::ImGuiKey_GamepadDpadLeft,false) || PadPressed(UI::ImGuiKey_GamepadDpadRight,false)))selected=selected==3?4:3;
    for(int n=0;n<2;++n) {
        if(n)UI::SameLine();
        const bool current=language==n;
        if(current)UI::PushStyleColor(UI::ImGuiCol_Button,UI::ImVec4{.55f,.43f,.19f,1.f});
        const bool clicked=UI::Button(n==0?"English###firstUseEnglish":"日本語###firstUseJapanese");
        if(current)UI::PopStyleColor();
        if(galleryPadPointer && selected==n+3)UI::ImDrawListManager::AddRect(UI::GetWindowDrawList(),UI::GetItemRectMin(),UI::GetItemRectMax(),0xFF30C8FF,0,0,UiPx(3.f));
        if(clicked || (selected==n+3 && PadPressed(UI::ImGuiKey_GamepadFaceDown,false))) {
            language=n;SaveSettingsIfDue(true);framePadEdges=framePadRepeat=0;UI::ClearActiveID();
        }
    }
    UI::Spacing();UI::TextUnformatted(Tr("Choose outfit reproduction"));UI::Separator();
    UI::TextWrapped("%s",Tr("When generating missing equipment, reproduce the saved smithing improvements and custom enchantments?"));
    UI::TextWrapped("%s",Tr("Owned items keep their existing properties. You can change this later in Options. Save your game to remember this choice."));
    UI::TextWrapped("%s",Tr("Weapons and shields reproduce smithing only; custom weapon enchantments are not restored."));
    UI::Spacing();
    UI::Checkbox(Tr("Skip first-use confirmation"),&pendingSkip);
    if(UI::IsItemHovered())UI::SetTooltip("%s",Tr("For new saves without a choice, use the configured default without asking. Existing saves keep their choice."));
    if(galleryPadPointer && selected==2)UI::ImDrawListManager::AddRect(UI::GetWindowDrawList(),UI::GetItemRectMin(),UI::GetItemRectMax(),0xFF30C8FF,0,0,UiPx(3.f));
    if(selected==2 && PadPressed(UI::ImGuiKey_GamepadFaceDown,false))pendingSkip=!pendingSkip;
    // Commit skip together with the explicit answer; enabling it here must not
    // auto-resolve the pending choice from the game thread before confirmation.
    UI::Spacing();bool answered=false;
    for(int n=0;n<2;++n) {
        const bool clicked=UI::Button(Tr(n==0?"Reproduce saved upgrades":"Reproduce outfits only"));
        if(galleryPadPointer && selected==n)UI::ImDrawListManager::AddRect(UI::GetWindowDrawList(),UI::GetItemRectMin(),UI::GetItemRectMax(),0xFF30C8FF,0,0,UiPx(3.f));
        if(clicked || (selected==n && PadPressed(UI::ImGuiKey_GamepadFaceDown,false))) {
            const bool enabled=n==0;ChooseUpgradeMode(enabled);defaultUpgradeReproduction=enabled;skipUpgradePrompt=pendingSkip;SaveSettingsIfDue(true);answered=true;break;
        }
    }
    UI::Spacing();UI::Separator();UI::TextUnformatted(Tr("Menu Framework settings for a clear preview"));
    UI::TextWrapped("%s",Tr("When Blur Background is ON, it can blur the character preview. Turn it OFF in SKSE Menu Framework Settings (recommended)."));
    UI::TextWrapped("%s",Tr("Turn OFF Freeze Time (recommended) to let animations and hair physics run. Use this tool's pause button or double-click the preview to pause or resume."));
    UI::TextWrapped("%s",Tr("These are Menu Framework settings shared with other menus. Outfit Gallery does not change them automatically."));
    // User-supplied settings example, shown only in the spare space. No widget
    // or focus target is added; preserve the original image's full aspect ratio.
    if(!answered) {
        UI::Spacing();
        const auto available=UI::GetContentRegionAvail();
        constexpr float aspect=1162.f/717.f;
        const float width=std::max(0.f,std::min({available.x,UiPx(800.f),(available.y-UI::GetStyle()->WindowPadding.y)*aspect}));
        if(width/aspect>=UiPx(80.f)) {
            if(auto* image=LoadPortraitView("Data/SKSE/Plugins/OutfitGallery/Setup-MenuFramework.jpg"))
                UI::Image(image,{width,width/aspect});
        }
    }
    if(answered) {framePadEdges=framePadRepeat=0;UI::ClearActiveID();}
    return true; // consume the answer frame; never apply an outfit on the same input
}
