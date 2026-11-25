#pragma once
#include <functional>
#include <utility>

namespace Gallery {
// Stack-only, same-thread transaction. Owns no actor or persistent game state.
// A matching request delays only the existing full-model refresh, never equip,
// inventory or individual-identity validation. Other actors refresh immediately.
class ModelRefreshBatch {
public:
    using Callback=std::function<void()>;
    ModelRefreshBatch(const void* owner,Callback refresh,Callback failure,bool enabled):
        owner_(owner),refresh_(std::move(refresh)),failure_(std::move(failure)),
        enabled_(enabled && owner && !active_) {
        if(enabled_)active_=this;
    }
    ModelRefreshBatch(const ModelRefreshBatch&)=delete;
    ModelRefreshBatch& operator=(const ModelRefreshBatch&)=delete;
    ~ModelRefreshBatch() noexcept {
        if(!enabled_)return;
        // Restore ordinary behavior before fallback callbacks during unwinding.
        active_=nullptr;
        try {Flush();}catch(...) {
            try {if(failure_)failure_();}catch(...) {}
        }
    }
    template<class Refresh>
    static bool Request(const void* owner,Refresh&& refresh) {
        if(active_ && active_->owner_==owner) {
            active_->pending_=true;return true;
        }
        std::forward<Refresh>(refresh)();return false;
    }
    static bool FlushFor(const void* owner) {
        return active_ && active_->owner_==owner && active_->Flush();
    }
private:
    bool Flush() {
        if(!pending_)return false;
        // An attempted callback is not retried by the destructor if it throws.
        pending_=false;refresh_();return true;
    }
    inline static thread_local ModelRefreshBatch* active_{};
    const void* owner_{};
    Callback refresh_,failure_;
    bool enabled_{},pending_{};
};
}
