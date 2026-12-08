#include "StudioDiagnosticState.h"
#include <cassert>
#include <filesystem>
#include <optional>
#include <stdexcept>
#include <string>
unsigned logCalls{};
namespace SKSE::log {
template<class... Args>void info(const char*,Args&&...){++logCalls;}
std::optional<std::filesystem::path> log_directory(){return std::filesystem::path("test-logs");}
}
#include "Diagnostics.h"
namespace UI {
std::optional<bool> requested;bool logLocation{};
bool Checkbox(const char*,bool* value){if(!requested)return false;const bool changed=*value!=*requested;*value=*requested;requested.reset();return changed;}
bool IsItemHovered(){return false;}void SetTooltip(const char*,const char*){}
void TextWrapped(const char*,const char*){}
bool Button(const char*){const bool result=logLocation;logLocation=false;return result;}
}
namespace Gallery {
unsigned failures{},resets{};std::string status;
const char* Tr(const char* key){return key;}const char* Label(const char* key){return key;}
void LogTransmogRuntimeFailureDetail(){++failures;}void ResetTransferObservations(){++resets;}
void SetStatus(const std::string& text){status=text;}
#include "DetailedLogUI.inc"
}
int main() {
    using namespace Gallery;
    StudioDiagnosticPulse pulse;unsigned clocks{};std::uint64_t now{};
    auto clock=[&]{++clocks;return now;};
    assert(!pulse.Poll(false,true,1,0,clock) && clocks==0);
    assert(pulse.Poll(true,true,1,0,clock));
    now=1999;assert(!pulse.Poll(true,true,1,0,clock));
    now=2000;assert(pulse.Poll(true,true,1,0,clock));
    // Session/state changes and enabling mid-session emit immediately.
    assert(pulse.Poll(true,false,1,0,clock));now=200000;assert(!pulse.Poll(true,false,1,0,clock));
    assert(pulse.Poll(true,true,2,0,clock));assert(pulse.Poll(true,true,2,1,clock));
    const auto before=clocks;assert(!pulse.Poll(false,true,2,1,clock) && clocks==before);
    assert(pulse.Poll(true,true,2,1,clock));
    StudioInputCounters counters;
    counters.Observe(StudioInputKind::MouseMove,false,99,false,50,-20);
    counters.Observe(StudioInputKind::MouseButton,false,0,true);
    counters.Observe(StudioInputKind::Keyboard,true);
    counters.Observe(StudioInputKind::Gamepad,true);
    counters.Observe(StudioInputKind::Other,false);
    auto first=counters.Drain();
    assert(first.moves==1 && first.buttons==1 && first.keyboard==1 && first.gamepad==1 && first.other==1);
    assert(first.dx==50 && first.dy==-20 && first.handled==2 && first.mouseHandled==0 && first.mouseDown==1 && first.mouseKnown==1);
    auto second=counters.Drain();assert(second.moves==0 && second.dx==0 && second.mouseDown==1 && second.mouseKnown==1);
    counters.Observe(StudioInputKind::MouseButton,true,0,false);
    counters.Observe(StudioInputKind::MouseButton,false,8,true); // Wheel is not a held mouse button.
    auto released=counters.Drain();assert(released.mouseDown==0 && released.mouseKnown==1 && released.mouseHandled==1);
    counters.Reset();assert(counters.Drain().mouseKnown==0);
    unsigned called{},observed{};
    for(bool enabled:{false,true})for(bool active:{false,true})for(bool result:{false,true}) {
        called=observed=0;
        assert(ObservedStudioInput(enabled,active,[&]{++called;return result;},[&](bool got){++observed;assert(got==result);})==result);
        assert(called==1 && observed==static_cast<unsigned>(enabled && active));
    }
    // Even a broken observer cannot consume or release an input event differently.
    assert(!ObservedStudioInput(true,true,[]{return false;},[](bool){throw std::runtime_error("observer");}));
    assert(ObservedStudioInput(true,true,[]{return true;},[](bool){throw std::runtime_error("observer");}));
    bool originalException{};
    try {ObservedStudioInput(true,true,[]()->bool{throw std::runtime_error("handler");},[&](bool){assert(false);});}
    catch(const std::runtime_error&){originalException=true;}assert(originalException);
    // OFF does not evaluate owner lookups/format arguments.
    detailedLogging=false;unsigned ownerReads{};GALLERY_DIAG("{}",++ownerReads);assert(ownerReads==0);
    detailedLogging=true;GALLERY_DIAG("{}",++ownerReads);assert(ownerReads==1);detailedLogging=false;
    // The actual shared toggle can enable logging from the framework settings
    // while Gallery is closed; the same toggle can disable it from Gallery.
    const auto epoch=studioDiagnosticGeneration.load();
    UI::requested=true;RenderDetailedLogToggle();
    assert(DetailEnabled() && failures==1 && resets==1 && studioDiagnosticGeneration.load()==epoch+1);
    studioInputDiagnostics.Observe(StudioInputKind::MouseMove,false,99,false,1,2);
    UI::logLocation=true;RenderDetailedLogToggle();assert(status.find("OutfitGallery.log")!=std::string::npos && resets==1);
    UI::requested=false;RenderDetailedLogToggle();
    assert(!DetailEnabled() && resets==2 && studioInputDiagnostics.Drain().moves==0);
}
