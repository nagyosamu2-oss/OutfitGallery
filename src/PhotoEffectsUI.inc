// SPDX-License-Identifier: GPL-3.0-or-later
// Controls adapted from Screenshot Lighting Assistant, copyright (c) 2026 kota (@kotaSkyrim).
void RenderPhotoEffectWindow() {
    using namespace PhotoEffects;
    if (!showPhotoLighting || !showPhotoEffects || !active) return;

    const auto display = UI::GetIO()->DisplaySize;
    const UI::ImVec2 maxSize{display.x * .48f, display.y * .88f};
    UI::SetNextWindowPos({display.x * .04f, display.y * .12f}, UI::ImGuiCond_FirstUseEver);
    UI::SetNextWindowSize({std::min(UI::GetFontSize() * 22.f, maxSize.x),
        std::min(UI::GetFontSize() * 30.f, maxSize.y)}, UI::ImGuiCond_FirstUseEver);
    UI::SetNextWindowSizeConstraints({std::min(UI::GetFontSize() * 15.f, maxSize.x),
        std::min(UI::GetFontSize() * 8.f, maxSize.y)}, maxSize);
    if (focusPhotoEffects) {
        UI::SetNextWindowFocus();
        focusPhotoEffects = false;
    }
    // Local to this non-modal window; keep the main Gallery's opacity unchanged.
    UI::PushStyleColor(UI::ImGuiCol_WindowBg,{.035f,.04f,.05f,1.f});
    UI::SetNextWindowBgAlpha(.90f);
    bool open = true;
    if (UI::Begin(EquipmentText("撮影エフェクト###ogPhotoEffects", "Photo effects###ogPhotoEffects"),
        &open, UI::ImGuiWindowFlags_NoCollapse | UI::ImGuiWindowFlags_NoNavInputs)) {
        const auto snapshot = photoEffects.Read();
        auto settings = snapshot.settings;
        UI::BeginDisabled(saveBusy);
        const float controlsRight=UI::GetCursorScreenPos().x+UI::GetContentRegionAvail().x;
        bool changed = UI::Checkbox(EquipmentText("撮影エフェクトを使用", "Enable photo effects"), &settings.enabled);
        const float resetWidth=UI::CalcTextSize(EquipmentText("初期値に戻す","Reset effect settings")).x+UI::GetStyle()->FramePadding.x*2.f;
        if(UI::GetItemRectMax().x+UI::GetStyle()->ItemSpacing.x*2.f+resetWidth<=controlsRight)
            UI::SameLine(0,UI::GetStyle()->ItemSpacing.x*2.f);
        UI::SetCursorPosX(UI::GetCursorPosX()+std::max(0.f,UI::GetContentRegionAvail().x-resetWidth));
        if(UI::Button(EquipmentText("初期値に戻す","Reset effect settings"))) {
            ResetPhotoEffectSettings(settings);
            changed=true;
        }
        if(UI::IsItemHovered()) {
            UI::BeginTooltip();UI::PushTextWrapPos(UI::GetFontSize()*28.f);
            UI::TextWrapped("%s",EquipmentText(
                "種類とON/OFFを維持して、共通設定と選択中の動きプリセットを初期値に戻します。カスタムは「ゆっくり舞う」に戻ります。",
                "Keep the effect type and ON/OFF state; reset common controls and the selected motion preset. Custom returns to Gentle drift."));
            UI::PopTextWrapPos();UI::EndTooltip();
        }

        if (settings.enabled && snapshot.status == Status::Starting) {
            UI::TextWrapped("%s", EquipmentText("粒の表示を待っています。一時停止中なら解除してください。",
                "Waiting for particles. Resume the scene if photo pause is enabled."));
        } else if (settings.enabled && snapshot.status == Status::Unavailable) {
            UI::TextWrapped("%s", EquipmentText("撮影エフェクトを表示できませんでした。一時停止を解除し、再度ONにしてください。",
                "The photo effect could not start. Resume the scene, then turn the effect off and on."));
        }
        const auto itemWidth = std::max(1.f, UI::GetContentRegionAvail().x * .56f);
        const auto slider = [itemWidth](const char* label, float& value, float min, float max, const char* format) {
            UI::SetNextItemWidth(itemWidth);
            return UI::SliderFloat(label, &value, min, max, format);
        };
        const char* effects[]{
            EquipmentText("キラキラ", "Sparkles"), EquipmentText("花びら", "Petals"),
            EquipmentText("星", "Stars"), EquipmentText("星2", "Pop Stars"),
            EquipmentText("落ち葉", "Autumn leaves"), EquipmentText("白い羽", "White feathers"),
            EquipmentText("黒い羽", "Black feathers"), EquipmentText("雪の結晶", "Snow crystals")
        };
        static_assert(std::size(effects) == kPhotoEffectDisplayOrder.size());
        int effect = PhotoEffectDisplayIndex(settings.type);
        UI::SetNextItemWidth(itemWidth);
        if (UI::Combo(EquipmentText("種類", "Effect type"), &effect, effects, static_cast<int>(std::size(effects)))) {
            settings.type = PhotoEffectTypeFromDisplayIndex(effect);
            ApplyPhotoEffectMotionPreset(settings, PhotoEffectMotionPreset::Gentle);
            changed = true;
        }
        const char* motionLabels[]{
            EquipmentText("ゆっくり舞う", "Gentle drift"), EquipmentText("上から舞い落ちる", "Falling"),
            EquipmentText("風に流れる", "Wind drift"), EquipmentText("吹き上がる", "Updraft"),
            EquipmentText("対象の周囲を旋回", "Orbit subject"), EquipmentText("カスタム", "Custom")
        };
        int preset = static_cast<int>(settings.motionPreset);
        UI::SetNextItemWidth(itemWidth);
        if (UI::Combo(EquipmentText("動きプリセット", "Motion preset"), &preset, motionLabels, static_cast<int>(std::size(motionLabels)))) {
            ApplyPhotoEffectMotionPreset(settings, static_cast<PhotoEffectMotionPreset>(preset));
            changed = true;
        }
        changed |= slider(EquipmentText("密度", "Particle density"), settings.density,
                kPhotoEffectDensityMin, kPhotoEffectDensityMax, "%.2f");
        changed |= slider(EquipmentText("粒の大きさ", "Particle size"), settings.size,
                kParticleSizeMin, kParticleSizeMax, "%.2f x");
        changed |= slider(EquipmentText("広がる範囲", "Particle spread"), settings.spread,
                kParticleFieldSpreadMin, kParticleFieldSpreadMax, "%.2f x");
        changed |= slider(EquipmentText("不透明度", "Particle opacity"), settings.opacity,
                kPhotoEffectOpacityMin, kPhotoEffectOpacityMax, "%.2f");
        changed |= slider(EquipmentText("明るさ", "Particle brightness"), settings.brightness,
                kPhotoEffectBrightnessMin, kPhotoEffectBrightnessMax, "%.2f x");
        bool motionChanged = slider(EquipmentText("上下位置", "Particle height"), settings.verticalOffset,
                kParticleFieldVerticalMin, kParticleFieldVerticalMax, "%+.2f m");
        if (UI::CollapsingHeader(EquipmentText("動きの詳細調整", "Advanced motion"))) {
            motionChanged |= slider(EquipmentText("動く速さ", "Particle speed"), settings.motionSpeed,
                kPhotoEffectMotionSpeedMin, kPhotoEffectMotionSpeedMax, "%.2f x");
            motionChanged |= slider(EquipmentText("上下の移動（+上）", "Vertical drift (+ up)"), settings.verticalMovement,
                kPhotoEffectFlowMin, kPhotoEffectFlowMax, "%+.2f");
            motionChanged |= slider(EquipmentText("横への流れ（+右）", "Horizontal drift (+ right)"), settings.horizontalFlow,
                kPhotoEffectHorizontalFlowMin, kPhotoEffectHorizontalFlowMax, "%+.2f");
            motionChanged |= slider(EquipmentText("浮遊感", "Particle floatiness"), settings.floatiness,
                kPhotoEffectFloatinessMin, kPhotoEffectFloatinessMax, "%.2f");
            motionChanged |= slider(EquipmentText("ゆらぎ", "Particle sway"), settings.sway,
                kPhotoEffectSwayMin, kPhotoEffectSwayMax, "%.2f");
            motionChanged |= slider(EquipmentText("ランダム感", "Particle randomness"), settings.randomness,
                kPhotoEffectRandomnessMin, kPhotoEffectRandomnessMax, "%.2f");
            if (slider(EquipmentText("表示時間", "Particle lifetime"), settings.lifetime,
                kPhotoEffectLifetimeMin, kPhotoEffectLifetimeMax, "%.2f x")) {
                settings.lifetime = PhotoEffectLifetimeFromVariant(PhotoEffectLifetimeVariant(settings.lifetime));
                motionChanged = true;
            }
            motionChanged |= UI::Checkbox(EquipmentText("対象の周囲を旋回", "Orbit subject"), &settings.orbit);
            if (settings.orbit) {
                int direction = settings.orbitDirection < 0 ? 1 : 0;
                const char* directions[]{EquipmentText("時計回り", "Clockwise"), EquipmentText("反時計回り", "Counterclockwise")};
                UI::SetNextItemWidth(itemWidth);
                if (UI::Combo(EquipmentText("旋回方向", "Orbit direction"), &direction, directions, 2)) {
                    settings.orbitDirection = direction == 0 ? 1 : -1;
                    motionChanged = true;
                }
            }
        }
        if (motionChanged) {
            settings.motionPreset = PhotoEffectMotionPreset::Custom;
            changed = true;
        }
        if (changed) photoEffects.Publish(snapshot.revision, settings);
        UI::EndDisabled();
    }
    UI::End();
    UI::PopStyleColor();
    if (!open) showPhotoEffects = false;
}
