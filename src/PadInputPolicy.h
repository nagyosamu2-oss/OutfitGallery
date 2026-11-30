#pragma once
#include <array>
#include <cstdint>
namespace PadInputPolicy {
inline unsigned SelectSource(unsigned raw,unsigned translated,unsigned mapped) {
    return (raw & ~mapped) | (translated & mapped);
}
// Ignore the opening button on the release frame too: UI translation can lag
// the physical release and still report an edge during that frame.
inline unsigned RemainingOpeningBlock(unsigned blocked,unsigned physicalHeld,unsigned translatedHeld) {
    return blocked & (physicalHeld | translatedHeld);
}
inline bool MayReleaseFocus(unsigned fresh,bool modal,bool binding,bool mouseDown) {
    return fresh && !modal && !binding && !mouseDown;
}
// Apply the pre-release mask to deferred subkey taps too, not only UI edges.
inline unsigned MergeDeferred(unsigned edges,unsigned deferred,unsigned blocked) {
    return edges | (deferred & ~blocked);
}
struct RepeatState {
    std::array<std::uint64_t,18> next{};
    void Reset() {next.fill(0);}
    unsigned Update(unsigned edges,unsigned held,std::uint64_t now) {
        unsigned repeat=edges;
        for(unsigned n=0;n<18;++n) {
            const auto bit=1u<<n;
            if(edges&bit) next[n]=now+350;
            else if((held&bit) && now>=next[n]) {repeat|=bit;next[n]=now+100;}
            if(!(held&bit)) next[n]=now+350;
        }
        return repeat;
    }
};
// Release-only tap: a held open/close binding must not also change columns.
struct ShortPress {
    bool armed{};std::uint64_t since{};
    void Reset(){armed=false;}
    bool Update(bool edge,bool held,bool allowed,std::uint64_t now,std::uint64_t limit) {
        if(!allowed){Reset();return false;}
        if(edge){armed=true;since=now;}
        if(!armed)return false;
        if(held && now-since>=limit){Reset();return false;}
        if(!held){const bool tap=now-since<limit;Reset();return tap;}
        return false;
    }
};
}
