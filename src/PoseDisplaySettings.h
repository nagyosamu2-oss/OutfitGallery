#pragma once
#include "WeaponDisplaySettings.h"
namespace Gallery::PoseDisplay {
// Same display controls/format as the gallery, with independent storage.
using Settings=WeaponDisplaySettings;
inline const std::filesystem::path File="Data/SKSE/Plugins/OutfitGallery/PoseDisplay.txt";
inline Settings Read(const std::filesystem::path& file=File) {
    std::error_code error;
    if(!std::filesystem::exists(file,error) || error)return {false,3};
    return ReadWeaponDisplaySettings(file);
}
inline void Write(const Settings& settings,const std::filesystem::path& file=File) {
    WriteWeaponDisplaySettings(settings,file);
}
}
