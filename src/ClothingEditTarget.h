#pragma once
#include <cstdint>
namespace Gallery {
// Renderer queues value identities only. Reject stale requests rather than
// applying one actor's editor selection to another studio target.
constexpr bool ClothingEditTargetMatches(unsigned session,unsigned currentSession,
        std::uint32_t expected,std::uint32_t actor,std::uint32_t studioActor) {
    return session==currentSession && expected!=0 && expected==actor && expected==studioActor;
}
}
