#pragma once
#include "RandomTryOnNames.h"
#include <cstdint>
#include <map>
#include <random>
#include <utility>

namespace Gallery::RandomTryOn {
// Mix mode only. The default name parser/color and number ranking are untouched.
inline std::string MixNameWords(std::string_view raw,bool dropVariantNumber) {
    using namespace std::literals;
    static constexpr std::array colors{
        "black"sv,"blue"sv,"red"sv,"white"sv,"green"sv,"brown"sv,"gray"sv,"grey"sv,
        "purple"sv,"pink"sv,"yellow"sv,"orange"sv,"gold"sv,"silver"sv,"beige"sv,
        "navy"sv,"plum"sv,"golden"sv,"ebony"sv,"steel"sv
    };
    const auto normalized=LowerAscii(SeparateOutfitWords(raw));
    const auto word=[](unsigned char ch) {
        return ch>=128 || (ch>='a' && ch<='z') || (ch>='0' && ch<='9');
    };
    const auto decimal=[](std::string_view text) {
        return !text.empty() && std::all_of(text.begin(),text.end(),[](char ch){return ch>='0' && ch<='9';});
    };
    const auto parsed=ParseOutfitName(raw);
    const bool numbered=dropVariantNumber && decimal(parsed.number);
    std::vector<std::string_view> words;
    for(std::size_t i=0;i<normalized.size();) {
        if(!word(normalized[i])){++i;continue;}
        const auto start=i++;
        while(i<normalized.size() && word(normalized[i]))++i;
        words.emplace_back(normalized.data()+start,i-start);
    }
    const auto color=[&](std::string_view token){return std::find(colors.begin(),colors.end(),token)!=colors.end();};
    std::string stem;
    for(std::size_t i=0;i<words.size();++i) {
        const auto token=words[i];
        if(color(token) || ((token=="dark" || token=="pale") && i+1<words.size() && color(words[i+1])))continue;
        if(numbered && i+1==words.size() && decimal(token))continue;
        if(!stem.empty())stem+=' ';
        stem+=token;
    }
    return stem;
}
inline OutfitName MixedOutfitName(const OutfitName& original) {
    auto result=original;
    result.family=MixNameWords(original.family,false);
    if(!result.number.empty() && std::all_of(result.number.begin(),result.number.end(),[](char ch){return ch>='0' && ch<='9';}))
        result.number.clear();
    return result;
}
// Authored-set substitutions keep part spelling, damage and named model words,
// while color/material palette words and trailing numeric variants may differ.
inline std::string ColorVariantStem(std::string_view raw) {
    if(MixedOutfitName(ParseOutfitName(raw)).family.empty())return {};
    return MixNameWords(raw,true);
}

// Part owns item.name, slots and torso. Call only with the selected plugin's
// existing validated pool; no game records are scanned or modified here.
template<class Part,class RNG>
void MixColorVariantParts(std::vector<const Part*>& selected,
                          const std::vector<const Part*>& candidates,RNG& rng,bool enabled) {
    if(!enabled)return; // preserve OFF choices and RNG sequence exactly
    using Key=std::pair<std::string,std::uint32_t>;
    std::map<Key,std::vector<const Part*>> groups;
    for(const auto* part:candidates) {
        if(!part || part->torso || !part->slots)continue;
        auto stem=ColorVariantStem(part->item.name);
        if(stem.empty())continue;
        auto& group=groups[{std::move(stem),part->slots}];
        if(std::find(group.begin(),group.end(),part)==group.end())group.push_back(part);
    }
    for(auto& part:selected) {
        if(!part || part->torso)continue;
        const auto found=groups.find({ColorVariantStem(part->item.name),part->slots});
        if(found==groups.end() || found->second.size()<2)continue;
        const auto& group=found->second;
        part=group[std::uniform_int_distribution<std::size_t>(0,group.size()-1)(rng)];
    }
}
}
