#pragma once
#include <atomic>
#include <cstdint>
namespace Gallery {
// One owner per pulse (game thread / render thread). OFF never reads the clock.
struct StudioDiagnosticPulse {
    static constexpr std::uint64_t Interval=2000;
    bool armed{},wasActive{};unsigned session{};std::uint64_t generation{},next{};
    void Reset(){armed=false;}
    template<class Clock>bool Poll(bool enabled,bool active,unsigned serial,std::uint64_t epoch,Clock clock) {
        if(!enabled){Reset();return false;}
        const auto now=clock();
        if(!armed || active!=wasActive || session!=serial || generation!=epoch || (active && now>=next)) {
            armed=true;wasActive=active;session=serial;generation=epoch;next=now+Interval;return true;
        }
        return false;
    }
};
enum class StudioInputKind {MouseMove,MouseButton,Keyboard,Gamepad,Other};
struct StudioInputSample {
    std::uint64_t moves{},buttons{},keyboard{},gamepad{},other{},handled{},mouseHandled{};
    std::int64_t dx{},dy{};unsigned mouseDown{},mouseKnown{};
};
class StudioInputCounters {
    std::atomic<std::uint64_t> moves{},buttons{},keyboard{},gamepad{},other{},handled{},mouseHandled{};
    std::atomic<std::int64_t> dx{},dy{};
    std::atomic<unsigned> down{},known{};
public:
    void Observe(StudioInputKind kind,bool consumed,unsigned button=99,bool pressed=false,int x=0,int y=0) noexcept {
        switch(kind) {
        case StudioInputKind::MouseMove:moves.fetch_add(1,std::memory_order_relaxed);dx.fetch_add(x,std::memory_order_relaxed);dy.fetch_add(y,std::memory_order_relaxed);break;
        case StudioInputKind::MouseButton:
            buttons.fetch_add(1,std::memory_order_relaxed);
            if(button<5){const auto bit=1u<<button;known.fetch_or(bit,std::memory_order_relaxed);if(pressed)down.fetch_or(bit,std::memory_order_relaxed);else down.fetch_and(~bit,std::memory_order_relaxed);}break;
        case StudioInputKind::Keyboard:keyboard.fetch_add(1,std::memory_order_relaxed);break;
        case StudioInputKind::Gamepad:gamepad.fetch_add(1,std::memory_order_relaxed);break;
        default:other.fetch_add(1,std::memory_order_relaxed);break;
        }
        if(consumed){handled.fetch_add(1,std::memory_order_relaxed);if(kind==StudioInputKind::MouseMove || kind==StudioInputKind::MouseButton)mouseHandled.fetch_add(1,std::memory_order_relaxed);}
    }
    StudioInputSample Drain() noexcept {
        // Approximate aggregate over a sampling interval, not an event trace.
        return {moves.exchange(0),buttons.exchange(0),keyboard.exchange(0),gamepad.exchange(0),other.exchange(0),handled.exchange(0),mouseHandled.exchange(0),dx.exchange(0),dy.exchange(0),down.load(),known.load()};
    }
    void Reset() noexcept {(void)Drain();down=0;known=0;}
};
inline StudioInputCounters studioInputDiagnostics;
inline std::atomic<std::uint64_t> studioDiagnosticGeneration{};
inline void ResetStudioDiagnosticInput() noexcept {studioInputDiagnostics.Reset();studioDiagnosticGeneration.fetch_add(1);}
template<class Callback,class Observe>bool ObservedStudioInput(bool enabled,bool active,Callback callback,Observe observe) {
    const bool result=callback();
    if(enabled && active)try{observe(result);}catch(...){} // Observation cannot change consumption.
    return result;
}
}
