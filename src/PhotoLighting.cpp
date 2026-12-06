// SPDX-License-Identifier: GPL-3.0-or-later
// Adapted from Screenshot Lighting Assistant, copyright (c) 2026 kota (@kotaSkyrim).
#include "PhotoLighting.h"

#include <RE/Skyrim.h>

#include <numbers>
#include <optional>

namespace Gallery::PhotoLighting
{
    namespace
    {
        constexpr float kUnitsPerMetre = 128.0F / 1.8288F;
        constexpr float kMainDistance = 2.2F;
        constexpr float kMainRange = 4.0F;

        struct OwnedLight
        {
            RE::NiPointer<RE::NiPointLight> point;
            RE::NiPointer<RE::BSLight> registration;
        };

        struct SceneLights
        {
            RE::NiPointer<RE::ShadowSceneNode> scene;
            RE::FormID playerCell{};
            RE::FormID subjectCell{};
            RE::FormID subject{};
            std::optional<RE::NiPoint3> front;
            OwnedLight main;
            OwnedLight face;
        };

        SceneLights lights; // Accessed only on the game thread.

        bool Finite(const RE::NiPoint3& point)
        {
            return std::isfinite(point.x) && std::isfinite(point.y) && std::isfinite(point.z);
        }

        float Bounded(float value, float minimum, float maximum, float fallback)
        {
            return std::isfinite(value) ? std::clamp(value, minimum, maximum) : fallback;
        }

        void Remove(OwnedLight& light)
        {
            if (light.point) {
                light.point->GetLightRuntimeData().fade = 0.0F;
                light.point->SetAppCulled(true);
            }
            if (lights.scene && light.registration) {
                lights.scene->RemoveLight(light.registration);
            }
            light = {};
        }

        bool Apply(OwnedLight& light, const char* name, const RE::NiPoint3& position,
            float range, float strength, const Tint& tint)
        {
            if (!light.point) {
                light.point.reset(RE::NiPointLight::Create());
                if (!light.point) { return false; }
                light.point->name = RE::BSFixedString(name);
                light.point->GetLightRuntimeData().ambient = {0.0F, 0.0F, 0.0F};
            }
            auto& data = light.point->GetLightRuntimeData();
            const float radius = range * kUnitsPerMetre;
            if (!light.registration || data.radius.x != radius) {
                data.radius = {radius, radius, radius};
                light.point->SetLightAttenuation(radius);
            }
            data.diffuse = {Bounded(tint.red, 0.0F, 1.0F, 1.0F),
                Bounded(tint.green, 0.0F, 1.0F, 1.0F), Bounded(tint.blue, 0.0F, 1.0F, 1.0F)};
            data.fade = strength;
            light.point->local.translate = position;
            RE::NiUpdateData update{};
            light.point->Update(update);
            light.point->SetAppCulled(false);

            if (!light.registration) {
                RE::ShadowSceneNode::LIGHT_CREATE_PARAMS params{};
                params.dynamic = true;
                params.affectLand = true;
                params.affectWater = true;
                params.neverFades = true;
                params.fov = 2.0F * std::numbers::pi_v<float>;
                params.falloff = 1.0F;
                params.nearDistance = 5.0F;
                params.depthBias = 1.0F;
                light.registration.reset(lights.scene->AddLight(light.point.get(), params));
                if (!light.registration || light.registration->IsShadowLight()) {
                    Remove(light);
                    return false;
                }
            }
            return true;
        }

        std::optional<RE::NiPoint3> CameraFront(const RE::NiPoint3& anchor)
        {
            const auto* camera = RE::PlayerCamera::GetSingleton();
            if (!camera || !camera->cameraRoot) { return std::nullopt; }
            const auto displacement = camera->cameraRoot->world.translate - anchor;
            const float length = std::hypot(displacement.x, displacement.y);
            if (!std::isfinite(length) || length < 1.0F) { return std::nullopt; }
            return RE::NiPoint3{displacement.x / length, displacement.y / length, 0.0F};
        }

        RE::NiPoint3 MainPosition(const RE::NiPoint3& anchor, const RE::NiPoint3& front, const Settings& settings)
        {
            const int index = std::clamp(static_cast<int>(settings.position), 0, 7);
            const float angle = index * std::numbers::pi_v<float> / 4.0F;
            const RE::NiPoint3 right{-front.y, front.x, 0.0F};
            const float depth = Bounded(settings.fine.depth, -kFineLimit, kFineLimit, 0.0F);
            const float horizontal = Bounded(settings.fine.horizontal, -kFineLimit, kFineLimit, 0.0F);
            const float vertical = Bounded(settings.fine.vertical, -kFineLimit, kFineLimit, 0.0F);
            return anchor + front * ((-std::cos(angle) * kMainDistance + depth) * kUnitsPerMetre) +
                right * ((std::sin(angle) * kMainDistance + horizontal) * kUnitsPerMetre) +
                RE::NiPoint3{0.0F, 0.0F, vertical * kUnitsPerMetre};
        }
    }

    void Stop()
    {
        Remove(lights.main);
        Remove(lights.face);
        lights = {};
    }

    UpdateResult Update(RE::Actor* subject, const Settings& settings)
    {
        if (!settings.MainOn() && !settings.FaceOn()) {
            Stop();
            return {};
        }

        auto* ui = RE::UI::GetSingleton();
        auto* player = RE::PlayerCharacter::GetSingleton();
        if (!ui || !player || !subject || subject->IsDeleted() || subject->IsDisabled() ||
            ui->IsMenuOpen(RE::MainMenu::MENU_NAME) || ui->IsMenuOpen(RE::LoadingMenu::MENU_NAME)) {
            Stop();
            return {Status::TargetUnavailable};
        }

        auto* playerCell = player->GetParentCell();
        auto* subjectCell = subject->GetParentCell();
        auto* root = subject->Get3D(false);
        if (!root || !playerCell || !subjectCell || !playerCell->IsAttached() || !subjectCell->IsAttached() ||
            (subjectCell != playerCell && (!subjectCell->IsExteriorCell() || !playerCell->IsExteriorCell() ||
                subject->GetWorldspace() != player->GetWorldspace()))) {
            Stop();
            return {Status::TargetUnavailable};
        }

        auto* scene = RE::BSShaderManager::State::GetSingleton().shadowSceneNode[0];
        if (!scene || (lights.scene && (scene != lights.scene.get() || playerCell->GetFormID() != lights.playerCell ||
            (subject->GetFormID() == lights.subject && subjectCell->GetFormID() != lights.subjectCell)))) {
            Stop();
            return {Status::SceneChanged};
        }
        if (lights.subject != subject->GetFormID()) { Stop(); }
        lights.scene.reset(scene);
        lights.playerCell = playerCell->GetFormID();
        lights.subjectCell = subjectCell->GetFormID();
        lights.subject = subject->GetFormID();

        auto* head = root->GetObjectByName(RE::BSFixedString("NPC Head [Head]"));
        auto* chest = root->GetObjectByName(RE::BSFixedString("NPC Spine2 [Spn2]"));
        const auto anchor = chest ? chest->world.translate : head ? head->world.translate :
            subject->GetPosition() + RE::NiPoint3{0.0F, 0.0F, 1.2F * kUnitsPerMetre};

        UpdateResult result{Status::Updated};
        const float strength = Bounded(settings.strength, 0.0F, kMaxStrength, 1.0F);
        if (!settings.MainOn() || strength == 0.0F) {
            Remove(lights.main);
        } else {
            if (!lights.front) { lights.front = CameraFront(anchor); }
            const auto position = lights.front ? std::optional{MainPosition(anchor, *lights.front, settings)} : std::nullopt;
            if (!position || !Finite(*position)) {
                Remove(lights.main);
                result.status = Status::TargetUnavailable;
            } else {
                result.mainActive = Apply(lights.main, "OutfitGallery:PhotoLight", *position, kMainRange, strength, settings.tint);
                if (!result.mainActive) { result.status = Status::RegistrationFailed; }
            }
        }

        const float faceStrength = Bounded(settings.faceStrength, 0.0F, kMaxStrength, kFaceStrengthDefault);
        if (!settings.FaceOn() || faceStrength == 0.0F) {
            Remove(lights.face);
        } else if (!head) {
            Remove(lights.face);
            if (result.status == Status::Updated) { result.status = Status::TargetUnavailable; }
        } else {
            // Head-local +Y is forward and +Z is up on the supported humanoid skeleton.
            const float height = Bounded(settings.faceHeight, -kFaceHeightLimit, kFaceHeightLimit, kFaceHeightDefault);
            const auto offset = head->world.rotate * RE::NiPoint3{0.0F, 0.45F * kUnitsPerMetre, height * kUnitsPerMetre};
            const auto position = head->world.translate + offset;
            if (!Finite(position)) {
                Remove(lights.face);
                if (result.status == Status::Updated) { result.status = Status::TargetUnavailable; }
            } else {
                const float range = Bounded(settings.faceRange, kFaceRangeMin, kFaceRangeMax, kFaceRangeDefault);
                result.faceActive = Apply(lights.face, "OutfitGallery:FaceLight", position, range, faceStrength, settings.faceTint);
                if (!result.faceActive) { result.status = Status::RegistrationFailed; }
            }
        }
        return result;
    }
}
