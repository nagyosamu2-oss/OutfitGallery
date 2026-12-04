#include "ClothingEditorActions.h"
#include <cassert>
#include <vector>
using namespace Gallery;
int main() {
    Preset visible;visible.name="Edited outfit";
    for(auto slots:{4u,128u,3u,0u,512u}) {Item i;i.plugin="test.esp";i.localID=slots;i.name="piece";i.kind="armor";visible.items.push_back(i);}
    auto mask=[](const Item& i){return i.localID;};
    auto full=ClothingCapturePreset(visible,3,0,mask);
    assert(full.items.size()==3 && !full.accessories && full.slotMask==0);
    auto head=ClothingCapturePreset(visible,5,3,mask);
    assert(head.items.size()==1 && head.items[0].localID==3 && head.slotMask==3);
    auto accessory=ClothingCapturePreset(visible,6,0,mask);
    assert(accessory.accessories && accessory.items.size()==3 && accessory.slotMask==135);
    bool rejected=false;try{ClothingCapturePreset(visible,5,1,mask);}catch(...){rejected=true;}assert(rejected);
    rejected=false;try{ClothingCapturePreset(visible,5,0,mask);}catch(...){rejected=true;}assert(rejected);
    assert(IsClothingCapture(3) && IsClothingCapture(5) && IsClothingCapture(6));
    assert(!IsClothingCapture(4) && !IsClothingCapture(39) && !IsClothingCapture(2));
    std::vector<int> events;int equipment=1;bool committed=false;
    CommitClothingEquipment([&]{events.push_back(1);equipment=2;},[&]{events.push_back(2);return equipment==2;},[&]{assert(false);},[&]{events.push_back(3);committed=true;});
    assert(committed && equipment==2 && events==std::vector<int>({1,2,3}));
    committed=false;rejected=false;
    try{CommitClothingEquipment([&]{equipment=3;},[]{return false;},[&]{equipment=2;},[&]{committed=true;});}catch(...){rejected=true;}
    assert(rejected && !committed && equipment==2);
    rejected=false;try{CommitClothingEquipment([]{throw std::runtime_error("Not owned");},[]{assert(false);return true;},[&]{equipment=2;},[&]{committed=true;});}catch(const std::exception& e){rejected=std::string(e.what())=="Not owned";}
    assert(rejected && !committed);
    rejected=false;try{CommitClothingEquipment([]{},[]{return false;},[]{throw std::runtime_error("restore failed");},[&]{committed=true;});}catch(const std::exception& e){rejected=std::string(e.what()).find("apply and restore failed")!=std::string::npos;}
    assert(rejected && !committed);
    // An explicit empty selection still reaches the ordinary equipment transaction.
    CommitClothingEquipment([&]{equipment=0;},[&]{return equipment==0;},[]{assert(false);},[&]{committed=true;});
    assert(equipment==0 && committed);
}
