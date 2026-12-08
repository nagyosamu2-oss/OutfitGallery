#pragma once
#include "Presets.h"
#include "AutoRandom.h"
#include <nlohmann/json.hpp>
namespace Gallery::FollowerAuto {
constexpr unsigned Limit=2; // Enabled followers, including paused ones.
constexpr unsigned StorageLimit=256;
constexpr unsigned Record=0x46415554; // FAUT, separate from FOUT
// A load resets timers/policies, not the follower's persisted display identity.
template<class Entry>void ResetRuntimeEntry(Entry& entry) {
    const auto settings=entry.settings;const auto name=entry.name;const auto revision=entry.revision+1;
    entry={};entry.settings=settings;entry.name=name;entry.revision=revision;
}
inline void RememberName(std::string& stored,const char* current) {
    if(current && *current)stored=current;
}
// Transient arrival checks, never persisted. At most two reads and one repair
// per cell/load transition, plus one early same-outfit check/repair.
struct ArrivalCheck {
    std::uint32_t cell{};
    bool loaded{}, loading{}, pending{}, earlyPending{};
    unsigned checks{};
    std::uint64_t readySince{};
    void Observe(std::uint32_t currentCell,bool isLoaded,bool loadingMenu) {
        if(isLoaded && (!loaded || cell!=currentCell || (loading && !loadingMenu))) {
            earlyPending=cell!=0;
            pending=true;checks=0;readySince=0;
        }
        cell=currentCell;loaded=isLoaded;loading=loadingMenu;
        if(!isLoaded || loadingMenu) readySince=0;
    }
    void Block() {readySince=0;}
    void Cancel() {pending=false;earlyPending=false;readySince=0;}
    bool EarlyReady(bool handled,int stable,int place,const std::string& lastPhoto,const std::string& photo) const {
        return pending && earlyPending && handled && stable==place && !photo.empty() && lastPhoto==photo;
    }
    void EarlyChecked() {earlyPending=false;}
    bool Ready(std::uint64_t now) {
        if(!pending) return false;
        if(!readySince) readySince=now;
        return now-readySince>=(checks?5000u:2000u);
    }
    void Checked() {if(++checks>=2) pending=false;}
};
inline void Validate(const AutoOutfitSettings& s) {
    if(s.delaySeconds<0 || s.delaySeconds>10 || s.columns<3 || s.columns>6 ||
       s.sneakDelaySeconds<0 || s.sneakDelaySeconds>5 || s.combatIntervalSeconds<2 || s.combatIntervalSeconds>10 ||
       s.ostimRecoverySeconds<5 || s.ostimRecoverySeconds>30) throw std::runtime_error("Invalid follower automatic settings");
    for(const auto& p:s.slots)if(AutoRandom::IsRandom(p) && !AutoRandom::CategoryID(p))throw std::runtime_error("Invalid random outfit tab");
    for(const auto& p:s.slots) if(!p.empty() && (p.size()>240 || p.find_first_of("/\\:")!=std::string::npos ||
        p.find('\0')!=std::string::npos || std::filesystem::path(p).extension()!=".png")) throw std::runtime_error("Invalid follower outfit photo");
    if(!s.slots[28].empty() || !s.slots[29].empty()) throw std::runtime_error("Follower cold region outfits are not supported");
    if(!s.slots[30].empty()) throw std::runtime_error("Follower bathing appearance is not supported in this trial");
    for(unsigned i=23;i<=25;++i) if(!s.slots[i].empty()) throw std::runtime_error("Follower crafting outfits are not supported");
}
inline std::string Encode(const AutoOutfitSettings& s) {
    Validate(s);
    // Keep the existing 27-slot array readable by 2.2.1 on rollback.
    std::array<std::string,27> legacy{};
    std::copy_n(s.slots.begin(),legacy.size(),legacy.begin());
    return nlohmann::json{{"slots",legacy},{"sleepPhoto",s.slots[27]},{"delay",s.delaySeconds},{"columns",s.columns},{"recovery",s.ostimRecoverySeconds},
        {"enabled",s.enabled},{"paused",s.paused},{"combat",s.combatEnabled},{"hide",s.hideAssignButtons},
        {"sneak",s.sneakDelaySeconds},{"interval",s.combatIntervalSeconds}}.dump();
}
inline AutoOutfitSettings Decode(const std::string& bytes) {
    if(bytes.size()>8192) throw std::runtime_error("Follower automatic settings too large");
    const auto j=nlohmann::json::parse(bytes);
    for(auto key:{"enabled","paused","combat","hide"}) if(!j.at(key).is_boolean()) throw std::runtime_error("Invalid follower toggle");
    for(auto key:{"delay","columns","recovery","sneak","interval"})
        if(!j.at(key).is_number_integer() || j.at(key)<0 || j.at(key)>30) throw std::runtime_error("Invalid follower setting");
    AutoOutfitSettings s;
    if(!j.at("slots").is_array() || j.at("slots").size()!=27) throw std::runtime_error("Invalid follower slots");
    const auto legacy=j.at("slots").get<std::array<std::string,27>>();
    std::copy(legacy.begin(),legacy.end(),s.slots.begin());
    s.slots[27]=j.value("sleepPhoto",std::string{});
    s.delaySeconds=j.at("delay"); s.columns=j.at("columns"); s.ostimRecoverySeconds=j.at("recovery");
    s.enabled=j.at("enabled"); s.paused=j.at("paused"); s.combatEnabled=j.at("combat"); s.hideAssignButtons=j.at("hide");
    s.sneakDelaySeconds=j.at("sneak"); s.combatIntervalSeconds=j.at("interval"); Validate(s); return s;
}
template<class Entries>std::size_t EnabledCount(const Entries& entries) {
    std::size_t count{};for(const auto& [id,e]:entries)if(e.settings.enabled)++count;return count;
}
inline bool CanEnable(std::size_t enabled,bool alreadyEnabled) {return alreadyEnabled || enabled<Limit;}
inline bool CanRegister(std::size_t count,bool exists) {return exists || count<StorageLimit;}
// One mutation at a time, even when player and followers become due together.
inline bool MayApply(std::uint64_t now,std::uint64_t next,bool verifying) {return !verifying && now>=next;}
inline bool PollPlayer(std::uint64_t now,std::uint64_t next,bool beforeFollowers) {return beforeFollowers || now>=next;}
}
