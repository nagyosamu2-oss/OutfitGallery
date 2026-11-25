#pragma once
#include "PreferredItem.h"
#include <map>
#include <tuple>
#include <optional>
#include <stdexcept>
#include <nlohmann/json.hpp>
namespace Gallery {
// Learned identities belong to the current save, never to global preset files.
class WeaponInstanceBindings {
public:
    using Key=std::tuple<std::uint32_t,std::uint64_t,std::uint16_t>;
    static constexpr std::size_t limit=4096,maxBytes=512*1024;
    static bool Valid(const PreferredItem& item){return item.custom && item.scope && item.id;}
    static bool ValidForm(std::uint32_t form){return form && (form>>24)!=0xFF;}
    bool Remember(std::uint32_t form,const PreferredItem& saved,const PreferredItem& actual) {
        if(!ValidForm(form) || !Valid(saved) || !Valid(actual))return false;
        if(saved.scope==actual.scope && saved.id==actual.id)return true;
        const Key key{form,saved.scope,saved.id};
        if(!entries.contains(key) && entries.size()>=limit)return false;
        entries[key]={true,actual.scope,actual.id,{}};return true;
    }
    std::optional<PreferredItem> Find(std::uint32_t form,const PreferredItem& saved,bool savedSet=true) const {
        if(!savedSet || !Valid(saved))return {};
        const auto it=entries.find({form,saved.scope,saved.id});
        return it==entries.end()?std::optional<PreferredItem>{}:it->second;
    }
    bool Empty() const{return entries.empty();}
    std::size_t Size() const{return entries.size();}
    std::string Encode() const {
        auto array=nlohmann::json::array();
        for(const auto& [key,actual]:entries)array.push_back({std::get<0>(key),std::get<1>(key),std::get<2>(key),actual.scope,actual.id});
        const auto bytes=array.dump();
        if(bytes.size()>maxBytes)throw std::runtime_error("Weapon bindings exceed size limit");
        return bytes;
    }
    template<class Resolve> static WeaponInstanceBindings Decode(const std::string& bytes,Resolve resolve) {
        if(bytes.size()>maxBytes)throw std::runtime_error("Weapon bindings exceed size limit");
        const auto array=nlohmann::json::parse(bytes);
        if(!array.is_array() || array.size()>limit)throw std::runtime_error("Invalid weapon bindings");
        WeaponInstanceBindings result;
        for(const auto& row:array) {
            if(!row.is_array() || row.size()!=5)throw std::runtime_error("Invalid weapon binding row");
            for(const auto& field:row)if(!field.is_number_unsigned())throw std::runtime_error("Invalid weapon binding field");
            const auto form=row[0].get<std::uint64_t>(),sourceScope=row[1].get<std::uint64_t>(),sourceID=row[2].get<std::uint64_t>();
            const auto actualScope=row[3].get<std::uint64_t>(),actualID=row[4].get<std::uint64_t>();
            if(!form || form>0xFFFFFFFFull || !ValidForm(static_cast<std::uint32_t>(form)) || !sourceScope || !sourceID || sourceID>65535 || !actualScope || !actualID || actualID>65535)
                throw std::runtime_error("Invalid weapon binding identity");
            const auto current=resolve(static_cast<std::uint32_t>(form));if(!current)continue;
            if(!ValidForm(*current))throw std::runtime_error("Invalid resolved weapon binding form");
            const Key key{*current,sourceScope,static_cast<std::uint16_t>(sourceID)};
            if(!result.entries.emplace(key,PreferredItem{true,actualScope,static_cast<std::uint16_t>(actualID),{}}).second)
                throw std::runtime_error("Duplicate weapon binding identity");
        }
        return result;
    }
private:
    std::map<Key,PreferredItem> entries;
};
}
