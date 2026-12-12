#pragma once
namespace Gallery::PosePresets {
enum class SwitchStep {Waiting,Dispatch,Cancel};
// Require both elapsed engine time and disappearance of the previous clip.
// Pure policy; game-thread caller owns target validation, pause and dispatch.
inline SwitchStep CheckSwitch(unsigned long long elapsed,bool validTarget,bool previousClipActive) {
    if(!validTarget)return SwitchStep::Cancel;
    if(elapsed>=120 && !previousClipActive)return SwitchStep::Dispatch;
    return elapsed>=1500?SwitchStep::Cancel:SwitchStep::Waiting;
}
}
