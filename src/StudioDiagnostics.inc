// Read-only diagnostics: engine/SmoothCam queries stay on the game thread;
// ImGui queries stay on the rendering thread. Input callbacks copy numbers only.
void ObserveStudioInput(RE::InputEvent* event,bool handled) noexcept {
    if(!event)return;
    if(const auto* move=event->AsMouseMoveEvent()) {
        studioInputDiagnostics.Observe(StudioInputKind::MouseMove,handled,99,false,move->mouseInputX,move->mouseInputY);return;
    }
    if(const auto* button=event->AsButtonEvent()) {
        const auto device=button->GetDevice();
        const auto kind=device==RE::INPUT_DEVICE::kMouse?StudioInputKind::MouseButton:
            device==RE::INPUT_DEVICE::kKeyboard?StudioInputKind::Keyboard:device==RE::INPUT_DEVICE::kGamepad?StudioInputKind::Gamepad:StudioInputKind::Other;
        studioInputDiagnostics.Observe(kind,handled,kind==StudioInputKind::MouseButton?button->GetIDCode():99,button->Value()>0.f);return;
    }
    studioInputDiagnostics.Observe(StudioInputKind::Other,handled);
}
void LogStudioCamera(const char* phase) noexcept {
    if(!DetailEnabled())return;
    try {
        auto* camera=RE::PlayerCamera::GetSingleton();auto* ui=RE::UI::GetSingleton();
        const bool freeCamera=camera && camera->IsInFreeCameraMode();
        auto* free=freeCamera?static_cast<RE::FreeCameraState*>(camera->currentState.get()):nullptr;
        const auto owner=smooth?smooth->GetCameraOwner():static_cast<SKSE::PluginHandle>(-1);
        const auto foreground=GetForegroundWindow();DWORD foregroundProcess{};
        if(foreground)GetWindowThreadProcessId(foreground,&foregroundProcess);
        GALLERY_DIAG("OG-STUDIO-CAMERA1 phase={} tick={} session={} active={} open={} blockInput={} self={} apiReady={} ownerKnown={} owner={} localOwned={} tdmDirection={} tdmHead={} camera={} first={} third={} free={} paused={} cursorMenu={} foreground={} freePos={},{},{} freeRot={},{} rotationInput={},{} translationInput={},{},{} fov={}",
            phase,GetTickCount64(),studioOpenSerial.load(),active.load(),window && window->IsOpen.load(),window && window->BlockUserInput,
            SKSE::GetPluginHandle(),smooth!=nullptr,smooth!=nullptr,owner,ownsSmooth,ownsDirection,ownsHead,camera!=nullptr,
            camera && camera->IsInFirstPerson(),camera && camera->IsInThirdPerson(),freeCamera,ui && ui->GameIsPaused(),ui && ui->IsMenuOpen(RE::CursorMenu::MENU_NAME),foregroundProcess==GetCurrentProcessId(),
            free?free->translation.x:0.f,free?free->translation.y:0.f,free?free->translation.z:0.f,free?free->rotation.x:0.f,free?free->rotation.y:0.f,
            camera?camera->rotationInput.x:0.f,camera?camera->rotationInput.y:0.f,camera?camera->translationInput.x:0.f,camera?camera->translationInput.y:0.f,camera?camera->translationInput.z:0.f,
            camera?camera->GetRuntimeData2().worldFOV:0.f);
    }catch(...){}
}
void LogStudioInputAggregate(const char* phase) noexcept {
    if(!DetailEnabled())return;
    const auto raw=studioInputDiagnostics.Drain();
    GALLERY_DIAG("OG-STUDIO-INPUT1 phase={} tick={} session={} rawMoves={} rawButtons={} rawKeyboard={} rawGamepad={} rawOther={} callbackHandled={} mouseCallbackHandled={} rawDelta={},{} rawMouseDown={} rawMouseKnown={}",
        phase,GetTickCount64(),studioOpenSerial.load(),raw.moves,raw.buttons,raw.keyboard,raw.gamepad,raw.other,raw.handled,raw.mouseHandled,raw.dx,raw.dy,raw.mouseDown,raw.mouseKnown);
}
struct StudioGameDiagnosticScope {
    bool sample{};
    StudioGameDiagnosticScope() noexcept {
        static StudioDiagnosticPulse pulse;static std::uint64_t lastGeneration=static_cast<std::uint64_t>(-1);
        if(!DetailEnabled()){pulse.Reset();return;}
        const auto generation=studioDiagnosticGeneration.load();
        if(lastGeneration!=generation) {
            lastGeneration=generation;
            GALLERY_DIAG("OG-STUDIO-ENV1 mainUI=SKSEMenuFramework-ImGui nativeMainMenu=false self={} FreeFlyCam={} SkyrimSoulsRE={} AlternateConversationCamera={} SmoothCam={}",
                SKSE::GetPluginHandle(),(GetModuleHandleW(L"FreeFlyCam.dll")!=nullptr || GetModuleHandleW(L"FreeFlyCam SSE.dll")!=nullptr),GetModuleHandleW(L"SkyrimSoulsRE.dll")!=nullptr,GetModuleHandleW(L"AlternateConversationCamera.dll")!=nullptr,GetModuleHandleW(L"SmoothCam.dll")!=nullptr);
        }
        sample=pulse.Poll(true,active.load(),studioOpenSerial.load(),generation,[]{return GetTickCount64();});
        if(!sample)return;
        LogStudioCamera("tick-before");
        LogStudioInputAggregate("periodic");
    }
    ~StudioGameDiagnosticScope(){if(sample)LogStudioCamera("tick-after");}
};
void LogStudioUi() noexcept {
    static StudioDiagnosticPulse pulse;static std::uint64_t generation=static_cast<std::uint64_t>(-1);
    static unsigned frames{},movedFrames{},session=static_cast<unsigned>(-1);static double dx{},dy{};
    if(!DetailEnabled()){pulse.Reset();frames=movedFrames=0;dx=dy=0;return;}
    try {
        const auto epoch=studioDiagnosticGeneration.load();
        const auto serial=studioOpenSerial.load();
        if(generation!=epoch || session!=serial){generation=epoch;session=serial;pulse.Reset();frames=movedFrames=0;dx=dy=0;}
        const auto* io=UI::GetIO();++frames;
        if(io->MouseDelta.x || io->MouseDelta.y)++movedFrames;
        dx+=io->MouseDelta.x;dy+=io->MouseDelta.y;
        if(!pulse.Poll(true,active.load(),studioOpenSerial.load(),epoch,[]{return GetTickCount64();}))return;
        unsigned down{},clicked{};for(unsigned n=0;n<5;++n){if(io->MouseDown[n])down|=1u<<n;if(io->MouseClicked[n])clicked|=1u<<n;}
        const auto size=UI::GetWindowSize(),pos=UI::GetWindowPos();
        GALLERY_DIAG("OG-STUDIO-UI1 phase=root-render tick={} session={} frames={} movedFrames={} mousePos={},{} mouseDelta={},{} deltaSum={},{} down={} clicked={} wantMouse={} wantKeyboard={} wantText={} focusLost={} acceptingEvents={} rootFocused={} rootHovered={} anyActive={} anyHovered={} popup={} nav={} padPointer={} blockInput={} windowPos={},{} windowSize={},{} display={},{} scale={},{}",
            GetTickCount64(),studioOpenSerial.load(),frames,movedFrames,io->MousePos.x,io->MousePos.y,io->MouseDelta.x,io->MouseDelta.y,dx,dy,down,clicked,
            io->WantCaptureMouse,io->WantCaptureKeyboard,io->WantTextInput,io->AppFocusLost,io->AppAcceptingEvents,
            UI::IsWindowFocused(UI::ImGuiFocusedFlags_RootAndChildWindows),UI::IsWindowHovered(UI::ImGuiHoveredFlags_RootAndChildWindows),UI::IsAnyItemActive(),UI::IsAnyItemHovered(),UI::IsPopupOpen(nullptr,UI::ImGuiPopupFlags_AnyPopupId),io->NavActive,galleryPadPointer.load(),window && window->BlockUserInput,
            pos.x,pos.y,size.x,size.y,io->DisplaySize.x,io->DisplaySize.y,io->DisplayFramebufferScale.x,io->DisplayFramebufferScale.y);
        frames=movedFrames=0;dx=dy=0;
    }catch(...){}
}
