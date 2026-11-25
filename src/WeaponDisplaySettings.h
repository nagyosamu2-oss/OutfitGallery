#pragma once
#include <filesystem>
#include <fstream>
#include <stdexcept>
namespace Gallery {
struct WeaponDisplaySettings {
    bool portrait{};
    int columns{4};
    bool operator==(const WeaponDisplaySettings&) const=default;
};
inline WeaponDisplaySettings ReadWeaponDisplaySettings(const std::filesystem::path& path) {
    std::ifstream input(path);int portrait{},columns{};
    if(input>>portrait>>columns && (portrait==0 || portrait==1) && columns>=2 && columns<=6)
        return {portrait!=0,columns};
    return {};
}
inline void WriteWeaponDisplaySettings(const WeaponDisplaySettings& value,const std::filesystem::path& path) {
    if(value.columns<2 || value.columns>6)throw std::runtime_error("Invalid weapon display columns");
    if(!path.parent_path().empty())std::filesystem::create_directories(path.parent_path());
    std::ofstream output(path);output.exceptions(std::ios::badbit|std::ios::failbit);
    output<<value.portrait<<' '<<value.columns<<'\n';output.close();
}
}
