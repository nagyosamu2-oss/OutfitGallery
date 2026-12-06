// SPDX-License-Identifier: GPL-3.0-or-later
// Adapted from Screenshot Lighting Assistant, copyright (c) 2026 kota (@kotaSkyrim).
#pragma once

#include "PhotoLighting.h"

#include <array>
#include <atomic>
#include <filesystem>
#include <format>

namespace RE
{
    class InputEvent;
}

#ifndef GALLERY_LIGHTING_HEADLESS
#include "SKSEMenuFramework.h"
#endif

namespace Gallery::PhotoLighting::Layout
{
    struct Labels
    {
        const char* subject = "対象";
        const char* lightSelection = "ライト選択";
        const char* cameraSide = "カメラ側";
        std::array<const char*, 4> presets{"スタジオ白", "スタジオ暖色", "スタジオ青", "ろうそく"};
        std::array<const char*, 8> directions{"奥", "右奥", "右", "右手前", "手前", "左手前", "左", "左奥"};
    };

    struct FaceLabels
    {
        const char* launcher = "フェイスライトの詳細";
        const char* title = "フェイスライト（影なし）";
        const char* color = "色";
        const char* custom = "自由色";
        const char* strength = "強さ";
        const char* range = "光の範囲";
        const char* height = "上下 (+上)";
        std::array<const char*, 4> presets{"白", "暖色", "青", "ろうそく"};
    };

    namespace Detail
    {
        namespace UI = ::ImGuiMCP;
        namespace Draw = UI::ImDrawListManager;

        constexpr UI::ImU32 Color(unsigned red, unsigned green, unsigned blue, unsigned alpha = 255)
        {
            return red | (green << 8) | (blue << 16) | (alpha << 24);
        }

        inline constexpr float kRingRatio = 0.36F;
        inline constexpr float kNodeRatio = 0.073F;
        inline constexpr float kSubjectRatio = 0.13F;
        inline constexpr float kDiagonal = 0.70710678F;
        struct Point { float x; float y; };
        struct Direction { Position position; Point offset; };
        inline constexpr std::array<Direction, 8> kDirections{{
            {Position::Back, {0, -1}}, {Position::BackRight, {kDiagonal, -kDiagonal}},
            {Position::Right, {1, 0}}, {Position::FrontRight, {kDiagonal, kDiagonal}},
            {Position::Front, {0, 1}}, {Position::FrontLeft, {-kDiagonal, kDiagonal}},
            {Position::Left, {-1, 0}}, {Position::BackLeft, {-kDiagonal, -kDiagonal}},
        }};
        inline constexpr std::array<Tint, 4> kPresets{kWhite, kWarm, kCool, kCandle};

        inline bool Matches(Tint a, Tint b)
        {
            constexpr float tolerance = 0.5F / 255.0F + 0.00001F;
            return std::abs(a.red - b.red) <= tolerance && std::abs(a.green - b.green) <= tolerance &&
                std::abs(a.blue - b.blue) <= tolerance;
        }

        inline unsigned TintByte(float channel, bool enabled)
        {
            const auto value = std::isfinite(channel) ? std::clamp(channel, 0.0F, 1.0F) : 1.0F;
            return static_cast<unsigned>((enabled ? value : value * 0.28F + 0.09F) * 255.0F + 0.5F);
        }

        inline float LinearChannel(unsigned value)
        {
            const float s = value / 255.0F;
            return s <= 0.04045F ? s / 12.92F : std::pow((s + 0.055F) / 1.055F, 2.4F);
        }

        inline void CenterText(UI::ImDrawList* draw, UI::ImVec2 center, const char* text,
            UI::ImU32 color, float maxWidth, float maxHeight)
        {
            const auto size = UI::CalcTextSize(text);
            const float scale = std::min({1.0F, maxWidth / std::max(1.0F, size.x), maxHeight / std::max(1.0F, size.y)});
            Draw::AddText(draw, UI::GetFont(), UI::GetFontSize() * scale,
                {center.x - size.x * scale * 0.5F, center.y - size.y * scale * 0.5F}, color, text);
        }

        inline bool DrawRing(Settings& settings, const Labels& labels, float canvas, float scale)
        {
            const auto origin = UI::GetCursorScreenPos();
            const UI::ImVec2 center{origin.x + canvas * 0.5F, origin.y + canvas * 0.5F};
            const float ring = canvas * kRingRatio;
            const float node = canvas * kNodeRatio;
            const float subject = std::min(44.0F * scale, canvas * kSubjectRatio);
            const float stroke = std::max(1.0F, scale);
            auto* draw = UI::GetWindowDrawList();
            std::array<bool, kDirections.size()> hovered{};
            bool changed = false;

            // Collect input before drawing so both the old and new circles paint the
            // current selection on the click frame. Use the same geometry for both passes.
            for (std::size_t i = 0; i < kDirections.size(); ++i) {
                const auto& direction = kDirections[i];
                UI::SetCursorScreenPos({center.x + direction.offset.x * ring - node,
                    center.y + direction.offset.y * ring - node});
                UI::PushID(static_cast<int>(i));
                if (UI::InvisibleButton("##photoLightDirection", {node * 2, node * 2}) &&
                    settings.position != direction.position) {
                    settings.position = direction.position;
                    changed = true;
                }
                hovered[i] = UI::IsItemHovered();
                if (hovered[i]) { UI::SetTooltip("%s", labels.directions[i]); }
                UI::PopID();
            }
            Draw::AddCircle(draw, center, ring, Color(55, 68, 82), 96, 3.0F * stroke);
            for (std::size_t i = 0; i < kDirections.size(); ++i) {
                const auto& direction = kDirections[i];
                const UI::ImVec2 point{center.x + direction.offset.x * ring, center.y + direction.offset.y * ring};
                const bool selected = settings.position == direction.position;
                if (selected) {
                    Draw::AddCircleFilled(draw, point, node + std::min(4.0F * stroke, node * 0.25F), Color(235, 165, 45, 45), 48);
                }
                const auto fill = hovered[i] ? Color(43, 55, 69) : Color(26, 33, 43);
                const auto outline = selected ? Color(255, 202, 102) : hovered[i] ? Color(107, 139, 166) : Color(78, 94, 111);
                Draw::AddCircleFilled(draw, point, node, fill, 48);
                Draw::AddCircle(draw, point, node, outline, 48, (selected ? 2.0F : 1.0F) * stroke);
                if (!selected) { continue; }

                const bool enabled = settings.MainOn() && settings.strength > 0.0F;
                const auto red = TintByte(settings.tint.red, enabled);
                const auto green = TintByte(settings.tint.green, enabled);
                const auto blue = TintByte(settings.tint.blue, enabled);
                const float luminance = 0.2126F * LinearChannel(red) + 0.7152F * LinearChannel(green) + 0.0722F * LinearChannel(blue);
                const auto ink = luminance > 0.17912878F ? Color(0, 0, 0) : Color(255, 255, 255);
                const float badge = node - std::min(2.0F * stroke, node * 0.2F);
                Draw::AddCircleFilled(draw, point, badge, Color(red, green, blue), 48);
                CenterText(draw, point, "1", ink, badge * 1.25F, badge * 1.45F);
                if (!enabled) {
                    Draw::AddLine(draw, {point.x - badge * 0.55F, point.y + badge * 0.6F},
                        {point.x + badge * 0.55F, point.y - badge * 0.6F}, ink, stroke);
                }
                if (settings.fine.horizontal != 0 || settings.fine.vertical != 0 || settings.fine.depth != 0) {
                    Draw::AddCircleFilled(draw, {point.x + node * 0.72F, point.y - node * 0.72F},
                        std::min(4.0F * stroke, node * 0.24F), Color(118, 214, 233), 16);
                }
            }

            Draw::AddCircleFilled(draw, center, subject * 1.25F, Color(39, 48, 59), 64);
            Draw::AddCircleFilled(draw, center, subject, Color(4, 8, 13), 64);
            Draw::AddCircle(draw, center, subject, Color(111, 133, 156), 64, 2.0F * stroke);
            CenterText(draw, {center.x, center.y - subject * 0.36F}, labels.subject,
                Color(238, 243, 248), subject * 1.6F, subject * 0.7F);
            CenterText(draw, {center.x, center.y + subject * 0.36F}, "Actor",
                Color(152, 189, 220), subject * 1.6F, subject * 0.7F);
            const float footer = labels.cameraSide && *labels.cameraSide ? UI::GetFontSize() : 0.0F;
            if (footer > 0.0F) {
                CenterText(draw, {center.x, origin.y + canvas + footer * 0.5F}, labels.cameraSide,
                    Color(152, 189, 220), canvas * 0.62F, footer);
            }

            UI::SetCursorScreenPos(origin);
            UI::Dummy({canvas, canvas + footer});
            return changed;
        }

        inline bool DrawPresets(Settings& settings, const Labels& labels, float width)
        {
            UI::AlignTextToFramePadding();
            UI::TextUnformatted(labels.lightSelection);
            bool changed = false;
            for (std::size_t i = 0; i < kPresets.size(); ++i) {
                const bool selected = Matches(settings.tint, kPresets[i]);
                if (selected) {
                    UI::PushStyleColor(UI::ImGuiCol_Button, Color(150, 94, 20));
                    UI::PushStyleColor(UI::ImGuiCol_ButtonHovered, Color(184, 121, 31));
                    UI::PushStyleColor(UI::ImGuiCol_ButtonActive, Color(205, 142, 42));
                }
                UI::PushID(static_cast<int>(i));
                if (UI::Button(labels.presets[i], {width, 0.0F}) && !selected) {
                    settings.tint = kPresets[i];
                    changed = true;
                }
                UI::PopID();
                if (selected) { UI::PopStyleColor(3); }
            }
            return changed;
        }

        inline void DrawSwatchCheck(UI::ImVec2 top, float size, Tint tint)
        {
            auto* draw = UI::GetWindowDrawList();
            const float stroke = std::max(1.0F, size * 0.045F);
            Draw::AddRect(draw, top, {top.x + size, top.y + size}, Color(255, 202, 102), 3.0F, 0, stroke);
            const auto ink = tint.red * 0.299F + tint.green * 0.587F + tint.blue * 0.114F > 0.68F ?
                Color(24, 31, 39) : Color(244, 248, 251);
            const UI::ImVec2 bend{top.x + size * 0.43F, top.y + size * 0.72F};
            Draw::AddLine(draw, {top.x + size * 0.25F, top.y + size * 0.54F}, bend, ink, stroke);
            Draw::AddLine(draw, bend, {top.x + size * 0.76F, top.y + size * 0.30F}, ink, stroke);
        }

        inline bool DrawFaceIcon(const FaceLabels& labels)
        {
            const float size = UI::GetFrameHeight();
            const bool clicked = UI::InvisibleButton("##faceSettings", {size, size});
            const auto top = UI::GetItemRectMin();
            const bool hovered = UI::IsItemHovered();
            const bool highlighted = hovered || UI::IsItemFocused();
            auto* draw = UI::GetWindowDrawList();
            Draw::AddRectFilled(draw, top, {top.x + size, top.y + size},
                highlighted ? Color(43, 55, 69) : Color(26, 33, 43), size * 0.125F, 0);
            const float stroke = std::max(1.0F, size * 0.047F);
            Draw::AddRect(draw, top, {top.x + size, top.y + size},
                highlighted ? Color(150, 189, 220) : Color(78, 94, 111), size * 0.125F, 0, stroke);
            constexpr auto ink = Color(180, 201, 218);
            for (int row = 0; row < 3; ++row) {
                const float y = top.y + size * (0.5F + (row - 1) * 0.22F);
                Draw::AddLine(draw, {top.x + size * 0.19F, y}, {top.x + size * 0.81F, y}, ink, stroke);
                Draw::AddCircleFilled(draw, {top.x + size * (row % 2 ? 0.625F : 0.375F), y}, size * 0.078F, ink, 12);
            }
            if (hovered) { UI::SetTooltip("%s", labels.launcher); }
            return clicked;
        }

        inline void DrawFacePalette(Settings& settings, const FaceLabels& labels)
        {
            const float size = UI::GetFrameHeight();
            UI::AlignTextToFramePadding();
            UI::TextUnformatted(labels.color);
            for (std::size_t i = 0; i < kPresets.size(); ++i) {
                UI::SameLine();
                UI::PushID(static_cast<int>(i));
                const auto tint = kPresets[i];
                if (UI::ColorButton("##swatch", {tint.red, tint.green, tint.blue, 1.0F},
                        UI::ImGuiColorEditFlags_NoTooltip, {size, size})) {
                    settings.faceTint = tint;
                }
                if (Matches(settings.faceTint, tint)) { DrawSwatchCheck(UI::GetItemRectMin(), size, tint); }
                if (UI::IsItemHovered()) { UI::SetTooltip("%s", labels.presets[i]); }
                UI::PopID();
            }
            UI::SameLine();
            float rgb[]{settings.faceTint.red, settings.faceTint.green, settings.faceTint.blue};
            if (UI::ColorEdit3("##custom", rgb, UI::ImGuiColorEditFlags_NoInputs |
                    UI::ImGuiColorEditFlags_NoOptions | UI::ImGuiColorEditFlags_NoAlpha)) {
                settings.faceTint = {rgb[0], rgb[1], rgb[2]};
            }
            if (std::none_of(kPresets.begin(), kPresets.end(), [&](Tint preset) { return Matches(settings.faceTint, preset); })) {
                DrawSwatchCheck(UI::GetItemRectMin(), size, settings.faceTint);
            }
            UI::SameLine();
            UI::TextUnformatted(labels.custom);
        }
    }

    inline bool DrawFaceLightSettings(Settings&,const FaceLabels&,float,Detail::UI::ImVec2);

    // Call inside Gallery's existing left panel on the UI thread. The caller
    // publishes settings through its existing bridge when this returns true.
    template<class Controls>
    [[nodiscard]] inline bool DrawPlacementAndColors(Settings& settings, const Labels& labels, Controls controls,
        const FaceLabels& faceLabels, float faceDividerY)
    {
        namespace UI = Detail::UI;
        const float available = UI::GetContentRegionAvail().x;
        const auto placementOrigin=UI::GetCursorScreenPos();
        if (available < 1.0F) { return false; }

        const float scale = std::clamp(UI::GetFontSize() / 32.0F, 0.25F, 4.0F);
        const float gap = 14.0F * scale;
        const auto padding = UI::GetStyle()->FramePadding.x;
        float presetWidth = std::max(172.0F * scale, UI::CalcTextSize(labels.lightSelection).x);
        for (const auto* label : labels.presets) {
            presetWidth = std::max(presetWidth, UI::CalcTextSize(label).x + padding * 2.0F);
        }
        const bool sideBySide = available >= 310.0F * scale + gap + presetWidth;
        const float canvas = sideBySide ? std::min(390.0F * scale, available - gap - presetWidth) :
            std::min(430.0F * scale, available);

        UI::PushID("OutfitGalleryPhotoLightLayout");
        UI::BeginGroup();
        UI::BeginGroup();
        const bool positionChanged = Detail::DrawRing(settings, labels, canvas, scale);
        UI::EndGroup();
        if (sideBySide) { UI::SameLine(0.0F, gap); }
        UI::BeginGroup();
        const float rightWidth=sideBySide?available-canvas-gap:available;
        UI::BeginGroup();
        const bool tintChanged = Detail::DrawPresets(settings, labels, std::min(presetWidth, rightWidth));
        UI::EndGroup();
        bool faceChanged=false;
        if(settings.faceEnabled) {
            const float faceWidth=UI::GetFrameHeight()*5.f+UI::GetStyle()->ItemSpacing.x*7.f+
                UI::CalcTextSize(faceLabels.color).x+UI::CalcTextSize(faceLabels.custom).x+UI::GetStyle()->WindowPadding.x*2.f;
            // Leave room below the initial window position, without tying its drag position to this layout.
            const float reserveHeight=UI::GetFrameHeight()*5.f+UI::GetStyle()->ItemSpacing.y*5.f+UI::GetStyle()->WindowPadding.y*2.f;
            const float spare=placementOrigin.y+reserveHeight-UI::GetCursorScreenPos().y;
            if(spare>0)UI::Dummy({1.f,spare});
            faceChanged=DrawFaceLightSettings(settings,faceLabels,faceWidth,
                {placementOrigin.x+available*.52f, faceDividerY-UI::GetFrameHeight()*0.35F});
        }
        const bool controlsChanged=controls(rightWidth);
        UI::EndGroup();
        UI::EndGroup();
        UI::PopID();
        return positionChanged || tintChanged || controlsChanged || faceChanged;
    }

    // Non-modal, movable settings window. Initial position is applied only on first use.
    [[nodiscard]] inline bool DrawFaceLightSettings(Settings& settings, const FaceLabels& labels,float panelWidth,Detail::UI::ImVec2 initialPosition)
    {
        namespace UI = Detail::UI;
        const auto previousTint = settings.faceTint;
        bool changed = false;
        const auto display=UI::GetIO()->DisplaySize;
        const float panelHeight=UI::GetFrameHeight()*5.f+UI::GetStyle()->ItemSpacing.y*5.f+UI::GetStyle()->WindowPadding.y*2.f;
        initialPosition.x=std::clamp(initialPosition.x,0.f,std::max(0.f,display.x-panelWidth));
        initialPosition.y=std::clamp(initialPosition.y,0.f,std::max(0.f,display.y-panelHeight));
        UI::SetNextWindowPos(initialPosition,UI::ImGuiCond_FirstUseEver);
        const auto title=std::string(labels.title)+"###OutfitGalleryPhotoFace";
        if (UI::Begin(title.c_str(),nullptr,UI::ImGuiWindowFlags_AlwaysAutoResize | UI::ImGuiWindowFlags_NoCollapse |
                UI::ImGuiWindowFlags_NoFocusOnAppearing | UI::ImGuiWindowFlags_NoNavInputs)) {
            // Reopening Gallery can put its main window on top while the face
            // settings are hidden. Restore their order once on reappearance.
            if (UI::IsWindowAppearing()) { UI::SetWindowFocus(); }
            Detail::DrawFacePalette(settings, labels);
            changed = previousTint != settings.faceTint;

            const float width = UI::GetFontSize() * 7.0F;
            const auto slider = [&](const char* id, const char* label, float& value, float minimum, float maximum,
                                    const char* format) {
                UI::SetNextItemWidth(width);
                changed |= UI::SliderFloat(id, &value, minimum, maximum, format);
                UI::SameLine();
                UI::TextUnformatted(label);
            };
            slider("##strength", labels.strength, settings.faceStrength, 0.0F, kMaxStrength, "%.2f");
            slider("##range", labels.range, settings.faceRange, kFaceRangeMin, kFaceRangeMax, "%.2f m");
            slider("##height", labels.height, settings.faceHeight, -kFaceHeightLimit, kFaceHeightLimit, "%+.2f m");
        }
        UI::End();
        return changed;
    }
}
