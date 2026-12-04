#pragma once
#include "TransmogIdentity.h"
namespace Gallery {
// A manual choice must not be rejected by our prediction of the engine's
// race/sex selection. Still require a declared model; do not alter ARMA data.
constexpr bool ClothingModelCandidate(bool manual,bool raceMatch,bool female,bool maleModel,bool femaleModel) {
    return manual?(maleModel || femaleModel):(raceMatch && HasAppearanceModel(female,maleModel,femaleModel));
}
constexpr bool ClothingPluginCandidate(bool manual,bool officialFile) {return manual || !officialFile;}
constexpr bool ClothingPlayableCandidate(bool manual,bool nonPlayable) {return manual || !nonPlayable;}
}
