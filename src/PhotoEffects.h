// SPDX-License-Identifier: GPL-3.0-or-later
// Adapted from Screenshot Lighting Assistant, copyright (c) 2026 kota (@kotaSkyrim).
#pragma once

#include "PhotoEffectSettings.h"
#include <cstdint>
#include <mutex>

namespace RE { class Actor; }

namespace Gallery::PhotoEffects {
enum class Status { Off, Starting, Ready, Unavailable };

class Session {
public:
    struct Snapshot {
        PhotoEffectSettings settings;
        std::uint64_t revision{}, applied{};
        Status status{Status::Off};
    };

    Snapshot Read() const {
        std::scoped_lock lock(mutex);
        return state;
    }

    void Begin() {
        std::scoped_lock lock(mutex);
        accepting = true;
        Disarm();
    }

    void Reset() {
        std::scoped_lock lock(mutex);
        accepting = false;
        Disarm();
    }

    bool Publish(std::uint64_t revision, const PhotoEffectSettings& settings) {
        std::scoped_lock lock(mutex);
        if (!accepting || revision != state.revision || !ValidPhotoEffectSettings(settings)) return false;
        if (settings == state.settings) return true;
        state.settings = settings;
        state.status = settings.enabled ? Status::Starting : Status::Off;
        ++state.revision;
        return true;
    }

    template <class Update> void Apply(Update update) {
        std::scoped_lock lock(mutex);
        if (!accepting || state.status == Status::Unavailable) return;
        state.status = update(state.settings);
        state.applied = state.status == Status::Starting ? 0 : state.revision;
    }

private:
    void Disarm() {
        state.settings.enabled = false;
        state.status = Status::Off;
        ++state.revision;
    }

    mutable std::mutex mutex;
    bool accepting{};
    Snapshot state;
};

// Called only from Gallery's game task and load cleanup.
Status Update(RE::Actor* subject, const PhotoEffectSettings& settings, bool timeFrozen);
void Stop();
}
