#pragma once
#include <cstdint>
#include <memory>
#include <algorithm>
#include <cmath>
namespace Gallery {
// Exact plugin/local-ID and typed lookup are validated by the caller. MGEF
// inherits TESForm::GetFormEditorID (empty at runtime), so it is not evidence.
constexpr bool UsableBathingEffect(bool resolved,bool deleted,bool scriptEffect) {
    return resolved && !deleted && scriptEffect;
}
// Actor's inherited MagicTarget base has a runtime-dependent position on
// SE / AE 1.6.629+. Never invoke its inherited member directly on Actor.
template<class Actor,class Effect>
bool ActorHasBathingEffect(Actor* actor,Effect* playerEffect,Effect* followerEffect) {
    if(!actor || !playerEffect || !followerEffect) return false;
    auto* target=actor->AsMagicTarget();
    return target && (target->HasMagicEffect(playerEffect) || target->HasMagicEffect(followerEffect));
}
enum class AppearancePauseReason : std::uint32_t { Bathing=1u, EmptyBody=2u };
// Actual inventory body slot, not the styled biped or a scene/mod-name guess.
constexpr bool ShouldPauseForEmptyBody(bool enabled,bool readable,bool bodyWorn,bool preview=false) {
    return enabled && readable && !bodyWorn && !preview;
}
constexpr std::uint32_t SetAppearancePauseReason(std::uint32_t mask,std::uint32_t reason,bool pause) {
    return pause?(mask|reason):(mask&~reason);
}
template<class T> std::shared_ptr<const T> VisibleAppearance(std::shared_ptr<const T> logical,std::uint32_t reasons) {
    return reasons?nullptr:logical;
}
template<class T> std::shared_ptr<const T> VisibleBathingAppearance(std::shared_ptr<const T> logical,
        std::shared_ptr<const T> bathing,std::uint32_t reasons) {
    constexpr auto bath=static_cast<std::uint32_t>(AppearancePauseReason::Bathing);
    if(reasons & ~bath) return nullptr;
    return (reasons & bath)?bathing:logical;
}
inline float NormalizeBathingRecoverySeconds(float seconds) {
    return std::isfinite(seconds)?std::clamp(seconds,0.f,5.f):1.5f;
}
inline std::uint64_t BathingRecoveryDelayMs(float seconds) {
    return static_cast<std::uint64_t>(NormalizeBathingRecoverySeconds(seconds)*1000.f+.5f);
}
// Transient game-thread state, recomputed from actual effects after every load.
struct BathingRecovery {
    bool active{};
    std::uint64_t lastActive{};
    bool Observe(bool enabled,bool bathing,std::uint64_t now,std::uint64_t delayMs=1500) {
        if(!enabled) {active=false;lastActive=0;return false;}
        if(bathing) {active=true;lastActive=now;return true;}
        if(active && now>=lastActive && now-lastActive<std::min<std::uint64_t>(delayMs,5000)) return true;
        active=false;lastActive=0;return false;
    }
};
}
