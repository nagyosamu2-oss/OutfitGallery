#include "AppearanceSuspend.h"
#include <cassert>
#include <limits>
#include <stdexcept>
static void CheckBathingLookSelection() {
    using namespace Gallery;
    const auto original=std::make_shared<const int>(1);
    const auto swimsuit=std::make_shared<const int>(2);
    const std::shared_ptr<const int> empty;
    const auto bath=static_cast<std::uint32_t>(AppearancePauseReason::Bathing);
    const auto require=[](bool ok){if(!ok)throw std::runtime_error("Bathing appearance ownership failed");};
    require(VisibleBathingAppearance(original,swimsuit,0)==original);
    require(VisibleBathingAppearance(original,swimsuit,bath)==swimsuit);
    require(!VisibleBathingAppearance(original,empty,bath));
    require(VisibleBathingAppearance(empty,swimsuit,bath)==swimsuit);
    require(!VisibleBathingAppearance(original,swimsuit,bath|2u));
    require(!VisibleBathingAppearance(original,swimsuit,2u));
    // Clearing or replacing logical appearance during bathing must survive resume.
    require(!VisibleBathingAppearance(empty,swimsuit,0));
    const auto replacement=std::make_shared<const int>(3);
    require(VisibleBathingAppearance(replacement,swimsuit,0)==replacement);
    require(*original==1 && *swimsuit==2);
}
struct FakeEffect {int id;};
struct WrongCompileTimeBase {
    bool HasMagicEffect(FakeEffect*) {assert(false && "Do not use Actor inherited base conversion");return false;}
};
struct RuntimeTarget {
    int active{};
    bool HasMagicEffect(FakeEffect* effect) {return effect->id==active;}
};
struct RuntimeActor : WrongCompileTimeBase {
    RuntimeTarget storage;
    RuntimeTarget* target=&storage;
    RuntimeTarget* AsMagicTarget() {return target;}
};
int main() {
    CheckBathingLookSelection();
    assert(Gallery::ShouldPauseForEmptyBody(true,true,false));
    assert(!Gallery::ShouldPauseForEmptyBody(false,true,false));
    assert(!Gallery::ShouldPauseForEmptyBody(true,false,false));
    assert(!Gallery::ShouldPauseForEmptyBody(true,true,true));
    assert(!Gallery::ShouldPauseForEmptyBody(true,true,false,true));
    const auto body=static_cast<std::uint32_t>(Gallery::AppearancePauseReason::EmptyBody);
    const auto bath=static_cast<std::uint32_t>(Gallery::AppearancePauseReason::Bathing);
    assert(body!=bath && Gallery::SetAppearancePauseReason(body|bath,body,false)==bath);

    using namespace Gallery;
    FakeEffect playerEffect{1},npcEffect{2};RuntimeActor actor;
    actor.storage.active=1;assert(ActorHasBathingEffect(&actor,&playerEffect,&npcEffect));
    actor.storage.active=2;assert(ActorHasBathingEffect(&actor,&playerEffect,&npcEffect));
    actor.storage.active=3;assert(!ActorHasBathingEffect(&actor,&playerEffect,&npcEffect));
    actor.target=nullptr;assert(!ActorHasBathingEffect(&actor,&playerEffect,&npcEffect));
    assert((!ActorHasBathingEffect<RuntimeActor,FakeEffect>(nullptr,&playerEffect,&npcEffect)));
    assert((!ActorHasBathingEffect<RuntimeActor,FakeEffect>(&actor,nullptr,&npcEffect)));
    // Installed BiSR MGEFs are typed script effects with no runtime EditorID.
    assert(UsableBathingEffect(true,false,true));
    assert(!UsableBathingEffect(false,false,true));
    assert(!UsableBathingEffect(true,true,true));
    assert(!UsableBathingEffect(true,false,false));
    auto mask=SetAppearancePauseReason(0,1,true);
    assert(mask==1);mask=SetAppearancePauseReason(mask,2,true);assert(mask==3);
    mask=SetAppearancePauseReason(mask,1,false);assert(mask==2);
    auto logical=std::make_shared<const int>(11);
    assert(!VisibleAppearance(logical,mask));
    logical=std::make_shared<const int>(22); // manual change while paused
    mask=SetAppearancePauseReason(mask,2,false);
    assert(*VisibleAppearance(logical,mask)==22);
    logical.reset();assert(!VisibleAppearance(logical,0)); // explicit clear cannot resurrect
    assert(BathingRecoveryDelayMs(1.5f)==1500);
    assert(BathingRecoveryDelayMs(0.f)==0);
    assert(BathingRecoveryDelayMs(.5f)==500);
    assert(BathingRecoveryDelayMs(-1.f)==0);
    assert(BathingRecoveryDelayMs(99.f)==5000);
    assert(BathingRecoveryDelayMs(std::numeric_limits<float>::quiet_NaN())==1500);
    assert(BathingRecoveryDelayMs(std::numeric_limits<float>::infinity())==1500);
    BathingRecovery configurable;
    assert(configurable.Observe(true,true,100,0));
    assert(!configurable.Observe(true,false,100,0));
    assert(configurable.Observe(true,true,100,500));
    assert(configurable.Observe(true,false,599,500));
    assert(!configurable.Observe(true,false,600,500));
    assert(configurable.Observe(true,true,100,5000));
    assert(configurable.Observe(true,false,5099,5000));
    assert(!configurable.Observe(true,false,5100,5000));
    assert(configurable.Observe(true,true,100,5000));
    assert(!configurable.Observe(true,false,1100,500)); // changing delay uses latest preference
    BathingRecovery a,b;
    assert(a.Observe(true,true,100));assert(!b.Observe(true,false,100));
    assert(a.Observe(true,false,1599));assert(!a.Observe(true,false,1600));
    assert(a.Observe(true,true,2000));assert(!a.Observe(false,true,2001));
    assert(!a.Observe(true,false,2002)); // turning ON does not reuse stale state
    assert(a.Observe(true,true,3000));a={};assert(!a.Observe(true,false,3001)); // load reset
    assert(a.Observe(true,true,4000));assert(!a.Observe(true,false,100)); // clock regression
    assert(a.Observe(true,true,5000));assert(a.Observe(true,true,10000));
    assert(a.Observe(true,false,11000));assert(!a.Observe(true,false,11500));
}
