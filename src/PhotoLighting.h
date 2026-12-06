// SPDX-License-Identifier: GPL-3.0-or-later
// Adapted from Screenshot Lighting Assistant, copyright (c) 2026 kota (@kotaSkyrim).
#pragma once

#include <algorithm>
#include <cmath>

namespace RE
{
    class Actor;
}

namespace Gallery::PhotoLighting
{
    enum class Position
    {
        Back, BackRight, Right, FrontRight, Front, FrontLeft, Left, BackLeft
    };

    struct Tint
    {
        float red{1.0F};
        float green{1.0F};
        float blue{1.0F};
        bool operator==(const Tint&) const = default;
    };

    inline constexpr Tint kWhite{};
    inline constexpr Tint kWarm{1.0F, 0.80F, 0.53F};
    inline constexpr Tint kCool{0.30F, 0.55F, 1.0F};
    inline constexpr Tint kCandle{1.0F, 0.60F, 0.29F};
    inline constexpr float kMaxStrength = 3.0F;
    inline constexpr float kFineLimit = 1.0F; // metres per axis
    inline constexpr float kFaceStrengthDefault = 0.35F;
    inline constexpr float kFaceRangeDefault = 1.20F;
    inline constexpr float kFaceRangeMin = 0.50F;
    inline constexpr float kFaceRangeMax = 2.00F;
    inline constexpr float kFaceHeightDefault = 0.15F;
    inline constexpr float kFaceHeightLimit = 0.50F;

    struct FinePosition
    {
        float horizontal{}; // positive = right
        float vertical{};   // positive = up
        float depth{};      // positive = toward the camera side
    };

    struct Settings
    {
        bool enabled{}; // master power; individual choices survive master OFF
        bool mainEnabled{true};
        bool faceEnabled{};
        Position position{Position::FrontRight};
        float strength{1.0F};
        Tint tint{kWhite};
        FinePosition fine{};
        Tint faceTint{kWhite};
        float faceStrength{kFaceStrengthDefault};
        float faceRange{kFaceRangeDefault};
        float faceHeight{kFaceHeightDefault};
        bool MainOn() const {return enabled && mainEnabled;}
        bool FaceOn() const {return enabled && faceEnabled;}
    };

    // Publish a copy of Settings from the UI to the game thread using Gallery's
    // existing synchronization. All positions and pad offsets are in metres.
    inline float PadPixelsPerMetre(float width, float height, float inset = 16.0F)
    {
        if (!std::isfinite(width) || !std::isfinite(height) || !std::isfinite(inset) || inset < 0.0F) {
            return 1.0F;
        }
        return std::max(1.0F, (std::min(width, height) - 2.0F * inset) / (2.0F * kFineLimit));
    }

    inline FinePosition MoveOnPad(FinePosition value, float dx, float dy, float wheel, float pixelsPerMetre)
    {
        if (!std::isfinite(dx) || !std::isfinite(dy) || !std::isfinite(wheel) ||
            !std::isfinite(pixelsPerMetre) || pixelsPerMetre <= 0.0F) {
            return value;
        }
        const auto offset = [](double v) {
            return static_cast<float>(std::clamp(v, -double(kFineLimit), double(kFineLimit)));
        };
        value.horizontal = offset(double(value.horizontal) + double(dx) / pixelsPerMetre);
        value.vertical = offset(double(value.vertical) - double(dy) / pixelsPerMetre);
        value.depth = offset(double(value.depth) - double(wheel) * 0.05);
        return value;
    }

    enum class Status { Off, Updated, TargetUnavailable, SceneChanged, RegistrationFailed };

    struct UpdateResult
    {
        Status status{Status::Off};
        bool mainActive{};
        bool faceActive{};
    };

    // Game thread only. Resolve Gallery's actor handle immediately before calling.
    // First valid main-light update fixes the circular layout to the then-current camera side.
    [[nodiscard]] UpdateResult Update(RE::Actor* subject, const Settings& settings);
    // Game thread only. Call from Gallery's close and world-transition paths.
    void Stop();
}
