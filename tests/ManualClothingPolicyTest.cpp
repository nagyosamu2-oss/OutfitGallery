#include "ManualClothingPolicy.h"
#include <stdexcept>
void Require(bool ok){if(!ok)throw std::runtime_error("Manual clothing policy regression");}
int main(){using namespace Gallery;
    // A female player with a custom race may already display an item whose
    // declared race/model metadata fails the old preflight. Manual choices are
    // allowed through; randomized candidates keep the original prediction.
    Require(ClothingModelCandidate(true,false,true,false,true));
    Require(!ClothingModelCandidate(false,false,true,false,true));
    Require(ClothingModelCandidate(true,false,false,false,true));
    Require(!ClothingModelCandidate(false,true,false,false,true));
    Require(ClothingModelCandidate(false,true,true,true,false));
    Require(!ClothingModelCandidate(true,true,true,false,false));
    Require(ClothingPluginCandidate(true,true));
    Require(!ClothingPluginCandidate(false,true));
    Require(ClothingPluginCandidate(false,false));
    Require(ClothingPlayableCandidate(true,true));
    Require(!ClothingPlayableCandidate(false,true));
    Require(ClothingPlayableCandidate(false,false));
}
