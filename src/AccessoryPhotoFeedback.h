#pragma once
#include "AccessoryToggle.h"
namespace Gallery::AccessoryPhotoFeedback {
struct Armor {std::uint32_t id{},slots{};};
inline std::vector<std::uint32_t> Visible(const std::vector<Armor>& actual,std::uint32_t scope,const std::vector<Armor>& appearance) {
    std::vector<std::uint32_t> result;
    for(const auto& a:actual)if(!(a.slots&scope))result.push_back(a.id);
    for(const auto& a:appearance)if(a.id && std::find(result.begin(),result.end(),a.id)==result.end())result.push_back(a.id);
    return result;
}
inline std::uint32_t Colour(bool cursor,bool worn) {return cursor?0xFF70C6E8u:worn?0xFFFFB030u:0u;}
struct Key {
    unsigned session{},actor{},presets{},library{};
    bool operator==(const Key&)const=default;
};
}
