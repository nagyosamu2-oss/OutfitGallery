#pragma once
namespace Gallery {
struct WorldModelRenderPlan {bool pump{},publish{};};
// Rendering the shared inventory scene is an update as well as a draw. Loading
// and cancellation must keep that update alive; readiness gates only the image.
constexpr WorldModelRenderPlan PlanWorldModelRender(bool owned,bool sameOwner,bool foreign,
    bool sameRequest,bool requested,bool complete,bool projected) {
    const bool pump=owned && sameOwner && !foreign;
    return {pump,pump && sameRequest && requested && complete && projected};
}
}
