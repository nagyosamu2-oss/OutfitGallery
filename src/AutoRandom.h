#pragma once
#include "Presets.h"
#include <random>
#include <string_view>
namespace Gallery::AutoRandom {
// A bounded, path-safe assignment token, never a capture or preset file.
inline bool IsRandom(std::string_view value) {return value.starts_with("@random-");}
inline std::optional<std::string> CategoryID(std::string_view value) {
    if(!IsRandom(value) || !value.ends_with(".png"))return {};
    value.remove_prefix(8);value.remove_suffix(4);
    if(value.size()%2 || value.size()>160)return {};
    std::string id;
    auto digit=[](char c)->int {return c>='0' && c<='9'?c-'0':c>='a' && c<='f'?c-'a'+10:-1;};
    for(std::size_t i=0;i<value.size();i+=2) {
        const int a=digit(value[i]),b=digit(value[i+1]);if(a<0 || b<0 || !(a*16+b))return {};
        id+=static_cast<char>(a*16+b);
    }
    return id;
}
inline std::string Token(std::string_view id) {
    if(id.size()>80 || id.find('\0')!=std::string_view::npos)throw std::runtime_error("Invalid random outfit tab");
    std::string result="@random-";constexpr char hex[]="0123456789abcdef";
    for(unsigned char c:id){result+=hex[c>>4];result+=hex[c&15];}
    return result+".png";
}
inline bool NormalTab(const Library& library,const std::string& id) {
    if(id.empty())return true;
    return std::any_of(library.categories.begin(),library.categories.end(),[&](const auto& c){return c.id==id && !c.accessories && !c.weapons;});
}
inline bool Eligible(const Preset& p,const Library& library,const std::string& category,bool bathing=false) {
    if(!NormalTab(library,category) || p.weapons || p.accessories || p.slotMask || p.exchangeSlots || (p.bathingNude && !bathing))return false;
    const auto it=library.labels.find(p.photo);
    if(it!=library.labels.end()) {
        const auto& label=it->second;
        if(label.deleted || label.exchangeSlots || (label.outfitItems && label.outfitItems->empty()))return false;
        if(!category.empty() && std::find(label.categories.begin(),label.categories.end(),category)==label.categories.end())return false;
    } else if(!category.empty())return false;
    return (bathing && p.bathingNude) || std::any_of(p.items.begin(),p.items.end(),[](const auto& item){return item.kind=="armor";});
}
inline std::vector<std::string> Candidates(const std::vector<Preset>& presets,const Library& library,const std::string& category,bool bathing=false) {
    std::vector<std::string> result;
    for(const auto& p:presets)if(Eligible(p,library,category,bathing))result.push_back(p.photo);
    return result;
}
template<class Random> std::string Pick(std::vector<std::string> candidates,const std::string& previous,Random& random) {
    if(candidates.size()>1)std::erase(candidates,previous);
    if(candidates.empty())return {};
    return candidates[std::uniform_int_distribution<std::size_t>(0,candidates.size()-1)(random)];
}
inline Preset ClothingOnly(const Preset& source) {
    auto p=ClothingPreset(source);p.weaponPhoto.clear();p.shout.reset();return p;
}
}
