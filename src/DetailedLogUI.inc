void RenderDetailedLogToggle() {
    bool diagnostics=DetailEnabled();
    if(UI::Checkbox(Label("Record detailed diagnostic log"),&diagnostics)) {
        detailedLogging=diagnostics;ResetStudioDiagnosticInput();
        if(diagnostics)LogTransmogRuntimeFailureDetail();
        ResetTransferObservations();
        SKSE::log::info("OG-DIAG session {} cameraInput=true compatibility={}",diagnostics?"enabled":"disabled",cleanupCompatibility.load());
    }
    if(UI::IsItemHovered())UI::SetTooltip("%s",Tr("Records camera ownership, mouse input and focus, cleanup, weapon models and outfit timing. Turns OFF when the game restarts. Diagnostics do not change input, camera ownership or equipment behavior."));
    if(diagnostics) {
        UI::TextWrapped("%s",Tr("Detailed logging ON: reproduce the issue once, then send OutfitGallery.log before restarting the game."));
        if(UI::Button(Label("Show log location"))) {
            if(const auto path=SKSE::log::log_directory())SetStatus("OutfitGallery.log: "+(path.value()/"OutfitGallery.log").string());
        }
    }
}
