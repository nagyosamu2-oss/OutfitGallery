#pragma once
namespace Gallery::VoiceAvailabilityPolicy {
// Registration remains strict. Application can skip any unavailable voice;
// its filtered result is checked before performing equipment mutations.
constexpr bool MustFail(bool strict,bool){return strict;}
}
