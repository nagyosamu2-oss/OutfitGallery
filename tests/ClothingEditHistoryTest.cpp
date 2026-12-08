#include "ClothingPickerInteraction.h"
#include "ClothingEditHistory.h"
#include "ClothingEditLocks.h"
#include "ClothingPhotoCache.h"
#include "ClothingPickerPolicy.h"
#include "PresetNameLayout.h"
#include "ClothingEditOpeningPolicy.h"
#include "ClothingCandidateSources.h"
#include "ClothingCandidateFilter.h"
#include "EditorPreferences.h"
#include <cassert>
using Gallery::ClothingEditHistory;
int main() {
    using namespace Gallery;
    assert(CameraVerticalInput(2,true)==-2 && CameraVerticalInput(2,false)==2);
    assert(!IncludeEditorSource(1u<<1,false,DefaultEditorWigSlots));
    assert(!IncludeEditorSource(1u<<11,false,DefaultEditorWigSlots));
    assert(IncludeEditorSource(1u<<1,true,DefaultEditorWigSlots));
    assert(IncludeEditorSource((1u<<2)|(1u<<11),false,DefaultEditorWigSlots));
    assert(!IncludeEditorSource(1u<<30,false,1u<<30));
    assert(IncludeEditorSource(1u<<1,false,0));
    std::vector<std::string> favorites;
    assert(AddFavoritePlugin(favorites,"UBE patch.esp"));
    assert(!AddFavoritePlugin(favorites,"ube PATCH.ESP"));
    assert(!AddFavoritePlugin(favorites,"../Other.esp") && !AddFavoritePlugin(favorites,"bad.txt"));
    const auto sources=Gallery::ClothingSourcePlugins({{"Original.esp","UBE patch.esp"},
        {"ORIGINAL.ESP","ube PATCH.esp"},{"Headgear.esp","Headgear.esp"},{"",""}});
    assert((sources==std::vector<std::string>{"Original.esp","UBE patch.esp","Headgear.esp"}));
    std::vector<std::string> scanned;
    const auto candidates=Gallery::ClothingCandidatesFromSources<Gallery::Item>(sources,[&](const auto& source) {
        scanned.push_back(source);
        if(source=="Original.esp")return std::vector<Gallery::Item>{{"Original.esp",1,"Series Top Blue","armor"}};
        if(source=="UBE patch.esp")return std::vector<Gallery::Item>{{"ORIGINAL.ESP",1,"Series Top Blue","armor"},
            {"UBE patch.esp",1,"Completely Different Part Name","armor"},{"Original.esp",2,"Series Top Red","armor"}};
        return std::vector<Gallery::Item>{{"Headgear.esp",1,"Hair","armor"}};
    });
    assert(scanned==sources && candidates.size()==4);
    assert(candidates[0].plugin=="Original.esp" && candidates[0].localID==1);
    assert(candidates[1].plugin=="UBE patch.esp" && candidates[1].localID==1);
    assert(candidates[2].plugin=="Original.esp" && candidates[2].localID==2);
    assert(candidates[3].plugin=="Headgear.esp");
    // Patch-only bodies, accessories with unrelated names and same local IDs in
    // different defining plugins must all remain candidates; originals dedupe.
    assert(Gallery::ClothingSourcePlugins({{"Wig.esp","Hair conversion.esp"}}).size()==2);
    { // Verified helper records only: localized names and winning UBE patches
      // cannot broaden this exclusion to real outfits/body meshes.
        std::size_t helpers{};
        for(std::uint32_t id=0;id<0x1000;++id) {
            if(ClothingPhysicsHelper("3BBB.esp",id))++helpers;
            assert(!ClothingPhysicsHelper("Outfit.esp",id));
        }
        assert(helpers==40 && ClothingPhysicsHelper("3bBb.EsP",0x81B));
        assert(ClothingPhysicsHelper("3BBB.esp",0x834) && ClothingPhysicsHelper("3BBB.esp",0x847));
        assert(!ClothingPhysicsHelper("3BBB UBE patch.esp",0x81B));
        assert(!ClothingPhysicsHelper("3BBB.esp",0x800) && !ClothingPhysicsHelper("3BBB.esp",0x802));
        assert(!ClothingPhysicsHelper("3BBB.esp",0x848) && !ClothingPhysicsHelper("3BBB.esp",0xFE02A81B));
        // Even with helper variants absent from the automatic catalog, keep
        // the actual worn helper and one switched off earlier in the session.
        const auto rows=ClothingCandidateRows({3},{true,false,false,true},{true,true,true,true},4,
            true,true,false,[](auto){return std::string("3BBB.esp");},{true,true,false,true});
        assert((rows==std::vector<std::size_t>{0,1,3}));
    }
    { // Explicit opening-body OFF survives later single and grouped comparisons.
        ClothingEditHistory session;session.slots={4,4,4,128};
        session.current.selected={true,false,false,true};session.Normalize(session.current);session.opening=session.current;
        session.SetEnabled(0,false);assert(session.current.suppressedOpening[0]);
        session.Toggle(1);session.Toggle(1);
        assert(!session.current.selected[0] && !session.current.selected[1] && session.current.selected[3]);
        session.ToggleSet({1,2},4);session.ToggleSet({1,2},4);assert(!session.current.selected[0]);
        session.Undo();assert(session.current.suppressedOpening[0] && session.current.selected[1]);
        session.Redo();assert(session.current.suppressedOpening[0] && !session.current.selected[0]);
        session.slots.push_back(4);session.Normalize(session.current);session.Toggle(4);session.Toggle(4);assert(!session.current.selected[0]);
        session.Reset();assert(session.current.selected[0] && !session.current.suppressedOpening[0]);
        session.Undo();assert(!session.current.selected[0] && session.current.suppressedOpening[0]);
        session.Redo();assert(session.current.selected[0] && !session.current.suppressedOpening[0]);
        session.Toggle(0);assert(!session.current.selected[0] && session.current.suppressedOpening[0]);
        session.Toggle(2);session.Toggle(2);assert(!session.current.selected[0]);
        session.SetEnabled(0,true);assert(session.current.selected[0] && !session.current.suppressedOpening[0]);
        session.Toggle(2);session.Toggle(2);assert(session.current.selected[0]);
        ClothingEditHistory undoOff;undoOff.slots={4,4};undoOff.current.selected={true,false};undoOff.Normalize(undoOff.current);undoOff.opening=undoOff.current;
        undoOff.SetEnabled(0,false);undoOff.Undo();assert(undoOff.current.selected[0] && !undoOff.current.suppressedOpening[0]);
        undoOff.Redo();assert(!undoOff.current.selected[0] && undoOff.current.suppressedOpening[0]);
    }
    ClothingEditHistory h; h.slots={4,4,128,128,4,132};
    h.current.selected={true,false,true,false,false,false};h.Normalize(h.current);h.opening=h.current;
    h.Toggle(1);h.Toggle(3);h.Toggle(1);
    assert(h.current.selected[0] && !h.current.selected[1] && h.current.selected[3] && !h.current.selected[2]);
    h.Undo();assert(h.current.selected[1] && h.current.selected[3]);
    h.Redo();assert(h.current.selected[0] && h.current.selected[3]);
    h.Toggle(1);h.Toggle(4);h.Toggle(4);
    assert(h.current.selected[0] && !h.current.selected[1] && !h.current.selected[4]); // C OFF returns to opening A, never intermediate B.
    h.Undo();assert(h.current.selected[4]);h.Undo();assert(h.current.selected[1]);
    h.Redo();assert(h.current.selected[4]);h.Redo();assert(h.current.selected[0]);
    h.Toggle(5);h.Toggle(3);h.Toggle(3);
    assert(h.current.selected[2] && !h.current.selected[0] && !h.current.selected[5]); // Shoes return to opening shoes, not displaced multi-slot outfit.
    h.Toggle(5);h.Toggle(3); // New shoes occupy one slot of opening multi-slot alternatives.
    h.Toggle(1);h.Toggle(1);
    assert(h.current.selected[0] && h.current.selected[3] && !h.current.selected[5]);
    h.Reset();assert(h.current.selected==h.opening.selected);
    h.slots.push_back(256);h.Normalize(h.current);h.Toggle(6);h.Undo();h.Undo();h.Redo();
    assert(h.current.selected.size()==h.slots.size());
    h.Toggle(6);assert(h.redo.empty());
    for(int i=0;i<300;++i)h.Toggle(6);assert(h.undo.size()==128);
    ClothingEditHistory group;group.slots={4,128,1,2,1,2,256};
    group.current.selected={true,true,true,true,false,false,false};group.Normalize(group.current);
    const auto before=group.current.selected;
    group.Replace({4,5},3);assert(group.undo.size()==1);
    assert(group.current.selected[0] && group.current.selected[1] && !group.current.selected[2] && !group.current.selected[3] && group.current.selected[4] && group.current.selected[5]);
    group.Undo();assert(group.current.selected==before);
    group.Redo();assert(group.current.selected[4] && group.current.selected[5]);
    group.Replace({6},0);assert(group.current.selected[0] && group.current.selected[4] && group.current.selected[6]);
    group.Undo();assert(!group.current.selected[6] && group.current.selected[4]);
    group.slots.push_back(1);group.Normalize(group.current);group.Replace({4,7},1);
    assert(group.current.selected[4] && group.current.selected[7]); // preserve overlapping parts of one saved head set
    { // Multi-part photos toggle atomically, including overlapping parts.
        ClothingEditHistory photos;photos.slots={4,1,2,1,2,256};
        photos.current.selected={true,true,true,false,false,true};photos.Normalize(photos.current);photos.opening=photos.current;
        photos.ToggleSet({3,4},3);assert(photos.undo.size()==1 && photos.AllSelected({3,4}));
        assert(!photos.current.selected[1] && !photos.current.selected[2] && photos.current.selected[0] && photos.current.selected[5]);
        photos.ToggleSet({3,4},3);assert(photos.undo.size()==2);
        assert(photos.current.selected[1] && photos.current.selected[2] && !photos.current.selected[3] && !photos.current.selected[4] && photos.current.selected[5]);
        photos.Undo();assert(photos.AllSelected({3,4}));photos.Redo();assert(!photos.AllSelected({3,4}));
        photos.ToggleSet({3,4},3);photos.SetEnabled(3,false); // partially equipped photo restores the full set on click
        photos.ToggleSet({3,4},3);assert(photos.AllSelected({3,4}));
        photos.slots.push_back(1);photos.Normalize(photos.current);photos.ToggleSet({3,6},1);assert(photos.AllSelected({3,6}));
        photos.ToggleSet({3,6},1);assert(!photos.current.selected[3] && !photos.current.selected[6] && photos.current.selected[4]);
        const auto saved=photos.current.selected;bool rejected=false;try{photos.ToggleSet({999},0);}catch(...){rejected=true;}
        assert(rejected && saved==photos.current.selected);photos.Reset();auto opening=photos.opening;photos.Normalize(opening);assert(photos.current.selected==opening.selected);
    }
    { // A -> B -> C -> C OFF compares to fixed A. No opening piece means empty.
        ClothingEditHistory compare;compare.slots={2,2,2,128,128};
        compare.current.selected={true,false,false,true,false};compare.Normalize(compare.current);compare.opening=compare.current;
        const auto base=compare.opening.selected;
        compare.Toggle(1);compare.Toggle(2);compare.Toggle(2);
        assert(compare.current.selected==base && compare.undo.size()==3);
        compare.Undo();assert(compare.current.selected[2]);compare.Undo();assert(compare.current.selected[1]);
        compare.Redo();compare.Redo();assert(compare.current.selected==base);
        compare.Toggle(4);compare.Toggle(1);compare.SetEnabled(1,false);
        assert(!compare.current.selected[0] && !compare.current.selected[1] && compare.current.selected[4] && !compare.current.selected[3]);
        compare.SetEnabled(0,false);assert(!compare.current.selected[0] && compare.current.selected[4]);
        compare.Toggle(2);compare.Toggle(2);assert(compare.current.selected[0]); // Baseline is fixed, not the last operation.
        compare.slots.push_back(1);compare.Normalize(compare.current);compare.Toggle(5);compare.Toggle(5);
        assert(!compare.current.selected[5] && compare.opening.selected==base); // Catalog append cannot redefine base.
        compare.Reset();assert(compare.current.selected==std::vector<bool>({true,false,false,true,false,false}));
        ClothingEditHistory empty;empty.slots={2,2};empty.Normalize(empty.current);empty.opening=empty.current;
        empty.Toggle(0);empty.Toggle(1);empty.Toggle(1);assert(!empty.current.selected[0] && !empty.current.selected[1]);
    }
    { // A multi-slot opening piece must never displace newer unrelated clothing.
        ClothingEditHistory multi;multi.slots={6,2,4,2};multi.current.selected={true,false,false,false};multi.Normalize(multi.current);multi.opening=multi.current;
        multi.Toggle(1);multi.Toggle(2);multi.Toggle(3);multi.Toggle(3);
        assert(!multi.current.selected[0] && !multi.current.selected[1] && multi.current.selected[2] && !multi.current.selected[3]);
        multi.Undo();assert(multi.current.selected[2] && multi.current.selected[3]);
        ClothingEditHistory overlap;overlap.slots={2,2,2};overlap.current.selected={true,true,false};overlap.Normalize(overlap.current);overlap.opening=overlap.current;
        overlap.Toggle(2);overlap.Toggle(2);assert(overlap.current.selected[0] && overlap.current.selected[1] && !overlap.current.selected[2]);
        ClothingEditHistory scope;scope.slots={1,2,2};scope.current.selected={true,true,false};scope.Normalize(scope.current);scope.opening=scope.current;
        scope.ToggleSet({2},3);scope.ToggleSet({2},3);assert(scope.current.selected[0] && scope.current.selected[1] && !scope.current.selected[2]);
        const auto before=scope.current.selected;const auto count=scope.undo.size();bool bad=false;
        try{scope.RemoveToOpening({999});}catch(...){bad=true;}assert(bad && scope.current.selected==before && scope.undo.size()==count);
    }
    { // Reported case: current shawl/body OFF must not equip the opening alternatives.
        ClothingEditHistory direct;direct.slots={1u<<16,1u<<16,1u<<16,4,4,128,1u<<15};
        direct.current.selected={true,false,false,true,false,true,true};direct.Normalize(direct.current);direct.opening=direct.current;
        direct.Toggle(1);direct.Toggle(2);direct.Toggle(4);
        const auto before=direct.current.selected;const auto count=direct.undo.size();
        direct.SetEnabled(2,false);
        assert(!direct.current.selected[0] && !direct.current.selected[1] && !direct.current.selected[2]);
        assert(direct.current.selected[4] && !direct.current.selected[3] && direct.current.selected[5] && direct.current.selected[6]);
        assert(direct.undo.size()==count+1);direct.Undo();assert(direct.current.selected==before);direct.Redo();assert(!direct.current.selected[2]);
        direct.SetEnabled(4,false);assert(!direct.current.selected[3] && !direct.current.selected[4] && direct.current.selected[5] && direct.current.selected[6]);
        const auto offCount=direct.undo.size();direct.SetEnabled(4,false);assert(direct.undo.size()==offCount);
        direct.SetEnabled(1,true);assert(direct.current.selected[1] && !direct.current.selected[0] && !direct.current.selected[2]);
        direct.SetEnabled(1,false);assert(!direct.current.selected[0] && !direct.current.selected[1]); // History checkbox OFF is direct too.
        direct.Toggle(2);direct.Toggle(2);assert(direct.current.selected[0] && !direct.current.selected[1] && !direct.current.selected[2]); // Left repeat-click still returns to opening A.
        direct.ToggleSet({2},1u<<16);direct.ToggleSet({2},1u<<16);assert(direct.current.selected[0] && !direct.current.selected[2]); // Photo comparison unchanged.
        direct.SetEnabled(0,false);assert(!direct.current.selected[0]); // Original item itself can still be removed.
        ClothingEditHistory multi;multi.slots={6,2,4,128};multi.current.selected={true,false,false,true};multi.Normalize(multi.current);multi.opening=multi.current;
        multi.Toggle(1);multi.Toggle(2);multi.SetEnabled(1,false);
        assert(!multi.current.selected[0] && !multi.current.selected[1] && multi.current.selected[2] && multi.current.selected[3]);
        multi.SetEnabled(2,false);assert(!multi.current.selected[0] && !multi.current.selected[2] && multi.current.selected[3]);
    }
    { // Locks protect replacements, previews and history, but explicit OFF remains literal.
        ClothingEditHistory h;h.slots={2,2,4,4,6};h.current.selected={true,false,true,false,false};h.Normalize(h.current);h.opening=h.current;
        std::vector<bool> locks;const auto undo=h.undo.size();assert(ToggleClothingPartLock(locks,h.current.selected,0));assert(h.undo.size()==undo);
        assert(!ToggleClothingPartLock(locks,h.current.selected,1));
        auto next=h;next.Toggle(1);assert(GuardClothingEditLocks(h,next,locks,false,false));assert(next.current.selected==h.current.selected && next.undo.size()==h.undo.size());
        next=h;next.Toggle(0);GuardClothingEditLocks(h,next,locks,false,false);assert(next.current.selected[0]);
        next=h;next.Toggle(3);GuardClothingEditLocks(h,next,locks,false,false);assert(next.current.selected==std::vector<bool>({true,false,false,true,false}));
        next=h;next.Replace({1,3},6);GuardClothingEditLocks(h,next,locks,false,false);assert(next.current.selected==std::vector<bool>({true,false,false,true,false}));
        next=h;next.Toggle(4);GuardClothingEditLocks(h,next,locks,false,false);assert(next.current.selected[0] && !next.current.selected[4]);
        next=h;next.SetEnabled(1,true);GuardClothingEditLocks(h,next,locks,false,false);assert(next.current.selected[0] && !next.current.selected[1]);
        next=h;next.SetEnabled(0,false);assert(!GuardClothingEditLocks(h,next,locks,true,false));assert(!next.current.selected[0]);ReconcileClothingLocks(locks,next.current.selected);assert(!locks[0]);
        assert(ToggleClothingPartLock(locks,h.current.selected,0));assert(ToggleClothingPartLock(locks,h.current.selected,0)); // Unlock is reversible without wearing changes.
        next=h;next.Toggle(1);GuardClothingEditLocks(h,next,locks,false,false);assert(next.current.selected[1]);
        std::vector<bool> both{true,false,true};auto protectedBoth=ProtectClothingLocks(h.current.selected,h.slots,both,{false,true,false,true,true});
        assert(protectedBoth==std::vector<bool>({true,false,true,false,false}));
        assert(ProtectClothingLocks({true,true,false},{2,2,4},{true,false,false},{true,true,true})==std::vector<bool>({true,true,true})); // Existing overlapping saved pieces survive unrelated edits.
        auto history=h;history.Toggle(1);std::vector<bool> lockB{false,true};history.Undo();GuardClothingEditLocks(next,history,lockB,false,true);assert(history.current.selected[1]);
        ReconcileClothingLocks(locks,{false,false});assert(locks.size()==2 && !locks[0] && !locks[1]);
    }
    { // Long-confirm gesture: one transaction, including equip + lock.
        ClothingEditHistory h;h.slots={4,4,128};h.current.selected={true,false,false};h.opening=h.current;
        std::vector<bool> locks;unsigned applied=0;
        auto apply=[&](const auto& next){++applied;assert(next.current.selected.size()==3);};
        assert(ApplyClothingLockGesture(h,locks,1,apply)==ClothingLockGestureResult::Locked);
        assert(applied==1 && h.current.selected==std::vector<bool>({false,true,false}) && locks[1] && h.undo.size()==1);
        assert(ApplyClothingLockGesture(h,locks,1,apply)==ClothingLockGestureResult::Unlocked && h.current.selected[1] && !locks[1] && h.undo.size()==1);
        locks[1]=true;const auto before=h.current.selected;const auto undo=h.undo.size();
        assert(ApplyClothingLockGesture(h,locks,0,apply)==ClothingLockGestureResult::Blocked);
        assert(h.current.selected==before && h.undo.size()==undo && locks[1] && !locks[0]);
        bool failed=false;try{ApplyClothingLockGesture(h,locks,2,[](const auto&){throw std::runtime_error("apply failed");});}catch(...){failed=true;}
        assert(failed && h.current.selected==before && h.undo.size()==undo && !locks[2]);
    }
    { // Mouse exit: ignore the opening button, parked pointer and pad input.
        ClothingPickerMouseExit vertical;
        const ClothingPickerBounds photoArea{20,100,400,500};
        const auto step=[&](float x,float y,float dt=.05f,bool pad=false,bool protectedArea=false,bool opening=false,bool active=true){return vertical.UpdateVertical(active,opening,photoArea,x,y,pad,protectedArea,dt);};
        assert(!step(30,90,.1f,false,false,true));
        for(int n=0;n<10;++n)assert(!step(30,90));
        assert(!step(30,150));for(int n=0;n<4;++n)assert(!step(30,90)); // .2s is now too short.
        assert(!step(30,150));
        for(int n=0;n<5;++n)assert(!step(30,90));assert(step(30,90)); // Stationary outside reaches .3s.
        assert(!step(30,90));assert(!step(30,150));
        for(int n=0;n<5;++n)assert(!step(30,501));assert(step(30,501));
        assert(!step(30,150));assert(!step(30,90,.1f));assert(!step(450,90,.1f));
        for(int n=0;n<5;++n)assert(!step(700,40,.1f));
        assert(!step(30,90,.1f));assert(!step(30,90,.1f));assert(step(30,90,.1f));
        assert(!step(30,150));assert(!step(30,90,.1f));
        assert(!step(30,90,.1f,false,true));assert(!step(30,90,.1f));
        assert(!step(31,90,.1f));assert(!step(31,90,.1f));assert(step(31,90,.1f));
        assert(!step(30,150));assert(!step(30,90,.1f));assert(!step(30,90,.1f,true));
        for(int n=0;n<5;++n)assert(!step(31,90,.1f));
        assert(!step(30,150));assert(!step(30,90,.1f));
        assert(!step(30,501,.1f));assert(!step(30,501,.1f));assert(step(30,501,.1f));
        assert(!step(30,150));assert(!step(30,90,2.f));assert(!step(30,90,2.f));assert(step(30,90,2.f));
        assert(!step(30,150));assert(!step(30,90,-1.f));assert(!step(30,90,.1f));assert(!step(30,90,.1f));assert(step(30,90,.1f));
        assert(!step(30,150));assert(!step(30,90,.1f));assert(!step(30,90,.1f,false,false,false,false));assert(!step(30,90,.1f));
        const ClothingPickerBounds photos{20,100,400,500};
        assert(photos.Contains(20,100) && photos.Contains(399,499));
        assert(!photos.Contains(30,99) && !photos.Contains(30,500) && !photos.Contains(19,200) && !photos.Contains(400,200));
        for(const auto outside:std::vector<std::pair<float,float>>{{30,99},{30,500},{19,200},{400,200}}) {
            ClothingPickerMouseExit edge;
            assert(!edge.Update(true,true,false,10,50));
            assert(!edge.Update(true,false,true,30,110));
            assert(edge.Update(true,false,photos.Contains(outside.first,outside.second),outside.first,outside.second));
        }
        ClothingPickerMouseExit exit;
        assert(!exit.Update(true,true,false,10,10));assert(!exit.Update(true,false,false,10,10));
        assert(!exit.Update(true,false,true,30,30));assert(!exit.Update(true,false,true,35,35));
        assert(exit.Update(true,false,false,10,10));
        assert(!exit.Update(true,true,false,10,10));assert(!exit.Update(true,false,false,10,10,true));
        assert(!exit.Update(true,false,false,10,10));assert(!exit.Update(true,false,true,30,30));
        assert(!exit.Update(true,false,false,10,10,true));assert(!exit.Update(true,false,false,10,10));
        assert(!exit.Update(false,false,true,30,30));assert(!exit.Update(true,true,false,10,10));
    }
    { // The reported eight-column viewport exceeds the old 32-photo cap.
        Gallery::ClothingPhotoCache viewport;unsigned decodes{};
        auto load=[&](const std::string&)->void*{++decodes;return reinterpret_cast<void*>(1);};
        auto release=[](const std::string&){};
        for(unsigned frame=0;frame<30;++frame){
            viewport.BeginFrame(1,release);unsigned ready{};
            for(unsigned n=0;n<48;++n)ready+=viewport.View(std::to_string(n),true,load,release)!=nullptr;
            // Cached lookups may call load, but only two new entries become ready per frame.
            unsigned resident{};for(const auto& entry:viewport.entries)resident+=entry.second.ready;
            assert(resident<=std::min(48u,(frame+1)*2));
            if(frame>=23)assert(ready==48);
        }
    }
    Gallery::ClothingPhotoCache cache;unsigned loads{},releases{};
    auto load=[&](const std::string& path)->void*{++loads;return path=="missing"?nullptr:reinterpret_cast<void*>(1);};
    auto release=[&](const std::string&){++releases;};
    cache.BeginFrame(1,release);
    assert(!cache.View("hidden",false,load,release) && loads==0);
    assert(cache.View("a",true,load,release));assert(cache.View("b",true,load,release));
    assert(!cache.View("c",true,load,release) && loads==2);
    cache.BeginFrame(1,release);assert(cache.View("a",true,load,release) && cache.budget==2);
    cache.BeginFrame(1,release);assert(cache.View("a",true,load,release) && releases==0); // closing/reopening retains ready entries
    cache.View("missing",true,load,release);const auto attempts=loads;
    cache.BeginFrame(1,release);cache.View("missing",true,load,release);assert(loads==attempts);
    assert(cache.View("c",true,load,release)); // failed photo does not starve other photos
    for(unsigned n=0;n<150;++n){cache.BeginFrame(1,release);cache.View(std::to_string(n),true,load,release);assert(cache.entries.size()<=Gallery::ClothingPhotoCache::limit);}
    const auto held=cache.entries.size();const auto releasedBefore=releases;cache.BeginFrame(2,release);
    assert(cache.entries.empty() && releases==releasedBefore+held);
    Gallery::Library library;library.categories={{"favorites","Favorites"},{"jewels","Jewels",true},{"bows","Bows",false,true}};
    Gallery::Preset small;small.photo="a.png";small.accessories=true;small.items={{"A.esp",1,"Ring","armor"},{"A.esp",2,"Cape","armor"}};
    library.labels[small.photo].exchangeSlots=128;library.labels[small.photo].categories={"jewels"};
    const auto prepared=Gallery::PrepareClothingPickerPreset(small,library);
    const auto selected=Gallery::FilterExchangeSlots(prepared,{4,128});
    assert(selected.items.size()==1 && selected.items[0].name=="Cape");
    auto full=small;full.photo="b.png";full.accessories=false;
    library.labels[full.photo].outfitItems=std::vector<std::string>{Gallery::ExchangeItemKey(full.items[0])};
    library.labels[full.photo].categories={"favorites"};
    assert(Gallery::FilterExchangeSlots(Gallery::PrepareClothingPickerPreset(full,library),{}).items.size()==1);
    const auto tabs=Gallery::ClothingPickerTabs(library);
    assert(tabs.size()==5 && tabs[1].id=="favorites" && tabs[2].id=="#head" && tabs[4].id=="jewels");
    assert(Gallery::ClothingPickerCatalog({small,full},library,"jewels").size()==1);
    library.labels[small.photo].deleted=true;
    assert(Gallery::ClothingPickerCatalog({small,full},library,"jewels").empty());
    const auto measure=[](const std::string& value){return static_cast<float>(value.size());};
    const auto one=Gallery::FitPresetName("Shattered Royal Armor Golden Greaves",12,1,measure);
    const auto two=Gallery::FitPresetName("Shattered Royal Armor Golden Greaves",12,2,measure);
    assert(one.size()<=12 && one.ends_with("...") && one.find('\n')==std::string::npos);
    assert(std::count(two.begin(),two.end(),'\n')==1 && two.ends_with("..."));
    const std::string japanese="装備の名前を表示します";
    const auto shortJP=Gallery::FitPresetName(japanese,12,1,measure);
    assert(shortJP.size()<=12 && shortJP.ends_with("...") && (shortJP.size()-3)%3==0);
    ClothingEditHistory worn;worn.slots={4,4,128};worn.current.selected={true,false,true};worn.Normalize(worn.current);worn.opening=worn.current;
    worn.Toggle(1); // B replaced A.
    worn.SetEnabled(1,false);
    assert(!worn.current.selected[0] && !worn.current.selected[1] && worn.current.selected[2]);
    worn.Undo();assert(worn.current.selected[1] && worn.current.selected[2]);
    worn.Redo();assert(!worn.current.selected[0] && !worn.current.selected[1] && worn.current.selected[2]);
    worn.SetEnabled(0,true);assert(worn.current.selected[0] && worn.current.selected[2]);
    const auto operations=worn.undo.size();worn.SetEnabled(0,true);assert(worn.undo.size()==operations);
    worn.SetEnabled(2,false);worn.SetEnabled(0,false);assert(std::none_of(worn.current.selected.begin(),worn.current.selected.end(),[](bool v){return v;}));
    worn.Reset();assert(worn.current.selected==worn.opening.selected);
    assert(!Gallery::ClothingEditOpeningVisualMask(0)); // functional ring from reported case
    assert(!Gallery::ClothingEditOpeningVisualMask(1u<<9)); // shields remain outside editor
    assert(Gallery::ClothingEditOpeningVisualMask(1u<<2));
    assert(Gallery::ClothingEditOpeningVisualMask((1u<<2)|(1u<<17)));
    std::vector<std::uint32_t> openingMasks{0,1u<<2,1u<<3};
    std::erase_if(openingMasks,[](auto mask){return !Gallery::ClothingEditOpeningVisualMask(mask);});
    assert(openingMasks==std::vector<std::uint32_t>({1u<<2,1u<<3})); // replay counts only visible clothing
}
