#include "ClothingNameSearch.h"
#include <cassert>
using namespace Gallery;
int main() {
    ClothingNameQuery query(" eARRing, イヤリング、ピアス，Silver Ear Cuff ");
    assert(query.Matches("Gold EARRINGS") && query.Matches("銀のイヤリング") && query.Matches("小さなピアス") && query.Matches("Silver Ear Cuff"));
    assert(!query.Matches("Silver sword") && ClothingNameQuery(" , 、， ").Empty());
    assert(ClothingNameQuery("").Matches("Anything"));
    std::vector<ClothingNameSearchEntry<int>> index;
    for(int n=0;n<620;++n)index.push_back({n,"earring "+std::to_string(n)});
    index.push_back({1000,"sword"});
    const auto found=FindClothingNames(index,ClothingNameQuery("Earring"));
    assert(found.total==620 && found.items.size()==500 && found.items.front()==0 && found.items.back()==499);
    assert(FindClothingNames(index,ClothingNameQuery("absent")).items.empty());
    assert(FindClothingNames(index,ClothingNameQuery("")).items.empty()); // blank never requests the whole catalog
    for(auto& entry:index)entry.compatible=entry.item>=600;
    const auto compatible=FindClothingNames(index,ClothingNameQuery("earring"),true);
    assert(compatible.total==20 && compatible.items.front()==600); // apply compatibility before limiting the results
    ClothingSearchDebounce delay;
    assert(!delay.Due("ear",false,100));assert(!delay.Due("ear",false,349));assert(delay.Due("ear",false,350));
    delay.Sent("ear");assert(!delay.Due("ear",true,1000));
    assert(!delay.Due("earring",true,1000));assert(delay.Due("earring",true,1250));delay.Sent("earring");
    assert(delay.Due("",true,1251));delay.Sent("");assert(!delay.Due("",false,2000));
    assert(!delay.Due("earring",false,2001));assert(delay.Due("earring",false,2251));
}
