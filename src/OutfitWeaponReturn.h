#pragma once
#include "Presets.h"
#include "WeaponInstanceBindings.h"
#include <nlohmann/json.hpp>
#include <array>
#include <optional>
#include <set>
namespace Gallery::OutfitWeaponReturn {
struct Hands {Preset weapons;std::array<std::uint32_t,2> spells{};};
inline bool SameHands(const Hands& a,const Hands& b) {
    if(a.spells!=b.spells)return false;
    const auto keys=[](const Hands& h) {
        std::set<std::tuple<std::string,std::uint32_t,std::string,std::string,std::uint64_t,std::uint16_t>> result;
        for(const auto& i:h.weapons.items)if(i.kind!="ammo")result.emplace(i.plugin,i.localID,i.kind,i.hand,i.preferred.scope,i.preferred.id);
        return result;
    };
    // Ammunition can be consumed without a deliberate weapon change.
    return keys(a)==keys(b);
}
struct State {
    Hands original,expected;
    bool active{};
    void Cancel(){*this={};}
    void Check(const Hands& current){if(active && !SameHands(current,expected))Cancel();}
    void Begin(const Hands& current,bool linked,bool enabled) {
        if(!enabled){Cancel();return;}
        Check(current);
        if(linked && !active){original=expected=current;active=true;}
    }
    void Applied(const Hands& current){if(active)expected=current;}
};
constexpr std::size_t maxBytes=32768;
inline std::uint64_t Number(const nlohmann::json& value,std::uint64_t maximum) {
    if(!value.is_number_unsigned() && !(value.is_number_integer() && value.get<std::int64_t>()>=0))throw std::runtime_error("Invalid return identity");
    const auto result=value.get<std::uint64_t>();if(result>maximum)throw std::runtime_error("Return identity out of range");return result;
}
inline nlohmann::json EncodeHands(const Hands& hands) {
    nlohmann::json items=nlohmann::json::array();
    for(const auto& i:hands.weapons.items)items.push_back({{"plugin",i.plugin},{"id",i.localID},{"name",i.name},{"kind",i.kind},{"hand",i.hand},{"scope",i.preferred.scope},{"uid",i.preferred.id},{"custom",i.preferred.custom}});
    return {{"items",items},{"spells",hands.spells}};
}
template<class Resolve> Hands DecodeHands(const nlohmann::json& value,Resolve resolve) {
    Hands result;result.weapons.weapons=true;result.weapons.name="Outfit return";
    const auto& items=value.at("items");if(!items.is_array() || items.size()>4)throw std::runtime_error("Invalid return item count");
    std::set<std::string> slots;
    for(const auto& v:items) {
        Item i;i.plugin=v.at("plugin").get<std::string>();i.name=v.at("name").get<std::string>();i.kind=v.at("kind").get<std::string>();i.hand=v.at("hand").get<std::string>();
        i.localID=static_cast<std::uint32_t>(Number(v.at("id"),0xFFFFFF));
        i.preferred={v.at("custom").get<bool>(),Number(v.at("scope"),UINT64_MAX),static_cast<std::uint16_t>(Number(v.at("uid"),UINT16_MAX)),{}};
        if(i.plugin.empty() || i.plugin.size()>260 || i.plugin.find('\0')!=std::string::npos || i.plugin.find_first_of("/\\:")!=std::string::npos || i.name.size()>512 || !i.localID)throw std::runtime_error("Invalid return item");
        if(i.kind=="ammo") {
            if(!i.hand.empty() || i.preferred.custom || !slots.insert("ammo").second)throw std::runtime_error("Invalid return ammunition");
        } else {
            if((i.kind!="weapon" && i.kind!="armor") || (i.hand!="right" && i.hand!="left") || (i.kind=="armor" && i.hand!="left") ||
                !WeaponInstanceBindings::Valid(i.preferred) || !slots.insert(i.hand).second)throw std::runtime_error("Invalid return hand identity");
        }
        result.weapons.items.push_back(std::move(i));
    }
    const auto& spells=value.at("spells");if(!spells.is_array() || spells.size()!=2)throw std::runtime_error("Invalid return spells");
    for(unsigned n=0;n<2;++n) {
        const auto old=static_cast<std::uint32_t>(Number(spells[n],UINT32_MAX));
        if(old) {const auto current=resolve(old);if(!current || !*current)throw std::runtime_error("Return spell unavailable");result.spells[n]=*current;}
        if(result.spells[n] && slots.contains(n?"left":"right"))throw std::runtime_error("Overlapping return spell");
    }
    return result;
}
inline std::string Encode(const State& state) {
    if(!state.active)throw std::runtime_error("Inactive return state");
    const auto bytes=nlohmann::json{{"original",EncodeHands(state.original)},{"expected",EncodeHands(state.expected)}}.dump();
    if(bytes.size()>maxBytes)throw std::runtime_error("Return state too large");return bytes;
}
template<class Resolve> State Decode(const std::string& bytes,Resolve resolve) {
    if(bytes.size()<2 || bytes.size()>maxBytes)throw std::runtime_error("Invalid return record size");
    const auto json=nlohmann::json::parse(bytes);State result;
    result.original=DecodeHands(json.at("original"),resolve);result.expected=DecodeHands(json.at("expected"),resolve);result.active=true;return result;
}
}
