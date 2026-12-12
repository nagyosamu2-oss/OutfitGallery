#pragma once

namespace Gallery {
enum class StudioMovement { Denied, Owned, External };
enum class StudioHeadtracking { Denied, Owned, External };

// An external disable owner already suppresses TDM headtracking.
// Leave that owner's resource alone and only release grants owned by Gallery.
template<class API, class Handle, class Result>
StudioHeadtracking RequestStudioHeadtracking(API& api, Handle handle, Handle invalid, Result& result) {
    result = api.RequestDisableHeadtracking(handle);
    if (result == Result::OK || result == Result::AlreadyGiven)
        return StudioHeadtracking::Owned;
    if (result == Result::AlreadyTaken) {
        const auto owner = api.GetDisableHeadtrackingOwner();
        if (owner != invalid && owner != handle)
            return StudioHeadtracking::External;
    }
    return StudioHeadtracking::Denied;
}

// Uses only public TDM queries. External ownership is never released or claimed.
// A compatible external owner may already disable TDM (e.g. another locomotion mod).
// Check the live state, never infer compatibility from a DLL name or an INI setting.
template<class API, class Handle, class Result>
StudioMovement RequestStudioMovement(API& api, Handle handle, Handle invalid,
    Result& result) {
    result = api.RequestDisableDirectionalMovement(handle);
    if (result == Result::OK || result == Result::AlreadyGiven)
        return StudioMovement::Owned;
    if (result == Result::AlreadyTaken) {
        const auto owner = api.GetDisableDirectionalMovementOwner();
        if (owner != invalid && owner != handle && !api.GetDirectionalMovementState())
            return StudioMovement::External;
    }
    return StudioMovement::Denied;
}
}
