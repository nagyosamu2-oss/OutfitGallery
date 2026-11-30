#pragma once
#include "Presets.h"
namespace Gallery {
struct MagicSkipReport {
    std::vector<std::string> names;
    void Add(const Item& item) {
        const auto name=item.name.empty()?item.plugin+":"+std::to_string(item.localID):item.name;
        if(std::find(names.begin(),names.end(),name)==names.end())names.push_back(name);
    }
    std::string Message() const {
        if(names.empty())return {};
        std::string result="Skipped unavailable magic: ";bool first=true;
        for(const auto& name:names){if(!first)result+=" / ";result+=name;first=false;}
        return result;
    }
};
struct AvailableMagic {Preset preset;MagicSkipReport skipped;};
template<class HandAvailable,class VoiceAvailable>
AvailableMagic FilterAvailableMagic(const Preset& source,HandAvailable handAvailable,VoiceAvailable voiceAvailable) {
    AvailableMagic result{source,{}};
    std::erase_if(result.preset.items,[&](const Item& item){
        if(item.kind!="spell" || handAvailable(item))return false;
        result.skipped.Add(item);return true;
    });
    if(source.shout && !voiceAvailable(source)){result.skipped.Add(*source.shout);result.preset.shout.reset();}
    return result;
}
inline bool AllowMagicSelectionToggle(const MagicSkipReport& report){return report.names.empty();}
}
