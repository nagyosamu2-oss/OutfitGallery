#pragma once
#include <cstdint>
namespace Gallery {
// Successful listener registration is process-wide; failed requests can recover
// at a later lifecycle point or user open, without a polling loop.
struct SmoothCamHandshake {
    bool listenerRegistered{};
    bool requested{};
    std::uint64_t lastRequest{};
    unsigned attempts{};
    template<class Register> bool RegisterOnce(Register registerListener) {
        if (!listenerRegistered) listenerRegistered=registerListener();
        return listenerRegistered;
    }
    template<class Register,class Request,class Ready,class Report>
    bool Ensure(bool moduleLoaded,std::uint64_t now,Register registerListener,
                Request request,Ready ready,Report report) {
        if (ready()) return true;
        if (!moduleLoaded) return false;
        if (requested && (now<lastRequest || now-lastRequest<1000)) return false;
        requested=true; lastRequest=now; ++attempts;
        const bool listening=RegisterOnce(registerListener);
        const bool dispatched=listening && request();
        const bool acquired=ready(); // Dispatch may synchronously invoke callback.
        report(attempts,listening,dispatched,acquired);
        return acquired;
    }
};
}
