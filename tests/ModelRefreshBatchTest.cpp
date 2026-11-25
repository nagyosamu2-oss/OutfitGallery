#include "ModelRefreshBatch.h"
#include <cassert>
#include <stdexcept>
#include <thread>
#include <vector>

int main() {
    using Gallery::ModelRefreshBatch;
    int player{},follower{},updates{},failures{};
    const auto update=[&]{++updates;};
    const auto failure=[&]{++failures;};
    // Ordinary outfit and direct weapon changes keep immediate updates.
    assert(!ModelRefreshBatch::Request(&player,update));assert(updates==1);
    {
        ModelRefreshBatch disabled(&player,update,failure,false);
        assert(!ModelRefreshBatch::Request(&player,update));assert(updates==2);
    }
    // Clothing and shield requests coalesce, before weapon-model attachment.
    std::vector<int> order;
    {
        ModelRefreshBatch batch(&player,[&]{++updates;order.push_back(3);},failure,true);
        order.push_back(1);assert(ModelRefreshBatch::Request(&player,update));
        order.push_back(2);assert(ModelRefreshBatch::Request(&player,update));
        assert(updates==2);assert(ModelRefreshBatch::FlushFor(&player));
        order.push_back(4);assert(!ModelRefreshBatch::FlushFor(&player));
    }
    assert((order==std::vector<int>{1,2,3,4}));assert(updates==3);
    // Already-held shield: no second request; clothing still refreshes once.
    {
        ModelRefreshBatch batch(&player,update,failure,true);
        ModelRefreshBatch::Request(&player,update);
        assert(ModelRefreshBatch::FlushFor(&player));
    }
    assert(updates==4);
    // Validation/generation failure before weapon flush still refreshes clothing.
    try {
        ModelRefreshBatch batch(&player,update,failure,true);
        ModelRefreshBatch::Request(&player,update);
        throw std::runtime_error("weapon generation failed");
    } catch(const std::runtime_error&) {}
    assert(updates==5 && failures==0);
    // A scope with no completed clothing request does not force a new refresh.
    {ModelRefreshBatch batch(&player,update,failure,true);}
    assert(updates==5);
    // Other actors, nested disabled scopes, and other threads cannot consume
    // the player's pending update or retain an actor beyond this transaction.
    {
        ModelRefreshBatch batch(&player,update,failure,true);
        ModelRefreshBatch::Request(&player,update);
        assert(!ModelRefreshBatch::FlushFor(&follower));
        assert(!ModelRefreshBatch::Request(&follower,update));assert(updates==6);
        {ModelRefreshBatch nested(&follower,update,failure,true);
         assert(!ModelRefreshBatch::Request(&follower,update));}
        assert(updates==7);
        int threadUpdates{};
        std::thread other([&]{assert(!ModelRefreshBatch::Request(&player,[&]{++threadUpdates;}));});
        other.join();assert(threadUpdates==1);
        assert(ModelRefreshBatch::FlushFor(&player));
    }
    assert(updates==8);
    // Rollback after an earlier flush can request the subsequent necessary
    // refresh. Coalescing must never suppress a later real shield mutation.
    {
        ModelRefreshBatch batch(&player,update,failure,true);
        ModelRefreshBatch::Request(&player,update);ModelRefreshBatch::FlushFor(&player);
        ModelRefreshBatch::Request(&player,update);ModelRefreshBatch::FlushFor(&player);
    }
    assert(updates==10);
    // Explicit refresh failure propagates and is not retried while unwinding.
    int attempted{};
    try {
        ModelRefreshBatch batch(&player,[&]{++attempted;throw std::runtime_error("refresh");},failure,true);
        ModelRefreshBatch::Request(&player,update);ModelRefreshBatch::FlushFor(&player);
        assert(false);
    } catch(const std::runtime_error&) {}
    assert(attempted==1 && failures==0);
    // Fallback failure is reported; subsequent commands no longer defer.
    {
        ModelRefreshBatch batch(&player,[&]{++attempted;throw std::runtime_error("fallback");},failure,true);
        ModelRefreshBatch::Request(&player,update);
    }
    assert(attempted==2 && failures==1);
    assert(!ModelRefreshBatch::Request(&player,update));assert(updates==11);
}
