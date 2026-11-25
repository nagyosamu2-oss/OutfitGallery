#pragma once
#include "DiagnosticSettings.h"
#include <chrono>
#include <array>
#include <cstdint>
#include <utility>
// Guard arguments as well as the write: OFF never formats diagnostic strings.
#define GALLERY_DIAG(...) do { if(::Gallery::DetailEnabled()) { try { SKSE::log::info(__VA_ARGS__); } catch(...) {} } } while(false)
namespace Gallery {
// No clock, strings or log output when diagnostics are off. Emit after measurement.
struct EquipTiming {
    using Clock=std::chrono::steady_clock;
    const char* kind;
    bool enabled=DetailEnabled();
    Clock::time_point start=enabled?Clock::now():Clock::time_point{},last=start;
    std::array<std::pair<const char*,std::int64_t>,8> stages{};
    unsigned count{};
    void Mark(const char* name) {
        if(!enabled || count>=stages.size())return;
        const auto now=Clock::now();stages[count++]={name,std::chrono::duration_cast<std::chrono::microseconds>(now-last).count()};last=now;
    }
    ~EquipTiming() {
        if(!enabled)return;
        const auto total=std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-start).count();
        GALLERY_DIAG("OG-PERF kind={} total_us={} stages={}",kind,total,count);
        for(unsigned n=0;n<count;++n)GALLERY_DIAG("OG-PERF kind={} stage={} elapsed_us={}",kind,stages[n].first,stages[n].second);
    }
};
struct CleanupTiming {
    const char* stage;
    unsigned items{};
    bool inventoryScan{};
    bool enabled=DetailEnabled();
    std::chrono::steady_clock::time_point start=enabled?std::chrono::steady_clock::now():std::chrono::steady_clock::time_point{};
    ~CleanupTiming() {
        if(!enabled || !DetailEnabled()) return;
        const auto us=std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now()-start).count();
        GALLERY_DIAG("OG-DIAG timing stage={} items={} inventoryScan={} elapsed_us={}",stage,items,inventoryScan,us);
    }
};
}
