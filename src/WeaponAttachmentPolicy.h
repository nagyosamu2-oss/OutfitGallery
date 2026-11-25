#pragma once
#include <span>
#include <cstdint>
namespace Gallery::WeaponAttachmentPolicy {
struct Entry {bool pending{},selected{},heldInHand{};};
enum class Decision {NoPending,Flush,ForeignPending,NotHeld};
inline Decision Decide(std::span<const Entry> entries) {
    bool pending=false;
    for(const auto& e:entries)if(e.pending) {
        pending=true;
        if(!e.selected)return Decision::ForeignPending;
        if(!e.heldInHand)return Decision::NotHeld;
    }
    return pending?Decision::Flush:Decision::NoPending;
}
constexpr std::uint64_t BodyHash(std::span<const std::uint8_t> bytes) {
    std::uint64_t result=14695981039346656037ull;
    for(auto b:bytes)result=(result^b)*1099511628211ull;
    return result;
}
}
