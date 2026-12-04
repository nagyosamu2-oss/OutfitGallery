#pragma once
#include <algorithm>
#include <cstdint>
#include <vector>
#include <string>
#include <string_view>
namespace Gallery {
enum class ClothingSort {basic,body,slot,name};
constexpr ClothingSort NextClothingSort(ClothingSort order){return static_cast<ClothingSort>((static_cast<unsigned>(order)+1)%4);}
inline std::string ClothingNameKey(std::string_view name){std::string key(name);for(auto& c:key)if(c>='A' && c<='Z')c=static_cast<char>(c+'a'-'A');return key;}
constexpr unsigned ClothingLowestSlot(std::uint32_t mask) {
    for(unsigned n=0;n<32;++n)if(mask&(1u<<n))return n+30;
    return 64;
}
constexpr unsigned ClothingBodyOrder(std::uint32_t mask) {
    if(mask&(1u<<2))return 1; // torso-containing outfits belong to Body
    if(mask&((1u<<0)|(1u<<1)|(1u<<11)|(1u<<12)))return 0; // head, hair, long hair, circlet
    if(mask&((1u<<3)|(1u<<4)))return 2; // hands, forearms
    if(mask&((1u<<7)|(1u<<8)))return 3; // feet, calves
    if(mask&((1u<<5)|(1u<<6)))return 4; // amulet, ring
    return 5;
}
template<class Name>
inline void SortClothingRows(std::vector<std::size_t>& rows,const std::vector<std::uint32_t>& slots,ClothingSort order,Name name) {
    if(order==ClothingSort::basic)return;
    if(order==ClothingSort::name) {
        // Fold ASCII case once per visible row; retain UTF-8 names and stable ties.
        std::vector<std::pair<std::size_t,std::string>> keys;keys.reserve(rows.size());
        for(auto n:rows)keys.emplace_back(n,ClothingNameKey(name(n)));
        std::stable_sort(keys.begin(),keys.end(),[](const auto& a,const auto& b){return a.second<b.second;});
        for(std::size_t n=0;n<rows.size();++n)rows[n]=keys[n].first;
        return;
    }
    const auto key=[&](auto n){const auto mask=n<slots.size()?slots[n]:0u;return order==ClothingSort::body?ClothingBodyOrder(mask):ClothingLowestSlot(mask);};
    // The incoming order is the session's stable basic order. Never use worn
    // state or plugin load order as tie breakers while comparing parts.
    std::stable_sort(rows.begin(),rows.end(),[&](auto a,auto b){return key(a)<key(b);});
}
inline void SortClothingRows(std::vector<std::size_t>& rows,const std::vector<std::uint32_t>& slots,ClothingSort order) {
    SortClothingRows(rows,slots,order,[](auto){return std::string_view{};});
}
}
