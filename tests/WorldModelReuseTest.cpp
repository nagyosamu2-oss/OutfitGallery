#include "WorldModelReusePolicy.h"
#include "ClothingWornSelection.h"
#include <stdexcept>
#include <iostream>
void Check(bool v,const char* text){if(!v)throw std::runtime_error(text);}
int main(){try {
    using namespace Gallery;using A=WorldModelLoadAction;
    Check(!RecoverIdleWorldModel(true,true,false,20),"Zero bounds cannot justify interrupting an active load");
    Check(!RecoverIdleWorldModel(false,false,false,4),"Never recover a foreign scene");
    Check(!RecoverIdleWorldModel(true,false,false,1),"One idle tick is insufficient for recovery");
    Check(RecoverIdleWorldModel(true,false,false,2),"Task-free zero-bound cached item can be cleared before next selection");
    Check(!RecoverIdleWorldModel(true,false,true,4),"Valid scene keeps its fast reuse path");
    Check(PlanWorldModelLoad(false,true,0,false,0)==A::begin,"First item begins a native scene");
    Check(PlanWorldModelLoad(true,false,4,true,4)==A::wait,"Even a cached selection waits for an in-flight load");
    Check(PlanWorldModelLoad(true,true,1,true,4)==A::switchItem,"Cached selection at capacity must not rebuild the scene");
    Check(PlanWorldModelLoad(true,true,1,false,3)==A::switchItem,"New selection below the bound reuses its scene");
    Check(PlanWorldModelLoad(true,true,1,false,4)==A::wait,"Capacity eviction must not tear down a newly completed scene");
    Check(PlanWorldModelLoad(true,true,2,false,4)==A::restart,"Stable complete scene can be cleared at the cache bound");
    unsigned tracked=0,restarts=0;
    for(unsigned n=0;n<1000;++n) {
        auto a=PlanWorldModelLoad(tracked!=0,true,4,false,tracked);
        if(a==A::restart){++restarts;tracked=0;}
        ++tracked;Check(tracked<=WorldModelCacheLimit,"Browsing large catalogs stays bounded");
    }
    Check(restarts>0,"Large catalogs exercise bounded scene eviction");
    ClothingWornSelection panel;
    panel.Update(true,1,{true,false,false});Check(panel.rows==std::vector<std::size_t>{0},"Panel opens with currently selected items only");
    panel.Update(true,1,{false,false,false});Check(panel.rows==std::vector<std::size_t>{0},"Explicitly removed row remains available until panel closes");
    panel.Update(false,1,{false,true,false});Check(panel.rows.empty() && !panel.open,"Hiding the panel clears its temporary snapshot");
    panel.Update(true,1,{false,true,false});Check(panel.rows==std::vector<std::size_t>{1},"Reopening does not retain earlier trial history");
    panel.Update(true,1,{false,true,true});Check(panel.rows==std::vector<std::size_t>({1}),"Current selected additions wait until reopening");
    panel.Update(false,1,{false,true,true});panel.Update(true,1,{false,true,true},{0,2,0});
    Check(panel.rows==std::vector<std::size_t>({1,2}) && panel.historyRows==std::vector<std::size_t>({0}),"Reopening refreshes current/history with equipped duplicates filtered");
    panel.Update(true,1,{true,false,false},{2,1,0});
    Check(panel.rows==std::vector<std::size_t>({1,2}) && panel.historyRows==std::vector<std::size_t>({0}),"Equipping history and removing current cannot change section membership");
    panel.Update(false,1,{true,false,false});Check(panel.rows.empty() && panel.historyRows.empty(),"Closing clears both snapshots");
    panel.Update(true,1,{true,false,false},{2,1,0});
    Check(panel.rows==std::vector<std::size_t>({0}) && panel.historyRows==std::vector<std::size_t>({2,1}),"Next opening refreshes newest-first history without wearing duplicates");
    panel.Update(true,2,{true,false,false});Check(panel.rows==std::vector<std::size_t>{0},"New session discards the old snapshot");Check(panel.historyRows.empty(),"Session change also clears old history rows");
    std::cout<<"Bounded model scene reuse and current-panel snapshot passed\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
