#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>
namespace Gallery {
inline constexpr std::size_t ClothingNameResultLimit=500;
inline std::string ClothingSearchLower(std::string_view text) {
    std::string value(text);for(auto& c:value)if(c>='A' && c<='Z')c=static_cast<char>(c-'A'+'a');return value;
}
class ClothingNameQuery {
public:
    explicit ClothingNameQuery(std::string_view text) {
        std::string normalized(text);
        for(const auto separator:{std::string("、"),std::string("，")}) {
            std::size_t pos=0;while((pos=normalized.find(separator,pos))!=std::string::npos)normalized.replace(pos,separator.size(),",");
        }
        std::size_t start=0;
        while(start<=normalized.size()) {
            const auto end=normalized.find(',',start);auto part=normalized.substr(start,end==std::string::npos?std::string::npos:end-start);
            const auto first=part.find_first_not_of(" \t\r\n"),last=part.find_last_not_of(" \t\r\n");
            if(first!=std::string::npos)terms.push_back(ClothingSearchLower(part.substr(first,last-first+1)));
            if(end==std::string::npos)break;start=end+1;
        }
    }
    bool Empty()const{return terms.empty();}
    bool MatchesLower(std::string_view name)const {
        return Empty() || std::any_of(terms.begin(),terms.end(),[&](const auto& term){return name.find(term)!=std::string_view::npos;});
    }
    bool Matches(std::string_view name)const{return MatchesLower(ClothingSearchLower(name));}
private:std::vector<std::string> terms;
};
template<class Item>struct ClothingNameSearchEntry {Item item;std::string name;bool compatible{true};};
template<class Item>struct ClothingNameResults {std::vector<Item> items;std::size_t total{};};
template<class Item>ClothingNameResults<Item> FindClothingNames(const std::vector<ClothingNameSearchEntry<Item>>& index,const ClothingNameQuery& query,bool raceOnly=false) {
    ClothingNameResults<Item> result;if(query.Empty())return result;
    for(const auto& entry:index)if((!raceOnly || entry.compatible) && query.MatchesLower(entry.name)){++result.total;if(result.items.size()<ClothingNameResultLimit)result.items.push_back(entry.item);}
    return result;
}
class ClothingSearchDebounce {
public:
    bool Due(const std::string& query,bool active,std::uint64_t now) {
        if(query!=observed){observed=query;changedAt=now;sent=false;}
        if(query.empty())return active && !sent;
        return !sent && now>=changedAt && now-changedAt>=250;
    }
    void Sent(const std::string&){sent=true;}
private:std::string observed;std::uint64_t changedAt{};bool sent{};
};
}
