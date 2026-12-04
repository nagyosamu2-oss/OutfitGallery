#pragma once
#include <cstddef>
#include <algorithm>
#include <array>
namespace Gallery {
enum class ClothingPadArea {controls,candidates,worn,photos};
enum class ClothingPadControl {sets,head,accessories,favorites,cancel,apply,reset,sources,wigs,wigOptions};
struct ClothingEditorPadState {
    ClothingPadArea area{ClothingPadArea::controls};
    ClothingPadControl control{ClothingPadControl::sets};
    std::size_t row{static_cast<std::size_t>(-1)},wornRow{static_cast<std::size_t>(-1)};
    bool wornHistory{},actionFocused{},worn{},focusRoot{},focusCandidates{},focusWorn{},focusPhotos{},popupOpen{};
    void Reset(){*this={};}
    void Controls(){actionFocused=false;area=ClothingPadArea::controls;worn=false;focusRoot=true;focusCandidates=focusWorn=focusPhotos=false;}
    void Action(int direction) {
        constexpr std::array actions{ClothingPadControl::apply,ClothingPadControl::reset,ClothingPadControl::sets,
            ClothingPadControl::head,ClothingPadControl::accessories,ClothingPadControl::sources,ClothingPadControl::wigs,ClothingPadControl::wigOptions};
        const auto found=std::find(actions.begin(),actions.end(),control);
        if(area!=ClothingPadArea::controls || !actionFocused || found==actions.end())control=actions.front();
        else control=actions[std::clamp(static_cast<int>(found-actions.begin())+direction,0,static_cast<int>(actions.size())-1)];
        Controls();
    }
    void Candidates(){area=ClothingPadArea::candidates;worn=false;focusCandidates=true;focusRoot=focusWorn=focusPhotos=false;}
    void Worn(){area=ClothingPadArea::worn;worn=true;focusWorn=true;focusRoot=focusCandidates=focusPhotos=false;}
};
}
