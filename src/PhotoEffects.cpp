// SPDX-License-Identifier: GPL-3.0-or-later
// Adapted from Screenshot Lighting Assistant, copyright (c) 2026 kota (@kotaSkyrim).
#include "PhotoEffects.h"
#include "PhotoEffectMotion.h"

#include <RE/Skyrim.h>
#include <SKSE/SKSE.h>
#include <array>
#include <chrono>
#include <format>
#include <optional>
#include <vector>

namespace Gallery::PhotoEffects {
namespace {
using Clock = std::chrono::steady_clock;
constexpr float metresToUnits = 128.0F / 1.8288F;
constexpr float effectLifetime = 3600.0F;

std::string PhotoEffectMeshPath(PhotoEffectType type, int lifetimeVariant,
    bool orbit, int orbitDirection)
{
    constexpr std::array lifetimePercent{50, 75, 100, 125, 150, 175, 200};
    const char* effect = type == PhotoEffectType::SakuraPetals ? "sakura_petals" :
        type == PhotoEffectType::MagicStars ? "magic_stars" :
        type == PhotoEffectType::AutumnLeaves ? "autumn_leaves" :
        type == PhotoEffectType::SnowCrystals ? "snow_crystals" :
        type == PhotoEffectType::WhiteFeathers ? "white_feathers" :
        type == PhotoEffectType::BlackFeathers ? "black_feathers" :
        type == PhotoEffectType::PopStars ? "pop_stars" : "luminous_motes";
    const char* motionSuffix = !orbit ? "" :
        (orbitDirection < 0 ? "_orbit_ccw" : "_orbit_cw");
    // Always load the high-capacity mesh. Its posed emitter-rate
    // interpolator is overwritten below, so density is continuous while
    // the particle capacity remains sufficient at the maximum lifetime.
    return std::format("OutfitGallery\\PhotoEffects\\{}_high{}_l{:03}.nif",
        effect, motionSuffix,
        lifetimePercent[static_cast<std::size_t>(lifetimeVariant)]);
}

std::vector<RE::NiParticleSystem*> FindPhotoEffectParticleSystems(
    RE::NiAVObject* object, PhotoEffectType type)
{
    std::vector<RE::NiParticleSystem*> result;
    if (!object) { return result; }

    const auto addNamed = [&](const std::string& name) {
        auto* named = object->GetObjectByName(RE::BSFixedString{name});
        auto* particles = named ? named->AsParticlesGeom() : nullptr;
        if (auto* system = netimmerse_cast<RE::NiParticleSystem*>(particles)) {
            result.push_back(system);
        }
    };
    if (type == PhotoEffectType::AutumnLeaves) {
        for (std::size_t index = 1; index <= 4; ++index) {
            addNamed(std::format("OGP Autumn Leaves Particles {}", index));
        }
    } else if (IsFeatherPhotoEffect(type)) {
        for (std::size_t index = 1; index <= 4; ++index) {
            addNamed(std::format("OGP White Feathers Particles {}", index));
        }
    } else if (type == PhotoEffectType::PopStars) {
        for (std::size_t index = 1; index <= 4; ++index) {
            addNamed(std::format("OGP Pop Stars Particles {}", index));
        }
    } else if (type == PhotoEffectType::SnowCrystals) {
        for (std::size_t index = 1; index <= 4; ++index) {
            addNamed(std::format("OGP Snow Crystals Particles {}", index));
        }
    } else {
        addNamed(type == PhotoEffectType::SakuraPetals ?
            "OGP Sakura Petals Particles" : type == PhotoEffectType::MagicStars ?
            "OGP Magic Stars Particles" : "OGP Luminous Motes Particles");
    }
    return result;
}

RE::NiAVObject* FindPhotoEffectEmitterNode(RE::NiAVObject* object,
    PhotoEffectType type)
{
    if (!object) { return nullptr; }
    const RE::BSFixedString name(type == PhotoEffectType::SakuraPetals ?
        "OGP Sakura Petals Emitter" : type == PhotoEffectType::MagicStars ?
        "OGP Magic Stars Emitter" : type == PhotoEffectType::AutumnLeaves ?
        "OGP Autumn Leaves Emitter" : IsFeatherPhotoEffect(type) ?
        "OGP White Feathers Emitter" : type == PhotoEffectType::PopStars ?
        "OGP Pop Stars Emitter" : type == PhotoEffectType::SnowCrystals ?
        "OGP Snow Crystals Emitter" : "OGP Luminous Motes Emitter");
    return object->GetObjectByName(name);
}

RE::NiPSysGravityModifier* FindPhotoEffectGravity(RE::NiParticleSystem* system)
{
    if (!system) { return nullptr; }
    for (auto& modifier : system->GetParticleSystemRuntimeData().modifierList) {
        if (auto* gravity = netimmerse_cast<RE::NiPSysGravityModifier*>(modifier.get())) {
            return gravity;
        }
    }
    return nullptr;
}

RE::NiFloatInterpolator* FindPhotoEffectEmissionRate(RE::NiParticleSystem* system)
{
    if (!system) { return nullptr; }
    for (auto* controller = system->GetControllers(); controller;
        controller = controller->GetNext()) {
        auto* interpolated = netimmerse_cast<RE::NiInterpController*>(controller);
        if (!interpolated) { continue; }
        const auto count = interpolated->GetInterpolatorCount();
        for (std::uint16_t index = 0; index < count; ++index) {
            auto* value = netimmerse_cast<RE::NiFloatInterpolator*>(
                interpolated->GetInterpolator(index));
            // The authored emitter uses one posed float. Refuse to edit an
            // animated curve belonging to an unexpected controller.
            if (value && !value->floatData) { return value; }
        }
    }
    return nullptr;
}

void ApplyPhotoEffectParticleSize(RE::NiParticleSystem* system, float size)
{
    if (!system) { return; }
    auto* particleData = system->GetParticlesRuntimeData().particleData.get();
    if (!particleData) { return; }
    auto& runtimeData = particleData->GetParticlesRuntimeData();
    if (!runtimeData.sizes) { return; }

    // NiPSysData owns one size multiplier per particle slot. Writing the
    // requested multiplier here changes the billboard itself without
    // scaling world-space positions around the exterior cell origin.
    std::fill_n(runtimeData.sizes, runtimeData.maxNumVertices, size);
}

struct OwnedEffectShader {
    RE::NiPointer<RE::BSEffectShaderProperty> property;
};

std::optional<OwnedEffectShader> FindPhotoEffectShader(RE::NiParticleSystem* system)
{
    if (!system) { return std::nullopt; }
    auto* base = system->GetGeometryRuntimeData().shaderProperty.get();
    auto* property = base ? netimmerse_cast<RE::BSEffectShaderProperty*>(base) : nullptr;
    auto* material = property ? property->GetMaterial() : nullptr;
    if (!property || !material) { return std::nullopt; }
    return OwnedEffectShader{RE::NiPointer<RE::BSEffectShaderProperty>{property}};
}

void ApplyPhotoEffectAppearance(OwnedEffectShader& shader, PhotoEffectType type,
    float opacity, float brightness)
{
    if (!shader.property) { return; }
    auto* material = shader.property->GetMaterial();
    if (!material) { return; }

    // Skyrim's effect-shader path applies base-colour alpha and then
    // source-alpha blending, producing an extra alpha attenuation. Remove
    // that internal factor from colour intensity while leaving coverage
    // at the requested opacity. This makes the UI's opacity x brightness
    // guide useful without respawning or moving live particles.
    const auto tint = PhotoEffectTint(type);
    // The imported particle models author a white base colour. Use the authored
    // values directly so a respawn never reapplies a previously adjusted tint.
    material->baseColor.red = tint.red;
    material->baseColor.green = tint.green;
    material->baseColor.blue = tint.blue;
    material->baseColor.alpha = opacity;
    material->baseColorScale = (type == PhotoEffectType::AutumnLeaves ? 0.88F :
        type == PhotoEffectType::PopStars ? 0.86F : 1.0F) *
        PhotoEffectMaterialBrightnessScale(opacity, brightness);
}

struct ParticleField {
    RE::NiPointer<RE::BSTempEffectParticle> effect;
    RE::NiPointer<RE::NiAVObject> subjectRoot;
    RE::NiPointer<RE::NiAVObject> object;
    RE::NiPointer<RE::NiAVObject> emitter;
    RE::FormID playerCell{}, cell{}, subject{};
    std::vector<RE::NiPointer<RE::NiParticleSystem>> systems;
    std::vector<RE::NiPointer<RE::NiPSysGravityModifier>> gravities;
    std::vector<RE::NiPointer<RE::NiFloatInterpolator>> rates;
    std::vector<OwnedEffectShader> shaders;
    std::optional<PhotoEffectSettings> appliedSettings;
    const char* mesh{};
    Clock::time_point started{};
    bool emitted{};
} field;

// Stable storage for the name passed to Skyrim's asynchronous model loader.
const char* MeshPath(const PhotoEffectSettings& settings) {
    constexpr auto variants = kPhotoEffectLifetimeVariantCount;
    static const auto paths = [] {
        std::array<std::array<std::array<std::string, variants>, 3>, kPhotoEffectDisplayOrder.size()> result;
        for (const auto type : kPhotoEffectDisplayOrder) {
            for (int motion = 0; motion < 3; ++motion) {
                for (int lifetime = 0; lifetime < variants; ++lifetime) {
                    result[static_cast<int>(type)][motion][lifetime] =
                        PhotoEffectMeshPath(type, lifetime, motion != 0, motion == 2 ? -1 : 1);
                }
            }
        }
        return result;
    }();
    const auto motion = settings.orbit ? (settings.orbitDirection < 0 ? 2 : 1) : 0;
    return paths[static_cast<int>(settings.type)][motion][PhotoEffectLifetimeVariant(settings.lifetime)].c_str();
}

RE::NiPoint3 Anchor(RE::Actor& subject, RE::NiAVObject& root) {
    if (const auto* chest = root.GetObjectByName(RE::BSFixedString("NPC Spine2 [Spn2]"))) {
        return chest->world.translate;
    }
    if (const auto* head = root.GetObjectByName(RE::BSFixedString("NPC Head [Head]"))) {
        return head->world.translate;
    }
    auto position = subject.GetPosition();
    position.z += 1.2F * metresToUnits;
    return position;
}

bool DiscoverComponents(RE::NiAVObject& object, PhotoEffectType type) {
    if (field.object.get() == &object) return true;
    auto* emitter = FindPhotoEffectEmitterNode(&object, type);
    auto systems = FindPhotoEffectParticleSystems(&object, type);
    if (!emitter || systems.size() != (IsFourIdentityPhotoEffect(type) ? 4U : 1U)) return false;

    std::vector<RE::NiPointer<RE::NiPSysGravityModifier>> gravities;
    std::vector<RE::NiPointer<RE::NiFloatInterpolator>> rates;
    std::vector<OwnedEffectShader> shaders;
    for (auto* system : systems) {
        auto* gravity = FindPhotoEffectGravity(system);
        auto* rate = FindPhotoEffectEmissionRate(system);
        auto shader = FindPhotoEffectShader(system);
        const auto& data = system->GetParticlesRuntimeData().particleData;
        if (!gravity || !rate || !shader || !data || !data->GetParticlesRuntimeData().sizes) return false;
        gravities.emplace_back(gravity);
        rates.emplace_back(rate);
        shaders.emplace_back(std::move(*shader));
    }
    field.systems.clear();
    for (auto* system : systems) field.systems.emplace_back(system);
    field.gravities = std::move(gravities);
    field.rates = std::move(rates);
    field.shaders = std::move(shaders);
    field.emitter.reset(emitter);
    field.object.reset(&object);
    field.appliedSettings.reset();
    field.emitted = false;
    return true;
}

void ApplySettings(const PhotoEffectSettings& settings) {
    if (field.appliedSettings == settings) return;
    const float ratePerSystem = PhotoEffectEmissionRate(settings.type, settings.density) /
        static_cast<float>(field.rates.size());
    for (auto& rate : field.rates) rate->floatValue = ratePerSystem;
    field.emitter->local.scale = settings.spread;
    for (auto& system : field.systems) {
        // Scale the spawning box without scaling live world-space positions.
        system->local.scale = PhotoEffectSpreadCompensation(settings.spread);
    }
    for (auto& shader : field.shaders) {
        ApplyPhotoEffectAppearance(shader, settings.type, settings.opacity, settings.brightness);
    }
    field.appliedSettings = settings;
}

Status Fail(const char* reason) {
    Stop();
    SKSE::log::warn("OG-PHOTO-EFFECTS stopped: {}", reason);
    return Status::Unavailable;
}
}

void Stop() {
    if (field.effect) {
        field.effect->lifetime = 0.0F;
        if (auto* object = field.effect->particleObject.get()) object->SetAppCulled(true);
        field.effect->Detach();
        SKSE::log::info("OG-PHOTO-EFFECTS removed");
    }
    field = {};
}

Status Update(RE::Actor* subject, const PhotoEffectSettings& settings, bool timeFrozen) {
    if (!settings.enabled) {
        Stop();
        return Status::Off;
    }

    auto* player = RE::PlayerCharacter::GetSingleton();
    auto* ui = RE::UI::GetSingleton();
    auto* camera = RE::PlayerCamera::GetSingleton();
    auto* root = subject ? subject->Get3D(false) : nullptr;
    auto* cell = subject ? subject->GetParentCell() : nullptr;
    auto* playerCell = player ? player->GetParentCell() : nullptr;
    if (!ui || !camera || !camera->cameraRoot || !root || !cell || !playerCell ||
        !cell->IsAttached() || !playerCell->IsAttached() ||
        ui->IsMenuOpen(RE::MainMenu::MENU_NAME) || ui->IsMenuOpen(RE::LoadingMenu::MENU_NAME)) {
        return Fail("target or scene unavailable");
    }

    const auto subjectID = subject->GetFormID();
    const auto cellID = cell->GetFormID();
    const auto playerCellID = playerCell->GetFormID();
    if (field.effect && (field.subject != subjectID || field.subjectRoot.get() != root ||
        field.cell != cellID || field.playerCell != playerCellID)) {
        return Fail("target or scene changed");
    }
    const auto* mesh = MeshPath(settings);
    if (field.effect && (field.mesh != mesh || field.effect->lifetime <= 0.0F ||
        field.effect->age >= field.effect->lifetime - 5.0F)) Stop();

    const auto anchor = Anchor(*subject, *root);
    auto position = anchor;
    position.z += settings.verticalOffset * metresToUnits;
    if (!std::isfinite(position.x) || !std::isfinite(position.y) || !std::isfinite(position.z)) {
        return Fail("target position unavailable");
    }
    if (!field.effect) {
        const std::string resourcePath = std::string("Meshes\\") + mesh;
        RE::BSResourceNiBinaryStream stream(resourcePath);
        if (!stream.good()) return Fail("particle mesh unavailable");
        auto* effect = cell->PlaceParticleEffect(effectLifetime, mesh,
            RE::NiMatrix3{}, position, 1.0F, 0, nullptr);
        if (!effect) return Fail("particle placement failed");
        field.effect.reset(effect);
        field.subjectRoot.reset(root);
        field.subject = subjectID;
        field.cell = cellID;
        field.playerCell = playerCellID;
        field.mesh = mesh;
        field.started = Clock::now();
        SKSE::log::info("OG-PHOTO-EFFECTS spawning {} for {:08X}", mesh, subjectID);
    }

    field.effect->particleEffectTransform.translate = position;
    if (auto* object = field.effect->particleObject.get(); object && DiscoverComponents(*object, settings.type)) {
        object->local.translate = position;
        object->local.rotate = RE::NiMatrix3{};
        if (settings.orbit) object->local.rotate.MakeZRotation(PhotoEffectOrbitAngle(settings, field.effect->age));
        ApplySettings(settings);
        const auto cameraPosition = camera->cameraRoot->world.translate;
        const float x = cameraPosition.x - anchor.x;
        const float y = cameraPosition.y - anchor.y;
        const float length = std::hypot(x, y);
        const LightVector right = std::isfinite(length) && length >= 1.0F ?
            LightVector{-y / length, x / length, 0.0F} : LightVector{};
        const auto motion = SamplePhotoEffectMotion(settings, right);
        for (auto& gravity : field.gravities) {
            gravity->gravityAxis = {motion.gravityAxis.x, motion.gravityAxis.y, motion.gravityAxis.z};
            gravity->strength = motion.gravityStrength;
            gravity->turbulence = motion.turbulence;
            gravity->scale = motion.turbulenceScale;
            gravity->worldAligned = true;
        }
        for (auto& system : field.systems) {
            // Apply to slots every tick so newly emitted particles adopt the size.
            ApplyPhotoEffectParticleSize(system.get(), settings.size);
            const auto& data = system->GetParticlesRuntimeData().particleData;
            if (data && data->GetActiveVertexCount() > 0 && !field.emitted) {
                field.emitted = true;
                SKSE::log::info("OG-PHOTO-EFFECTS ready");
            }
        }
        RE::NiUpdateData update{field.effect->age, RE::NiUpdateData::Flag::kDirty};
        object->UpdateTransformAndBounds(update);
        object->SetAppCulled(false);
        if (field.emitted) return Status::Ready;
    }
    if (timeFrozen) field.started = Clock::now();
    if (Clock::now() - field.started > std::chrono::seconds(8)) {
        return Fail("timed out waiting for particle emission");
    }
    return Status::Starting;
}
}
