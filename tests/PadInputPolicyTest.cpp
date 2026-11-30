#include "PadInputPolicy.h"
#include <cstdlib>
void check(bool v) {if(!v) std::abort();}
int main() {
    using namespace PadInputPolicy;
    // Raw event first, translated event next frame: exactly one UI action.
    check(SelectSource(8,0,8)==0);
    check(SelectSource(0,8,8)==8);
    check(SelectSource(8,8,8)==8);
    check(SelectSource(8,0,8)==0); // delayed raw cannot replay translated press
    check(SelectSource(32,0,8)==32); // unlisted custom bindings retain raw path
    check(SelectSource(8,0,8)==0); // translated release clears stale raw held bit
    // Replay the reported sequence: UI sees no B at reset, then a fresh B.
    unsigned block=8192;
    block=RemainingOpeningBlock(block,8192,0); check(block==8192);
    check((SelectSource(0,8192,8192)&~block)==0);
    block=RemainingOpeningBlock(block,8192,8192); check(block==8192);
    block=RemainingOpeningBlock(block,0,8192); check(block==8192);
    // Release frame is masked, next independent press is allowed.
    check((8192u&~block)==0);
    block=RemainingOpeningBlock(block,0,0); check(block==0);
    check((SelectSource(0,8192,8192)&~block)==8192);
    check(RemainingOpeningBlock(8192,0,8192)==8192); // UI press after physical release
    check(RemainingOpeningBlock(0x10000,0x10000,0)==0x10000);
    check((8u&~8192u)==8); // other buttons are not suppressed
    check(MergeDeferred(0,8192,8192)==0); // no delayed B leak on guarded release
    check(MergeDeferred(0,8192,0)==8192); // normal shared-subkey tap still works
    check(MergeDeferred(4,8|8192,8192)==12); // other navigation remains independent
    RepeatState r;
    check(r.Update(1,1,1000)==1);
    check(r.Update(0,1,1200)==0);
    check(r.Update(0,1,1350)==1); // held navigation still repeats
    check(!MayReleaseFocus(0,false,false,false)); // repeat cannot steal text focus
    check(MayReleaseFocus(1,false,false,false)); // intentional fresh press works
    check(!MayReleaseFocus(1,true,false,false));
    check(!MayReleaseFocus(1,false,true,false));
    check(!MayReleaseFocus(1,false,false,true));
    r.Reset();
    check(r.Update(0,0,2000)==0); // reset plus cleared held mask
    check(r.Update(2,2,2010)==2);
    check(r.Update(0,2,2359)==0);
    check(r.Update(0,2,2360)==2);
    ShortPress tap;
    check(!tap.Update(true,true,true,1000,500));
    check(tap.Update(false,false,true,1100,500));
    check(!tap.Update(false,false,true,1110,500));
    check(!tap.Update(true,true,true,2000,500));
    check(!tap.Update(false,true,true,2500,500));
    check(!tap.Update(false,false,true,2600,500));
    check(!tap.Update(true,true,true,3000,500));
    check(!tap.Update(false,true,false,3010,500));
    check(!tap.Update(false,false,true,3100,500));
}
