#pragma once
#include <cstddef>
namespace Gallery {
enum class WorldModelLoadAction {begin,switchItem,restart,wait};
constexpr std::size_t WorldModelCacheLimit=4;
// A fully idle scene may still contain a zero-bound/missing display model.
// Rebuild only when changing items, after two task-free ticks. Never tear down
// a live load task, and never publish an unusable model as ready.
constexpr bool RecoverIdleWorldModel(bool owned,bool loadTask,bool drawable,unsigned idleTicks) {
    return owned && !loadTask && !drawable && idleTicks>=2;
}
constexpr WorldModelLoadAction PlanWorldModelLoad(bool owned,bool complete,unsigned stableTicks,bool cached,std::size_t tracked) {
    if(!owned)return WorldModelLoadAction::begin;
    if(!complete)return WorldModelLoadAction::wait;
    if(cached || tracked<WorldModelCacheLimit)return WorldModelLoadAction::switchItem;
    return stableTicks>=2?WorldModelLoadAction::restart:WorldModelLoadAction::wait;
}
}
