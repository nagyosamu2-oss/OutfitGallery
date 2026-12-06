#include "PhotoLightingSession.h"
#include <cassert>
#include <limits>
using namespace Gallery::PhotoLighting;
int main() {
    Session session;auto state=session.Read();assert(!state.settings.MainOn() && !state.settings.FaceOn());
    assert(!session.Publish(state.revision,state.settings));session.Begin();state=session.Read();
    auto settings=state.settings;settings.enabled=true;settings.mainEnabled=settings.faceEnabled=true;
    assert(session.Publish(state.revision,settings));
    state=session.Read();assert(state.revision!=state.applied);
    session.Apply([](const Settings& value){assert(value.mainEnabled && value.faceEnabled);return UpdateResult{Status::Updated,true,true};});
    state=session.Read();assert(state.revision==state.applied);
    CaptureGate gate;assert(!gate.Observe(state.revision,state.applied));assert(!gate.Observe(state.revision,state.applied));assert(gate.Observe(state.revision,state.applied));
    session.Reset();assert(!session.Publish(state.revision,settings)); // stale render cannot relight after close
    state=session.Read();assert(!state.settings.MainOn() && !state.settings.FaceOn());
    assert(!session.Publish(state.revision,settings));session.Begin();
    assert(!gate.Observe(state.revision,state.applied));assert(!gate.Observe(state.revision,state.applied));
    for(const auto failure:{Status::SceneChanged,Status::TargetUnavailable,Status::RegistrationFailed}) {
        state=session.Read();assert(session.Publish(state.revision,settings));
        session.Apply([failure](const Settings&){return UpdateResult{failure};});
        state=session.Read();assert(!state.settings.MainOn() && !state.settings.FaceOn());
        session.Apply([](const Settings& value){assert(!value.MainOn() && !value.FaceOn());return UpdateResult{};});
    }
    assert(session.EnableLighting());state=session.Read();assert(state.settings.mainEnabled);
    settings=state.settings;settings.faceTint=kCandle;settings.faceStrength=.6f;settings.faceRange=1.8f;settings.faceHeight=-.25f;
    assert(session.Publish(state.revision,settings));
    session.Apply([](const Settings& value) {
        assert(value.faceTint==kCandle && value.faceStrength==.6f && value.faceRange==1.8f && value.faceHeight==-.25f);
        return UpdateResult{Status::Updated};
    });
    state=session.Read();assert(state.applied==state.revision);
    settings=state.settings;settings.mainEnabled=false;settings.strength=0;assert(session.Publish(state.revision,settings));
    assert(session.EnableLighting());assert(session.Read().settings.strength==1 && !session.Read().settings.mainEnabled);
    session.Reset();assert(!session.EnableLighting());assert(!session.Read().settings.MainOn());
    session.Begin();state=session.Read();settings=state.settings;
    settings.enabled=true;settings.mainEnabled=false;settings.faceEnabled=true;
    assert(session.Publish(state.revision,settings));
    state=session.Read();assert(!state.settings.MainOn() && state.settings.FaceOn());
    settings.enabled=false;assert(session.Publish(state.revision,settings));
    state=session.Read();assert(!state.settings.MainOn() && !state.settings.FaceOn() && state.settings.faceEnabled);
    assert(session.EnableLighting());assert(session.Read().settings.FaceOn() && !session.Read().settings.MainOn());
    session.Reset();assert(!session.Read().settings.FaceOn());assert(!session.EnableLighting());
    const auto ppm=PadPixelsPerMetre(232,232);assert(ppm==100);
    const auto moved=MoveOnPad({},50,-25,2,ppm);assert(moved.horizontal==.5f && moved.vertical==.25f && std::abs(moved.depth+.1f)<.00001f);
    const auto bounded=MoveOnPad(moved,1e20f,-1e20f,-1e20f,ppm);assert(bounded.horizontal==1 && bounded.vertical==1 && bounded.depth==1);
    const auto invalid=MoveOnPad(moved,std::numeric_limits<float>::quiet_NaN(),0,0,ppm);assert(invalid.horizontal==moved.horizontal);
    assert(PadPixelsPerMetre(0,0)==1);
}
