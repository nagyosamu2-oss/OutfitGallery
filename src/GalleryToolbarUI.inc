// Only the main header/content window becomes natively navigable in this mode.
int GalleryToolbarWindowFlags(int flags,bool flatten=false) {
    if(!galleryToolbar.toolbar)return flags|UI::ImGuiWindowFlags_NoNavInputs;
    flags&=~UI::ImGuiWindowFlags_NoNavInputs;
    return flatten?flags|UI::ImGuiWindowFlags_NavFlattened:flags;
}
struct GalleryPhotoNavScope {
    GalleryPhotoNavScope(){UI::PushItemFlag(UI::ImGuiItemFlags_NoNav,galleryToolbar.toolbar);}
    ~GalleryPhotoNavScope(){UI::PopItemFlag();}
};
void BeginGalleryToolbarControls() {
    UI::BeginDisabled(galleryToolbar.transition);
    // Native activation is prepared before this render callback. A transient
    // ID scope prevents that queued activation matching a control on switch,
    // without writing version-dependent fields of the shared ImGui context.
    if(galleryToolbar.transition)UI::PushID("##toolbarTransition");
}
void EndGalleryToolbarControls() {
    if(galleryToolbar.transition)UI::PopID();
    UI::EndDisabled();
}
struct GalleryToolbarControlsScope {
    bool open{true};
    GalleryToolbarControlsScope(){BeginGalleryToolbarControls();}
    void End(){if(open){EndGalleryToolbarControls();open=false;}}
    ~GalleryToolbarControlsScope(){End();}
};
void FocusGalleryToolbarEntry(bool enabled) {
    if(galleryToolbar.toolbar && galleryToolbar.takeFocus && !galleryToolbar.transition && enabled) {
        UI::SetWindowFocus();UI::SetKeyboardFocusHere();
        // R3 is not one of ImGui's navigation wake-up keys. Wake navigation
        // explicitly so the first A executes rather than only showing focus.
        UI::NavRestoreHighlightAfterMove();galleryToolbar.takeFocus=false;
    }
}
