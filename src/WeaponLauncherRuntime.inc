namespace Launcher {
SKSEMenuFramework::Model::WindowInterface* window{};
std::atomic<bool> opened{},editor{},toggleRequested{},closeRequested{},hasSelection{};
std::atomic<bool> padMode{};
std::atomic<unsigned> key{},modifiers{},pad{},keySub{},padSub{},padEvents{},binding{},captured{},capturedMods{};
std::atomic<float> hold{.8f};std::atomic<bool> closeAfter{true},allowGeneration{true},allowAmmo{};
std::atomic<ULONGLONG> nextAttempt{};
std::mutex requestMutex,messageMutex;
std::string requestedPhoto,message;
WeaponLauncherSettings settings; // renderer-owned after startup loading
const std::filesystem::path file="Data/SKSE/Plugins/OutfitGallery/WeaponLauncher.json";
bool writable=true;ULONGLONG dirty{};
PhotoPause pause;LauncherSelection selection; // game-thread only
LauncherPadGesture openingHold;unsigned openingBlock{},seenInputReset{}; // input-thread only
std::atomic<unsigned> inputReset{};
std::atomic<unsigned> pageCount{1};
void BeginEditor();void RenderEditor();void NewFrame();void __stdcall RenderWindow();
bool KeyConflict(unsigned,unsigned,unsigned=0);bool PadConflict(unsigned,unsigned=0);
void Message(const std::string& value,bool notify=false) {
    {std::scoped_lock lock(messageMutex);if(message==value && !notify)return;message=value;}
    if(notify)ShowStatusNotice(value,true);else SetStatus(value);
}
void PublishKeys(){pageCount=LauncherPageCount(settings);deferredBackTap=0;++subkeyReset;keySub=settings.keySub;padSub=settings.padSub;key=settings.key;modifiers=settings.modifiers;pad=settings.pad;hold=settings.hold;closeAfter=settings.closeAfter;allowGeneration=settings.addMissing;allowAmmo=settings.replenishAmmo;}
void Load() {
    try {
        if(std::filesystem::exists(file)) {
            if(std::filesystem::file_size(file)>launcherMaxSettingsBytes)throw std::runtime_error("Launcher settings too large");
            std::ifstream in(file,std::ios::binary);if(!in)throw std::runtime_error("Could not read launcher settings");
            settings=DecodeLauncherSettings(std::string((std::istreambuf_iterator<char>(in)),{}));
        }
    }catch(const std::exception& e){writable=false;Message(e.what());}
    PublishKeys();
}
void SaveIfDue(bool force=false) {
    if(!writable || !dirty || (!force && GetTickCount64()-dirty<600))return;
    try {
        const auto bytes=EncodeLauncherSettings(settings);std::filesystem::create_directories(file.parent_path());
        auto tmp=file;tmp+=".tmp";
        {std::ofstream out(tmp,std::ios::binary|std::ios::trunc);out.exceptions(std::ios::failbit|std::ios::badbit);out<<bytes;out.close();}
        if(!MoveFileExW(tmp.c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))throw std::runtime_error("Could not save launcher settings");
        dirty=0;
    }catch(const std::exception& e){dirty=0;Message(e.what());}
}
bool Due(){return toggleRequested || closeRequested || opened || (hasSelection && GetTickCount64()>=nextAttempt.load());}
bool Blocking(){return opened || hasSelection;}
void CloseWindow() {
    if(auto* main=RE::Main::GetSingleton())pause.Release(main->GetRuntimeData().freezeTime);
    opened=false;if(window)window->IsOpen=false;
}
void Reset() {
    CloseWindow();selection.Clear();hasSelection=false;toggleRequested=false;closeRequested=false;
    {std::scoped_lock lock(requestMutex);requestedPhoto.clear();}
    editor=false;binding=0;captured=0;padEvents=0;
    ++inputReset;
}
bool Stable(RE::Actor* actor) {
    if(!actor || !actor->Get3D() || actor->IsDead() || actor->IsDisabled() || !actor->GetActorRuntimeData().currentProcess)return false;
    const auto* state=actor->AsActorState();const auto weapon=state->GetWeaponState();
    return !actor->IsAttacking() && !actor->IsInKillMove() && !actor->IsInRagdollState() && !state->IsStaggered() && !state->IsUnconscious() &&
        (weapon==RE::WEAPON_STATE::kDrawn || weapon==RE::WEAPON_STATE::kSheathed);
}
void Tick() {
    if(!Due())return;
    auto* actor=RE::PlayerCharacter::GetSingleton();auto* main=RE::Main::GetSingleton();auto* ui=RE::UI::GetSingleton();
    if(toggleRequested.exchange(false)) {
        if(opened)closeRequested=true;
        else if(!window || active || hasSelection || !actor || !actor->Get3D() || actor->IsDead() || actor->IsDisabled() || !main || !ui || ui->GameIsPaused() ||
            BathingBlocksEquipment(actor) || OStimBlocksAutomatic(actor))Message("Weapon launcher unavailable in the current state.",true);
        else {
            if(!main->GetRuntimeData().freezeTime)pause.Toggle(main->GetRuntimeData().freezeTime);
            opened=true;window->IsOpen=true;padEvents=0;SKSE::log::info("Weapon launcher: game time paused.");
        }
    }
    if(opened && (!window || !window->IsOpen || !actor || !actor->Get3D() || actor->IsDead() || !main || (ui && ui->GameIsPaused())))closeRequested=true;
    std::string chosen;
    {std::scoped_lock lock(requestMutex);chosen=std::move(requestedPhoto);requestedPhoto.clear();}
    if(!chosen.empty() && opened) {
        selection.Choose(std::move(chosen));hasSelection=true;nextAttempt=0;
        if(closeAfter)closeRequested=true;
    }
    if(closeRequested.exchange(false))CloseWindow();
    if(!hasSelection || GetTickCount64()<nextAttempt.load())return;
    if(!actor || !actor->Get3D() || actor->IsDead() || actor->IsDisabled()) {
        selection.Clear();hasSelection=false;Message("Weapon selection cancelled: player unavailable.",true);return;
    }
    const auto result=selection.Poll(GetTickCount64(),opened,Stable(actor) && (!ui || !ui->GameIsPaused()));
    if(result==LauncherSelection::Action::Wait) {
        nextAttempt=GetTickCount64()+100;
        if(opened)Message("Close the launcher to finish the current attack before changing weapons.");
        return;
    }
    if(result==LauncherSelection::Action::Expired){hasSelection=false;Message("Weapon change timed out. Select again when equipment is stable.",true);return;}
    if(result!=LauncherSelection::Action::Apply)return;
    try {
        Preset preset;
        {std::scoped_lock lock(presetsMutex);const auto it=std::find_if(presets.begin(),presets.end(),[&](const auto& p){return p.weapons && p.photo==selection.photo;});
            if(it==presets.end())throw std::runtime_error("Weapon set is no longer available");preset=*it;}
        const auto lib=weaponLinkLibraryCache.Get("Data/SKSE/Plugins/OutfitGallery/Library.json",[](const auto& path){return WeaponLinkSnapshot(ReadLibrary(path));});
        if(lib)if(const auto it=lib->labels.find(preset.photo);it!=lib->labels.end() && it->second.deleted)throw std::runtime_error("Weapon set is in Trash");
        bool removed=false;ApplyWeaponSet(actor,preset,allowGeneration.load(),false,&removed,false,allowAmmo.load());
        CancelOutfitWeaponReturn();CommitWeaponPreview();
        Message(removed?"Launcher: weapons unequipped.":"Launcher: weapon selection applied.");
    }catch(const std::exception& e){Message(e.what(),true);}
    selection.Clear();hasSelection=false;
}
void PadAction(unsigned code) {
    if(code==8192)closeRequested=true;
    else if(code==1 || code==2 || code==4 || code==8 || code==256 || code==512 || code==4096)padEvents.fetch_or(code);
}
bool HandleInput(RE::INPUT_DEVICE device,unsigned code,bool down,bool pressed,float duration,unsigned mods) {
    const auto serial=inputReset.load();if(seenInputReset!=serial){seenInputReset=serial;openingHold={};openingBlock=0;}
    const auto capture=binding.load();
    if(editor && active && capture && down) {
        if(device==RE::INPUT_DEVICE::kKeyboard && code==1){binding=0;return true;}
        if(((capture==1 || capture==3) && device==RE::INPUT_DEVICE::kKeyboard) || ((capture==2 || capture==4) && device==RE::INPUT_DEVICE::kGamepad)) {
            if(capture==1 && HotkeyChord::ModifierForKey(code))return true;
            capturedMods=mods & ~HotkeyChord::ModifierForKey(code);captured=(capture<<16)|code;binding=0;return true;
        }
    }
    if(device==RE::INPUT_DEVICE::kGamepad && openingBlock && openingBlock==code) {
        if(!pressed){openingBlock=0;openingHold={};}
        return true;
    }
    // Once the opening key has been released, shoulders navigate multi-page
    // launchers even when a shoulder is the configured zero-hold hotkey.
    if(opened && pageCount.load()>1 && device==RE::INPUT_DEVICE::kGamepad && (code==256 || code==512)) {
        padMode=true;
        if(PadIsSubkey(code)) {
            const auto bit=SubkeyPadBit(code);if(down)subkeyState.navPending|=bit;
            if(!pressed && (subkeyState.navPending&bit) && !subkeyState.Blocked(false,code))PadAction(code);
        } else if(down)PadAction(code);
        return true;
    }
    if(!active && device==RE::INPUT_DEVICE::kGamepad && pad && code==pad && !PadConflict(pad,padSub) && SubkeyPadMatches(code,padSub)) {
        const auto gesture=openingHold.Update(down,pressed,duration,hold,opened);
        if(gesture==LauncherPadGesture::Event::Toggle){padMode=true;toggleRequested=true;openingBlock=code;}
        else if(gesture==LauncherPadGesture::Event::Tap)PadAction(code);
        return padSub || LauncherConsumePad(opened,gesture);
    }
    if(!active && device==RE::INPUT_DEVICE::kKeyboard && key && code==key && !KeyConflict(key,modifiers,keySub) && SubkeyKeyboardPress(code,keySub,down,pressed) && HotkeyChord::Matches(modifiers.load()|HotkeyChord::ModifierForKey(keySub),SubkeyMods(code,mods & ~HotkeyChord::ModifierForKey(code)))) {
        padMode=false;toggleRequested=true;return true;
    }
    if(!opened)return false;
    if(device==RE::INPUT_DEVICE::kGamepad && PadIsSubkey(code)) {
        const auto bit=SubkeyPadBit(code);if(down)subkeyState.navPending|=bit;
        if(!pressed && (subkeyState.navPending&bit) && !subkeyState.Blocked(false,code))PadAction(code);
        return true;
    }
    if(down && device==RE::INPUT_DEVICE::kGamepad) {
        padMode=true;
        PadAction(code);
    }
    if(device==RE::INPUT_DEVICE::kKeyboard && SubkeyKeyboardPress(code,0,down,pressed)) {
        if(code==1)closeRequested=true;
        else if(code==200)padEvents.fetch_or(1);else if(code==208)padEvents.fetch_or(2);
        else if(code==203)padEvents.fetch_or(4);else if(code==205)padEvents.fetch_or(8);else if(code==28)padEvents.fetch_or(4096);
    }
    return LauncherConsumesOpenInput(device==RE::INPUT_DEVICE::kMouse);
}
}
