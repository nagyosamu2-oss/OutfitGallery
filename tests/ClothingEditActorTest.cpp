#include "ClothingEditTarget.h"
#include <atomic>
#include <cassert>
#include <map>
#include <memory>
#include <stdexcept>
#include <vector>
#include <cstdint>
namespace RE {
struct Actor {std::uint32_t id;std::uint32_t GetFormID() const{return id;}};
template<class T> using NiPointer=std::shared_ptr<T>;
}
namespace Gallery {
struct Preset {int selection{};};
struct Look {
    bool tryOn{},editedClothing{};
    std::shared_ptr<const Look> beforeTryOn;
    Preset preset;
};
struct Handle {std::weak_ptr<RE::Actor> value;auto get() const{return value.lock();}};
struct State {
    Handle actor;
    std::atomic<std::shared_ptr<const Look>> look;
    std::atomic<unsigned> pauseReasons{};
    int firstPersonTraces{};bool firstPersonStyled{},autoOwned{};
};
std::map<std::uint32_t,std::shared_ptr<State>> states;
std::atomic<bool> clothingEditActive{};
std::uint32_t clothingEditActor{};
std::shared_ptr<const Look> clothingEditLast,clothingEditOriginal;
unsigned renderCoverage{};std::vector<std::uint32_t> refreshed,applied,cleared,ownership;
bool rejectApply{};
auto FindActorLook(std::uint32_t id){return states.contains(id)?states.at(id):nullptr;}
bool ClothingEditActive(){return clothingEditActive.load();}
unsigned UpdatedAppearancePauseMask(RE::Actor*,bool,unsigned old){return old;}
void SetActorAppearancePauseMask(RE::Actor* a,unsigned value){states.at(a->id)->pauseReasons=value;}
void RestoreHiddenNodes(State&){}
void Refresh(RE::Actor* a){assert(a);refreshed.push_back(a->id);}
void ApplyTransmog(const Preset& p,RE::Actor* a,bool trial) {
    if(rejectApply)throw std::runtime_error("Rejected armor");
    auto next=std::make_shared<Look>();next->preset=p;next->tryOn=trial;
    states.at(a->id)->look=next;applied.push_back(a->id);
}
void ClearActorTransmog(RE::Actor* a){states.at(a->id)->look=nullptr;cleared.push_back(a->id);}
void SetTransmogAutoOwned(RE::Actor* a,bool owned){states.at(a->id)->autoOwned=owned;ownership.push_back(a->id);}
void CancelClothingEdit(RE::Actor* actor=nullptr);
#include "ClothingEditTransaction.inc"
}
int main() {
    using namespace Gallery;
    auto player=std::make_shared<RE::Actor>(RE::Actor{0x14});
    auto follower=std::make_shared<RE::Actor>(RE::Actor{0x123456});
    auto other=std::make_shared<RE::Actor>(RE::Actor{0x789ABC});
    for(auto a:{player,follower,other}) {
        auto s=std::make_shared<State>();s->actor.value=a;
        auto l=std::make_shared<Look>();l->preset.selection=static_cast<int>(a->id);
        s->look=l;s->autoOwned=true;states[a->id]=s;
    }
    const auto playerLook=states.at(0x14)->look.load();
    const auto otherLook=states.at(other->id)->look.load();
    const auto followerOriginal=states.at(follower->id)->look.load();
    auto begin=[&](const auto& a) {
        clothingEditActor=a->id;clothingEditOriginal=states.at(a->id)->look.load();
        auto trial=std::make_shared<Look>();trial->tryOn=true;trial->preset.selection=7;
        states.at(a->id)->look=trial;clothingEditLast=trial;clothingEditActive=true;
    };
    auto throws=[](auto call){bool failed{};try{call();}catch(const std::runtime_error&){failed=true;}assert(failed);};
    assert(ClothingEditTargetMatches(7,7,follower->id,follower->id,follower->id));
    assert(ClothingEditTargetMatches(7,7,0x14,0x14,0x14));
    assert(!ClothingEditTargetMatches(7,8,follower->id,follower->id,follower->id));
    assert(!ClothingEditTargetMatches(7,7,0,follower->id,follower->id));
    assert(!ClothingEditTargetMatches(7,7,follower->id,0x14,follower->id));
    assert(!ClothingEditTargetMatches(7,7,follower->id,follower->id,other->id));
    begin(follower);
    throws([&]{ApplyClothingEdit({8},player.get());});
    throws([&]{CommitClothingEdit(other.get(),true);});
    CancelClothingEdit(player.get());
    assert(ClothingEditActive() && states.at(follower->id)->look.load()==clothingEditLast);
    ApplyClothingEdit({8},follower.get());
    assert(applied.back()==follower->id && clothingEditLast->preset.selection==8);
    CancelClothingEdit(); // Closing resolves the bound follower, not the player.
    assert(!ClothingEditActive() && states.at(follower->id)->look.load()==followerOriginal);
    assert(refreshed.back()==follower->id && states.at(follower->id)->autoOwned);
    assert(states.at(0x14)->look.load()==playerLook && states.at(other->id)->look.load()==otherLook);
    begin(follower);rejectApply=true;
    const auto trial=clothingEditLast;
    throws([&]{ApplyClothingEdit({9},follower.get());});rejectApply=false;
    assert(clothingEditLast==trial && states.at(follower->id)->look.load()==trial);
    CancelClothingEdit();assert(states.at(follower->id)->look.load()==followerOriginal);
    begin(follower);ApplyClothingEdit({10},follower.get());CommitClothingEdit(follower.get(),true);
    auto committed=states.at(follower->id)->look.load();
    assert(!ClothingEditActive() && !committed->tryOn && committed->editedClothing && !committed->beforeTryOn);
    assert(committed->preset.selection==10 && !states.at(follower->id)->autoOwned && ownership.back()==follower->id);
    CancelClothingEdit();assert(states.at(follower->id)->look.load()==committed);
    begin(follower);CommitClothingEdit(follower.get(),false);
    assert(!states.at(follower->id)->look.load() && cleared.back()==follower->id);
    assert(states.at(0x14)->look.load()==playerLook && states.at(0x14)->autoOwned);
    begin(follower);
    states.at(follower->id)->look=followerOriginal; // An external replacement must win.
    CancelClothingEdit();assert(states.at(follower->id)->look.load()==followerOriginal);
    begin(other);const auto lostID=other->id;other.reset();
    const auto refreshes=refreshed.size();CancelClothingEdit();
    assert(!ClothingEditActive() && states.at(lostID)->look.load()==otherLook && refreshed.size()==refreshes);
    // The same shared backend still supports player editing and restoration.
    begin(player);ApplyClothingEdit({11},player.get());CancelClothingEdit();
    assert(states.at(0x14)->look.load()==playerLook && refreshed.back()==0x14);
}
