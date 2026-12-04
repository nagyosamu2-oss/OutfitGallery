#include "ClothingHoverPreview.h"
#include "ClothingEditHistory.h"
#include <cassert>
#include <optional>
#include <stdexcept>
int main(){using namespace Gallery;
    ClothingAreaDwell area;
    assert(!area.Update(true,.05f));assert(!area.Update(true,.05f));
    assert(!area.Update(false,.05f)); // passing onward to the preview cancels pending restore/open
    assert(!area.Update(true,.05f));assert(!area.Update(true,.05f));assert(!area.Update(true,.05f));assert(area.Update(true,.05f));
    area.Reset();assert(!area.Update(true,.05f));
    area.Reset();assert(!area.Update(true,.05f,.15f));assert(!area.Update(true,.05f,.15f));assert(area.Update(true,.05f,.15f));
    assert(!area.Update(true,.05f,.2f)); // moving to the history zone starts its own dwell
    assert(!area.Update(true,.05f,.2f));assert(!area.Update(true,.05f,.2f));assert(area.Update(true,.05f,.2f));
    ClothingHoverPreview dwell;for(int n=0;n<100;++n)assert(!dwell.Update(1,.02f,0));
    dwell.Input(false,true);assert(dwell.padSelection);dwell.Input(true,false);assert(!dwell.padSelection);
    dwell.enabled=true;for(int n=0;n<11;++n)assert(!dwell.Update(1,.025f,0));assert(dwell.Update(1,.025f,0)==1);
    for(int n=0;n<100;++n)assert(!dwell.Update(1,.02f,0));
    dwell.Update(2,.1f,0);dwell.Update(3,.1f,0);assert(!dwell.Update(2,.1f,0));
    dwell.Update(2,.1f,0);assert(dwell.Update(2,.1f,0)==2);
    assert(!dwell.Update(2,.1f,1)); // confirmed state change restarts dwell
    dwell.enabled=false;assert(!dwell.Update(3,1.f,1));
    ClothingEditHistory history;history.slots={4,4,128};history.current.selected={true,false,true};history.Normalize(history.current);history.opening=history.current;
    assert(ClothingPreviewSelection(history.current.selected,history.slots,1,{true,false,false})==history.current.selected);
    assert(ClothingPreviewSelection(history.current.selected,history.slots,1,{false,false,false})==std::vector<bool>({false,true,true}));
    const auto selected=ClothingPreviewSelection(history.current.selected,history.slots,1);
    assert(selected==std::vector<bool>({false,true,true}) && history.undo.empty() && history.current.selected[0]);
    assert(ClothingPreviewSelection(history.current.selected,history.slots,0)==history.current.selected);
    using Outfit=std::vector<bool>;Outfit actual=history.current.selected;std::optional<Outfit> temporary;int applies{};bool broken{};
    const auto read=[&]{return std::optional<Outfit>(actual);};const auto same=[](const auto& a,const auto& b){return a==b;};
    const auto apply=[&](const auto& target){++applies;if(!broken || target==history.current.selected)actual=target;};
    ApplyClothingPreview(selected,history.current.selected,temporary,apply,read,same);
    assert(temporary && applies==1 && actual==selected && history.undo.empty());
    ApplyClothingPreview(selected,history.current.selected,temporary,apply,read,same);assert(applies==1); // repeat/promotion skips rebuild
    history.Toggle(1);assert(history.undo.size()==1 && history.current.selected==selected);temporary.reset(); // click commits exactly once
    const auto other=ClothingPreviewSelection(history.current.selected,history.slots,0);
    ApplyClothingPreview(other,history.current.selected,temporary,apply,read,same);
    ApplyClothingPreview(history.current.selected,history.current.selected,temporary,apply,read,same);
    assert(!temporary && actual==history.current.selected && history.undo.size()==1); // OFF/commit restore
    broken=true;bool rejected{};try{ApplyClothingPreview(other,history.current.selected,temporary,apply,read,same);}catch(...){rejected=true;}
    assert(rejected && !temporary && actual==history.current.selected && history.undo.size()==1);
    broken=false;history.Toggle(1); // OFF the committed B returns to opening A.
    assert(history.current.selected==history.opening.selected && history.undo.size()==2);
    actual=history.current.selected;
    const auto trialAgain=ClothingPreviewSelection(history.current.selected,history.slots,1);
    ApplyClothingPreview(trialAgain,history.current.selected,temporary,apply,read,same);
    ApplyClothingPreview(history.current.selected,history.current.selected,temporary,apply,read,same);
    assert(!temporary && actual==history.opening.selected && history.undo.size()==2);
    actual={false,false,false};const auto before=applies;rejected=false;
    try{ApplyClothingPreview(other,history.current.selected,temporary,apply,read,same);}catch(...){rejected=true;}
    assert(rejected && applies==before); // never overwrite external appearance changes
}
