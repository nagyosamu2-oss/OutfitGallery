#include "PhotoEffects.h"
#include "PhotoEffectMotion.h"
#include "PhotoLightingSession.h"

#include <cassert>
#include <limits>

int main() {
    assert(Gallery::PhotoEffects::PhotoEffectSettings{}.size==1.30f);
    using namespace Gallery::PhotoEffects;
    for (const auto type : kPhotoEffectDisplayOrder) {
        assert(PhotoEffectTypeFromDisplayIndex(PhotoEffectDisplayIndex(type)) == type);
        for (int preset = kPhotoEffectMotionPresetMin; preset <= kPhotoEffectMotionPresetMax; ++preset) {
            PhotoEffectSettings settings;
            settings.type = type;
            ApplyPhotoEffectMotionPreset(settings, static_cast<PhotoEffectMotionPreset>(preset));
            assert(ValidPhotoEffectSettings(settings));
            assert(std::isfinite(SamplePhotoEffectMotion(settings, {1, 0, 0}).gravityStrength));
            assert(std::isfinite(PhotoEffectOrbitAngle(settings, 1.f)));
        }
    }
    for(const auto type:kPhotoEffectDisplayOrder)for(int preset=kPhotoEffectMotionPresetMin;preset<=kPhotoEffectMotionPresetMax;++preset)for(bool enabled:{false,true}) {
        PhotoEffectSettings edited;edited.type=type;edited.enabled=enabled;
        edited.motionPreset=static_cast<PhotoEffectMotionPreset>(preset);
        edited.size=2.f;edited.density=3.f;edited.spread=3.f;edited.opacity=.2f;edited.brightness=.5f;
        edited.verticalOffset=-1.f;edited.motionSpeed=2.f;edited.verticalMovement=1.f;edited.orbitDirection=-1;
        ResetPhotoEffectSettings(edited);
        assert(edited.enabled==enabled && edited.type==type && edited.size==1.30f);
        assert(edited.density==2.f && edited.spread==1.f && edited.opacity==1.f && edited.brightness==1.f);
        assert(edited.motionPreset==(preset==static_cast<int>(PhotoEffectMotionPreset::Custom)?PhotoEffectMotionPreset::Gentle:static_cast<PhotoEffectMotionPreset>(preset)));
        assert(ValidPhotoEffectSettings(edited));
        if(edited.motionPreset==PhotoEffectMotionPreset::Gentle)assert((edited.verticalMovement<0)==(type==PhotoEffectType::SnowCrystals));
        if(edited.motionPreset==PhotoEffectMotionPreset::Orbit)assert(edited.orbit && edited.orbitDirection==1);
    }
    for (int lifetime = 0; lifetime < kPhotoEffectLifetimeVariantCount; ++lifetime) {
        assert(PhotoEffectLifetimeVariant(PhotoEffectLifetimeFromVariant(lifetime)) == lifetime);
    }

    Session session;
    Gallery::PhotoLighting::CaptureGate gate;
    session.Begin();
    auto snapshot = session.Read();
    auto settings = snapshot.settings;
    settings.enabled = true;
    settings.density = std::numeric_limits<float>::quiet_NaN();
    assert(!session.Publish(snapshot.revision, settings));
    settings.density = 2.5f;
    settings.type = PhotoEffectType::SnowCrystals;
    assert(session.Publish(snapshot.revision, settings));
    assert(!session.Publish(snapshot.revision, settings));
    session.Apply([](const auto& requested) {
        assert(requested.enabled && requested.type == PhotoEffectType::SnowCrystals);
        return Status::Starting;
    });
    snapshot = session.Read();
    for (int frame = 0; frame < 4; ++frame) assert(!gate.Observe(snapshot.revision, snapshot.applied));
    session.Apply([](const auto&) { return Status::Ready; });
    snapshot = session.Read();
    assert(!gate.Observe(snapshot.revision, snapshot.applied));
    assert(gate.Observe(snapshot.revision, snapshot.applied));
    settings.type = PhotoEffectType::BlackFeathers;
    assert(session.Publish(snapshot.revision, settings));
    snapshot = session.Read();
    assert(!gate.Observe(snapshot.revision, snapshot.applied));
    session.Apply([](const auto&) { return Status::Unavailable; });
    session.Apply([](const auto&) {
        assert(false);
        return Status::Ready;
    });
    assert(session.Read().status == Status::Unavailable);
    session.Reset();
    assert(!session.Publish(snapshot.revision, settings));
    session.Begin();
    snapshot = session.Read();
    assert(!snapshot.settings.enabled && snapshot.settings.type == PhotoEffectType::BlackFeathers);
    assert(snapshot.settings.density == 2.5f);
    session.Apply([](const auto& requested) {
        assert(!requested.enabled);
        return Status::Off;
    });
    snapshot = session.Read();
    assert(!gate.Observe(snapshot.revision, snapshot.applied));
    assert(!gate.Observe(snapshot.revision, snapshot.applied));
    assert(gate.Observe(snapshot.revision, snapshot.applied));
}
