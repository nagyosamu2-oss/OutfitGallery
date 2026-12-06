#pragma once
#include "PhotoLighting.h"
#include <cstdint>
#include <mutex>

namespace Gallery::PhotoLighting {
// UI publishes values only; all engine light operations remain on Gallery's game task.
class Session {
public:
    struct Snapshot {Settings settings;std::uint64_t revision{},applied{};Status status{Status::Off};};
    Snapshot Read() const {std::scoped_lock lock(mutex);return state;}
    bool Publish(std::uint64_t revision,const Settings& settings) {
        std::scoped_lock lock(mutex);
        if(!accepting || revision!=state.revision)return false; // rejects UI work begun before close/load
        state.settings=settings;++state.revision;return true;
    }
    bool EnableLighting() {
        std::scoped_lock lock(mutex);
        if(!accepting)return false;
        state.settings.enabled=true;
        if(!std::isfinite(state.settings.strength) || state.settings.strength<=0)state.settings.strength=1.f;
        ++state.revision;return true;
    }
    void Begin() {std::scoped_lock lock(mutex);accepting=true;++state.revision;}
    void Reset() {
        std::scoped_lock lock(mutex);
        accepting=false;
        state.settings.enabled=false;
        state.status=Status::Off;++state.revision;
    }
    template<class Update> void Apply(Update update) {
        std::scoped_lock lock(mutex);
        const auto result=update(state.settings);
        if(result.status!=Status::Off || state.status==Status::Updated)state.status=result.status;
        if(result.status!=Status::Updated && result.status!=Status::Off) {
            state.settings.enabled=false;
            ++state.revision; // failure cannot automatically relight in the next frame
        }
        state.applied=state.revision;
    }
private:
    mutable std::mutex mutex;
    bool accepting{};
    Snapshot state;
};
class CaptureGate {
public:
    bool Observe(std::uint64_t requested,std::uint64_t applied) {
        if(requested!=last || requested!=applied) {last=requested;frames=0;return false;}
        // Observe two rendered frames after the game thread applied this revision.
        frames=std::min(frames+1,2u);return frames>=2;
    }
private:
    std::uint64_t last{};
    unsigned frames{};
};
}
