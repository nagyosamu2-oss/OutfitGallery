#include "ClothingSort.h"
#include "ClothingRecentSelection.h"
#include "ClothingCandidateFilter.h"
#include <stdexcept>
#include <array>
void Require(bool ok){if(!ok)throw std::runtime_error("Clothing candidate filter regression");}
int main(){using namespace Gallery;
    for(auto name:{"Skyrim.esm","UPDATE.ESM","Dawnguard.esm","HearthFires.esm","Dragonborn.esm"})Require(OfficialClothingPlugin(name));
    Require(!OfficialClothingPlugin("UBE Skyrim Patch.esp"));
    std::array<std::string,4> owners{"Clothes.esp","Clothes.esp","Skyrim.esm","UBE patch.esp"};
    std::vector<std::size_t> candidates{1,2,3,999,3};
    std::vector<bool> selected{true,false,false,false},compatible{false,false,true,true};
    auto owner=[&](auto n){return owners[n];};
    Require(ClothingCandidateRows(candidates,selected,compatible,4,true,false,false,owner)==std::vector<std::size_t>({0,2,3}));
    Require(ClothingCandidateRows(candidates,selected,compatible,4,false,false,false,owner)==std::vector<std::size_t>({0,1,2,3}));
    Require(ClothingCandidateRows(candidates,selected,compatible,4,true,true,true,owner)==std::vector<std::size_t>({0,3}));
    // Explicit plugin browsing ignores the official exclusion; selected official
    // armor stays actionable even when it is outside the current candidate pool.
    selected[2]=true;
    Require(ClothingCandidateRows({},selected,compatible,4,true,true,true,owner)==std::vector<std::size_t>({0,2}));
    selected[0]=false;selected[2]=false;
    Require(ClothingCandidateRows(candidates,selected,compatible,4,true,false,true,owner)==std::vector<std::size_t>({2,3}));
    Require(ClothingCandidateRows(candidates,selected,{},4,true,false,false,owner)==std::vector<std::size_t>({1,2,3}));
    // Opening equipment and tried replacements remain in their original rows
    // even after OFF, conflict replacement, undo, or a different catalog.
    std::vector<bool> seen{true,true,false,false};
    selected={true,false,false,false};
    auto before=ClothingCandidateRows(candidates,selected,compatible,4,true,true,true,owner,seen);
    Require(before==std::vector<std::size_t>({0,1,3}));
    selected={false,true,false,false};
    Require(ClothingCandidateRows(candidates,selected,compatible,4,true,true,true,owner,seen)==before);
    selected={false,false,false,false};
    Require(ClothingCandidateRows(candidates,selected,compatible,4,true,true,true,owner,seen)==before);
    Require(ClothingCandidateRows({},selected,compatible,4,true,true,true,owner,seen)==std::vector<std::size_t>({0,1}));
    Require(ClothingCandidateRows({3,2,1,0},selected,compatible,4,false,false,false,owner,seen)==std::vector<std::size_t>({0,1,2,3}));
    using Gallery::ClothingSort;
    const std::vector<std::uint32_t> masks{1u<<7,1u<<1,1u<<2,1u<<3,1u<<6,1u<<22,1u<<0,1u<<12,(1u<<0)|(1u<<2),0};
    std::vector<std::size_t> basic{0,1,2,3,4,5,6,7,8,9};auto body=basic,slots=basic;
    Gallery::SortClothingRows(body,masks,ClothingSort::body);
    Require(body==std::vector<std::size_t>({1,6,7,2,8,3,0,4,5,9})); // stable ties, torso-bearing robe stays with Body
    Gallery::SortClothingRows(slots,masks,ClothingSort::slot);
    Require(slots==std::vector<std::size_t>({6,8,1,2,3,4,0,7,5,9})); // lowest slot wins for multi-slot pieces
    Gallery::SortClothingRows(basic,masks,ClothingSort::basic);Require(basic==std::vector<std::size_t>({0,1,2,3,4,5,6,7,8,9}));
    // Fresh projection makes basic order reversible and independent of ON/OFF.
    selected={true,false,false,false};seen={true,true,true,true};
    auto on=ClothingCandidateRows({3,2,1,0},selected,compatible,4,false,false,false,owner,seen);
    selected={false,true,false,false};auto off=ClothingCandidateRows({3,2,1,0},selected,compatible,4,false,false,false,owner,seen);
    Gallery::SortClothingRows(on,masks,ClothingSort::body);Gallery::SortClothingRows(off,masks,ClothingSort::body);Require(on==off);
    const std::vector<std::string> names{"Zulu","alpha","ALPHA","Beta","手袋","靴"};
    std::vector<std::size_t> byName{0,1,2,3,4,5};
    SortClothingRows(byName,{},ClothingSort::name,[&](auto n){return names[n];});
    Require(byName==std::vector<std::size_t>({1,2,3,0,4,5}));
    Require(NextClothingSort(ClothingSort::basic)==ClothingSort::body && NextClothingSort(ClothingSort::body)==ClothingSort::slot && NextClothingSort(ClothingSort::slot)==ClothingSort::name && NextClothingSort(ClothingSort::name)==ClothingSort::basic);
    ClothingRecentSelection recent;Require(recent.rows.empty());
    recent.Touch(9);recent.Touch(2);recent.Touch(7);recent.Touch(2);
    Require(recent.rows==std::vector<std::size_t>({2,7,9}));
    std::vector<bool> recentSelected(10);recentSelected[2]=true;recentSelected[9]=true;
    Require(recent.Visible(recentSelected)==std::vector<std::size_t>({7}));
    recentSelected[2]=false;
    Require(recent.Visible(recentSelected)==std::vector<std::size_t>({2,7}));
    Require(recent.rows==std::vector<std::size_t>({2,7,9})); // filtering retains MRU order and records
    recent.Reset();Require(recent.rows.empty());
    Require(Gallery::ClothingLowestSlot(0)==64 && Gallery::ClothingBodyOrder(0)==5);
}
