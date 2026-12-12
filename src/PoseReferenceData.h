#pragma once
#include "PosePresetData.h"
#include <cstdint>
namespace Gallery::PosePresets {
enum class ReferenceStatus {MissingTable,IndexOutOfRange,InvalidPath,Unloaded,Original,Replacement};
struct Reference {
    std::string original,path,clip,project;
    std::uint32_t index{};
    ReferenceStatus status=ReferenceStatus::MissingTable;
    bool loaded{};
};
// The runtime binding index is diagnostic only. Never persist it: graph rebuilds
// and replacer initialization can assign different indices on the next load.
inline ReferenceStatus ClassifyReference(std::string_view original,std::string_view path,bool loaded) {
    if(!ValidPath(std::string(path)) || !path.ends_with(".hkx") || path.find('/')==std::string_view::npos)return ReferenceStatus::InvalidPath;
    if(!loaded)return ReferenceStatus::Unloaded;
    return original==path?ReferenceStatus::Original:ReferenceStatus::Replacement;
}
inline const char* ReferenceStatusText(ReferenceStatus status) {
    switch(status) {
    case ReferenceStatus::MissingTable:return "Runtime path table is unavailable.";
    case ReferenceStatus::IndexOutOfRange:return "Runtime animation index is outside the path table.";
    case ReferenceStatus::InvalidPath:return "Runtime reference is not a supported animation path.";
    case ReferenceStatus::Unloaded:return "Runtime path found; animation loading is not confirmed.";
    case ReferenceStatus::Original:return "Runtime reference matches the original path.";
    case ReferenceStatus::Replacement:return "Different runtime path found. Compare it with the replacer log.";
    }
    return "Runtime path table is unavailable.";
}
}
