#pragma once
#include "ClothingCandidateSources.h"
#include <cmath>
namespace Gallery {
inline float CameraVerticalInput(float value,bool inverted){return inverted?-value:value;}
constexpr std::uint32_t DefaultEditorWigSlots=0x802; // 31 and 41
constexpr bool IncludeEditorSource(std::uint32_t slots,bool includeWigs,std::uint32_t wigSlots) {
    return includeWigs || !(slots&wigSlots) || (slots&(1u<<2)); // preserve torso outfits
}
constexpr std::size_t FavoritePluginLimit=64;
inline bool ValidFavoritePlugin(const std::string& name) {
    if(name.empty() || name.size()>255 || name.find_first_of("/\\:\r\n\t")!=std::string::npos ||
        std::any_of(name.begin(),name.end(),[](unsigned char c){return c<32;}))return false;
    const auto key=ClothingSourceKey(name);
    return key.ends_with(".esp") || key.ends_with(".esm") || key.ends_with(".esl");
}
inline bool HasFavoritePlugin(const std::vector<std::string>& favorites,const std::string& name) {
    const auto key=ClothingSourceKey(name);
    return std::any_of(favorites.begin(),favorites.end(),[&](const auto& p){return ClothingSourceKey(p)==key;});
}
inline bool AddFavoritePlugin(std::vector<std::string>& favorites,const std::string& name) {
    if(!ValidFavoritePlugin(name) || favorites.size()>=FavoritePluginLimit || HasFavoritePlugin(favorites,name))return false;
    favorites.push_back(name);return true;
}
}
