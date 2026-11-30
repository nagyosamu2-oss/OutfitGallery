#include "VariationGroups.h"
#include "HoldButton.h"
#include "SubkeyChord.h"
#include "PadInputPolicy.h"
#include <fstream>
#include <iostream>
using namespace Gallery;
void Check(bool b,const char* s){if(!b)throw std::runtime_error(s);}
Preset Card(const char* photo,bool accessories=false,unsigned slots=0){Preset p;p.photo=photo;p.name=photo;p.accessories=accessories;p.slotMask=slots;return p;}
int main(){try {
    Library l;l.order={"a.png","b.png","c.png"};l.labels["a.png"].categories={"favorites"};l.categories={{"favorites","Favorites"}};
    std::vector<Preset> cards{Card("a.png"),Card("b.png"),Card("c.png"),Card("x.png",true,4),Card("h.png",false,2)};
    Check(!Variations::Group(l,cards,{"a.png"}),"single photo rejected");
    Check(!Variations::Group(l,cards,{"a.png","x.png"}),"mixed types rejected");
    Check(!Variations::Group(l,cards,{"a.png","h.png"}),"head scope rejected");
    auto draft=l;Check(Variations::Group(draft,cards,{"b.png","a.png"}),"group");
    Check(l.variations.empty(),"draft cancellation leaves live library");
    Check(draft.variations[0]==std::vector<std::string>({"a.png","b.png"}),"display order chooses representative");
    auto collapsed=cards;auto groups=Variations::Collapse(collapsed,draft);
    Check(collapsed.size()==4 && groups.at("a.png").size()==2,"collapse");
    std::vector<Preset> filtered{cards[1],cards[2]};
    Check(Variations::Collapse(filtered,draft).empty() && filtered.size()==2,"single surviving search match stays visible");
    Check(Variations::Group(draft,cards,{"b.png","c.png"}),"regroup");
    Check(draft.variations.size()==1 && draft.variations[0][0]=="b.png","membership unique after regroup");
    auto onlyGroup=std::vector<Preset>{cards[0],cards[2],cards[1]};groups=Variations::Collapse(onlyGroup,draft);
    Check(groups.at("b.png").size()==2 && onlyGroup.size()==2,"noncontiguous members");
    Check(draft.order==l.order && draft.labels.at("a.png").categories==l.labels.at("a.png").categories,"grouping preserves order and categories");
    auto path=std::filesystem::temp_directory_path()/"OutfitGallery-variation-groups-test"/"Library.json";
    WriteLibrary(draft,path);auto loaded=ReadLibrary(path);Check(loaded.variations==draft.variations,"persistence");
    auto bad=draft;bad.variations.push_back({"a.png","b.png"});bool rejected=false;
    try{WriteLibrary(bad,path);}catch(...){rejected=true;}
    Check(rejected && ReadLibrary(path).variations==draft.variations,"duplicate rejected without overwriting");
    bad=draft;bad.variations={{"../bad.png","a.png"}};rejected=false;try{WriteLibrary(bad,path);}catch(...){rejected=true;}Check(rejected,"unsafe identity rejected");
    Variations::Ungroup(loaded,{"b.png"});Check(loaded.variations.empty() && loaded.order==draft.order,"ungroup metadata only");
    WriteLibrary(l,path);Check(ReadLibrary(path).variations.empty(),"legacy optional field");
    Variations::Remove(draft,{"b.png"});Check(draft.variations.empty(),"delete cleans singleton");
    // Consecutive grouping must not carry the previous checked photos along.
    std::vector<Preset> batch{Card("a.png"),Card("b.png"),Card("c.png"),Card("d.png"),Card("e.png"),Card("f.png")};
    Library batches;std::set<std::string> checked{"a.png","b.png"};
    Check(Variations::GroupAndClearSelection(batches,batch,checked,checked) && checked.empty(),"successful toolbar grouping clears selection even with aliased targets");
    checked={"c.png","d.png"};const auto contextTargets=checked;
    Check(Variations::GroupAndClearSelection(batches,batch,contextTargets,checked) && checked.empty(),"context grouping clears selection");
    Check(batches.variations==std::vector<std::vector<std::string>>{{"a.png","b.png"},{"c.png","d.png"}},"consecutive groups remain independent");
    checked={"e.png"};Check(!Variations::GroupAndClearSelection(batches,batch,checked,checked) && checked.size()==1,"rejected grouping keeps selection");
    Library partial;partial.variations={{"a.png","b.png","c.png","d.png"},{"e.png","f.png"}};
    Variations::Ungroup(partial,{"b.png"});
    Check(partial.variations==std::vector<std::vector<std::string>>{{"a.png","c.png","d.png"},{"e.png","f.png"}},"detach only selected child and preserve other groups");
    Variations::Ungroup(partial,{"a.png"});
    Check(partial.variations[0]==std::vector<std::string>{"c.png","d.png"},"detaching representative promotes first remaining child");
    Variations::Ungroup(partial,{"c.png"});Check(partial.variations==std::vector<std::vector<std::string>>{{"e.png","f.png"}},"one remaining child becomes standalone");
    Variations::Ungroup(partial,{"e.png","f.png"});Check(partial.variations.empty(),"selecting all dissolves group");
    Library detachSelection;detachSelection.variations={{"a.png","b.png","c.png","d.png"}};
    checked={"b.png"};Variations::UngroupAndClearSelection(detachSelection,checked,checked);
    Check(checked.empty() && detachSelection.variations[0]==std::vector<std::string>{"a.png","c.png","d.png"},"toolbar detach clears selection with aliased targets");
    checked={"a.png"};const auto detachTargets=checked;
    Variations::UngroupAndClearSelection(detachSelection,detachTargets,checked);
    Check(checked.empty() && detachSelection.variations[0]==std::vector<std::string>{"c.png","d.png"},"context detach clears selection and keeps remaining group");
    {
        Variations::BackPressOwner owner;HoldButton hold;SubkeyState subkeys;
        bool expanded=true;int collapseCount=0,closeCount=0;unsigned deferred=0;
        const auto event=[&](bool down,bool pressed,float duration) {
            subkeys.Observe(false,8192,down,pressed);
            const auto result=owner.Observe(expanded,down,pressed);
            if(result.consume){hold={};subkeys.navPending&=~8192u;deferred&=~8192u;if(result.collapse)++collapseCount;}
            else {
                if(down)subkeys.navPending|=8192;
                if(!pressed && (subkeys.navPending&8192))deferred|=8192;
                if(hold.Update(down,pressed,duration,.6f))++closeCount;
            }
            subkeys.Finish(false,8192,pressed);return result;
        };
        const auto first=event(true,true,0);Check(first.consume && first.collapse,"physical B down requests one collapse before shortcut handling");
        expanded=false; // renderer has already closed the strip
        for(float duration:{.1f,.6f,1.f,2.f}){const auto held=event(false,true,duration);Check(held.consume && !held.collapse,"owned hold stays consumed after strip disappears");}
        const auto release=event(false,false,2.f);Check(release.consume && !release.collapse,"owned B release stays consumed");
        Check(collapseCount==1 && closeCount==0 && deferred==0,"B shared with .6s toggle and subkey never closes gallery or emits release tap");
        Check(!owner.owned,"release ends gesture ownership");
        const auto next=event(true,true,0);Check(!next.consume,"fresh B without strip returns to existing menu input");
        event(false,true,.7f);Check(closeCount==1,"new hold can close menu normally");
        event(false,false,.7f);
        owner={};Check(!owner.Observe(false,true,true).consume,"normal B press is never stolen");
        Check(!owner.Observe(true,false,true).consume,"opening a strip mid-press does not steal another gesture");
    }
    // Replay actual log order: translated UI B collapses first, input-owned
    // queued cancel arrives later. Neither order may close the parent.
    for(bool inputFirst:{false,true}) {
        bool expanded=true;unsigned block=0;int closes=0,collapses=0;
        const auto frame=[&](bool ownedRequest,unsigned translatedEdge,unsigned physical,unsigned held,unsigned deferred) {
            const auto oldBlock=block;
            auto edges=PadInputPolicy::SelectSource(0,translatedEdge,8192)&~oldBlock;
            block=PadInputPolicy::RemainingOpeningBlock(block,physical,held);
            edges=PadInputPolicy::MergeDeferred(edges,deferred,oldBlock);
            const auto action=Variations::BackActionFor(ownedRequest || (edges&8192),expanded,true,ownedRequest);
            if(action==Variations::BackAction::Collapse){expanded=false;++collapses;block|=8192;}
            if(action==Variations::BackAction::CloseGallery)++closes;
        };
        if(inputFirst){frame(true,0,8192,0,0);frame(false,8192,8192,8192,0);}
        else {frame(false,8192,8192,8192,0);frame(true,0,8192,8192,0);}
        frame(true,0,8192,8192,0); // duplicate delayed owned request remains collapse-only
        frame(false,8192,0,8192,0); // translated hold/release lag
        frame(false,0,0,0,8192); // deferred release tap is masked on release frame
        Check(collapses==1 && closes==0,"one physical B across UI/native/deferred paths collapses once and never closes gallery");
        frame(false,8192,8192,8192,0); // next distinct press after full release
        Check(closes==1,"independent subsequent B still closes gallery");
    }
    Check(Variations::BackActionFor(true,false,true,true)==Variations::BackAction::None,"late expansion-owned request cannot become parent close");
    {
        Variations::BackPressOwner late;
        const bool expanded=false;const unsigned guard=8192; // UI collapsed before native callback
        const auto result=late.Observe(expanded || (guard&8192),true,true);
        Check(result.consume && result.collapse,"release guard owns a native B down arriving after UI already collapsed");
        Check(Variations::BackActionFor(result.collapse,expanded,true,true)==Variations::BackAction::None,"late captured request cannot close parent");
        Check(late.Observe(false,false,true).consume,"late captured hold remains consumed");
        Check(late.Observe(false,false,false).consume,"late captured release remains consumed");
    }
    using Back=Variations::BackAction;
    Check(Variations::BackActionFor(true,true,true)==Back::Collapse,"B collapses an expanded group, never closes gallery");
    Check(Variations::BackActionFor(true,false,true)==Back::CloseGallery,"B closes gallery only without an expansion");
    Check(Variations::BackActionFor(false,true,true)==Back::None,"no B edge keeps expansion open");
    Check(Variations::BackActionFor(true,true,false)==Back::None,"popup/text/blocked navigation retains B ownership");
    for(bool pad:{false,true})for(bool click:{false,true}) {
        Variations::Interaction view;view.photo="a.png";view.pad=pad;view.click=click;
        const auto action=Variations::BackActionFor(true,!view.photo.empty(),true);
        Check(action==Back::Collapse,"mouse-hover, mouse-click and pad expansion all own first B");
        if(action==Back::Collapse)view={};
        Check(view.photo.empty() && !view.pad && !view.click,"collapse releases expansion input ownership");
        Check(Variations::BackActionFor(false,!view.photo.empty(),true)==Back::None,"same consumed edge cannot fall through into gallery close");
        Check(Variations::BackActionFor(true,!view.photo.empty(),true)==Back::CloseGallery,"a subsequent B can close the gallery");
    }
    Variations::HoverClock clock;
    using Action=Variations::PrimaryAction;
    Check(Variations::PhotoAction(true,false,false,false)==Action::None,"hover must not open or equip in click mode");
    Check(Variations::PhotoAction(true,false,true,false)==Action::Expand,"representative click expands instead of equipping");
    Check(Variations::PhotoAction(false,false,true,false)==Action::Apply,"ordinary photos keep one-click apply");
    Check(Variations::PhotoAction(true,true,true,false)==Action::Apply,"legacy hover-mode click keeps apply behavior");
    Check(Variations::PhotoAction(true,false,true,true)==Action::None,"drag/pad/overlay input must not also apply a photo");
    Check(Variations::PhotoAction(false,true,true,true)==Action::None,"blocked single-photo input stays inert");
    Variations::Interaction interaction;
    // Regression: normal frames with no open strip must preserve accumulated dwell.
    const std::map<std::string,std::vector<Preset>> available{{"a",{cards[0],cards[1]}}};
    for(unsigned t=1000;t<1250;t+=10) {
        if(!interaction.Reconcile(available))interaction={};
        Check(!interaction.clock.Ready("a",t),"dwell not ready before deadline");
    }
    Check(interaction.Reconcile(available) && interaction.clock.Ready("a",1250),"empty active photo must not reset dwell between frames");
    interaction.photo="missing";Check(!interaction.Reconcile(available),"missing active group invalidates interaction");
    auto selection=std::set<std::string>{};
    auto groupedCards=cards;auto selectable=Variations::Collapse(groupedCards,ReadLibrary(path));
    // path is a legacy library at this point; construct an active group explicitly.
    Library selectionLibrary;Variations::Group(selectionLibrary,cards,{"a.png","b.png"});
    groupedCards=cards;selectable=Variations::Collapse(groupedCards,selectionLibrary);
    Variations::ToggleSelection(selection,"a.png",selectable);
    Check(selection==std::set<std::string>({"a.png","b.png"}),"collapsed card selects all members");
    Variations::ToggleSelection(selection,"a.png",selectable);Check(selection.empty(),"collapsed card deselects all members");
    Variations::ToggleSelection(selection,"b.png",selectable);Check(selection==std::set<std::string>{"b.png"},"expanded child selects independently");
    Variations::ToggleSelection(selection,"a.png",selectable);Check(selection.size()==2,"partially selected group selects remainder");
    Check(Variations::DragSelection({},"a.png",selectable)==std::set<std::string>({"a.png","b.png"}),"drag unselected representative carries complete group");
    Check(Variations::DragSelection({"a.png","c.png"},"a.png",selectable)==std::set<std::string>({"a.png","b.png","c.png"}),"drag partial group fills members and preserves other selection");
    Check(Variations::DragSelection({"c.png"},"a.png",selectable)==std::set<std::string>({"a.png","b.png"}),"grab unselected group replaces unrelated selection");
    Check(!clock.Ready("a",1000) && !clock.Ready("a",1249) && clock.Ready("a",1250),"hover dwell");
    Check(!clock.Ready("b",1251),"moving across groups resets dwell");
    Check(!clock.Leave(false,2000) && !clock.Leave(false,2099),"close grace");
    Check(!clock.Leave(true,2100),"crossing into strip cancels close");
    Check(!clock.Leave(false,2200) && clock.Leave(false,2300),"close after 100 ms outside");
    Variations::HoverClock clickClock;
    Check(!clickClock.Leave(false,3000,250) && !clickClock.Leave(false,3249,250),"click expansion waits before closing");
    Check(!clickClock.Leave(true,3249,250),"reentering cancels click close grace");
    Check(!clickClock.Leave(false,3300,250) && clickClock.Leave(false,3550,250),"click expansion closes after sustained 250ms leave");
    std::cout<<"Variation grouping, filtering, persistence and hover timing passed\n";
    return 0;
}catch(const std::exception& e){std::cerr<<e.what();return 1;}}
