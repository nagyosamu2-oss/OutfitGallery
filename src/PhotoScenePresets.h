#pragma once
#include "PhotoBackdrop.h"
#include <nlohmann/json.hpp>
#include <filesystem>
#include <fstream>
#include <string>
#include <type_traits>
#include <Windows.h>
namespace Gallery::ScenePresets {
using PhotoBackdrop::Settings;using PhotoBackdrop::LightSettings;
inline bool ValidName(const std::string& name){return name.size()<=120 && std::none_of(name.begin(),name.end(),[](unsigned char c){return c<32;});}
inline float Number(const nlohmann::json& row,const char* key,float lo,float hi){
 const auto& value=row.at(key);if(!value.is_number())throw std::runtime_error("Invalid scene preset number");
 const float number=value.get<float>();if(!std::isfinite(number) || number<lo || number>hi)throw std::runtime_error("Scene preset number outside range");return number;
}
inline unsigned Enum(const nlohmann::json& row,const char* key,unsigned max){
 const auto& value=row.at(key);if(!value.is_number_integer())throw std::runtime_error("Invalid scene preset colour");auto number=value.get<double>();
 if(number<0 || number>static_cast<double>(max))throw std::runtime_error("Invalid scene preset colour");return static_cast<unsigned>(number);
}
inline std::array<float,3> ReadPresetRgb(const nlohmann::json& row,const char* key){
 const auto& value=row.at(key);if(!value.is_array() || value.size()!=3)throw std::runtime_error("Invalid scene preset RGB");
 std::array<float,3> result{};for(unsigned i=0;i<3;++i){if(!value[i].is_number())throw std::runtime_error("Invalid scene preset RGB");result[i]=value[i].get<float>();if(!std::isfinite(result[i]) || result[i]<0 || result[i]>1)throw std::runtime_error("Invalid scene preset RGB");}return result;
}
template<class T>struct Codec;
template<>struct Codec<LightSettings>{
 static nlohmann::json Encode(const LightSettings& s){return {{"strength",s.strength},{"range",s.range},{"horizontal",s.horizontal},{"height",s.height},{"colour",static_cast<unsigned>(s.colour)},{"rgb",s.customTint}};}
 static LightSettings Decode(const nlohmann::json& row){LightSettings s;s.strength=Number(row,"strength",0,PhotoBackdrop::MaxLightStrength);s.range=Number(row,"range",.45f,3);s.horizontal=Number(row,"horizontal",-2,2);s.height=Number(row,"height",0,3);s.colour=static_cast<PhotoBackdrop::LightColour>(Enum(row,"colour",3));s.customTint=ReadPresetRgb(row,"rgb");return s;}
};
template<>struct Codec<Settings>{
 static nlohmann::json Encode(const Settings& s){return {{"size",s.size},{"depth",s.depth},{"horizontal",s.horizontal},{"height",s.height},{"colour",static_cast<unsigned>(s.colour)},{"rgb",s.customColour},{"floor",s.floor}};}
 static Settings Decode(const nlohmann::json& row){Settings s;s.size=Number(row,"size",.5f,2);s.depth=Number(row,"depth",.5f,4);s.horizontal=Number(row,"horizontal",-2,2);s.height=Number(row,"height",-1,1);s.colour=static_cast<PhotoBackdrop::Colour>(Enum(row,"colour",5));s.customColour=ReadPresetRgb(row,"rgb");s.floor=row.at("floor").get<bool>();return s;}
};
// Missing light means a legacy backdrop-only slot; retain its current light on recall.
struct BackdropSettings {Settings backdrop;std::optional<LightSettings> light;bool operator==(const BackdropSettings&)const=default;};
template<>struct Codec<BackdropSettings>{
 static nlohmann::json Encode(const BackdropSettings& s){auto row=Codec<Settings>::Encode(s.backdrop);if(s.light)row["light"]=Codec<LightSettings>::Encode(*s.light);return row;}
 static BackdropSettings Decode(const nlohmann::json& row){BackdropSettings s;s.backdrop=Codec<Settings>::Decode(row);if(row.contains("light"))s.light=Codec<LightSettings>::Decode(row.at("light"));return s;}
};
inline BackdropSettings CaptureBackdrop(const Settings& current){return {Codec<Settings>::Decode(Codec<Settings>::Encode(current)),Codec<LightSettings>::Decode(Codec<LightSettings>::Encode(current.light))};}
inline void Apply(LightSettings& current,const LightSettings& saved){current=saved;current.enabled=true;}
inline void Apply(Settings& current,const Settings& saved){const auto light=current.light;current=saved;current.enabled=true;current.light=light;}
inline void Apply(BackdropSettings& current,const BackdropSettings& saved){current=saved;}
inline void Apply(Settings& current,const BackdropSettings& saved){const auto light=current.light;current=saved.backdrop;current.enabled=true;current.light=light;if(saved.light)Apply(current.light,*saved.light);}
template<class T>bool Matches(const T& saved,const T& current){return Codec<T>::Encode(saved)==Codec<T>::Encode(current);}
inline bool Matches(const BackdropSettings& saved,const BackdropSettings& current){return Matches(saved.backdrop,current.backdrop) && (!saved.light || (current.light && Matches(*saved.light,*current.light)));}
template<class T>struct Slot{std::string name;std::optional<T> settings;bool operator==(const Slot&)const=default;};
template<class T,std::size_t N>struct Bank{std::array<Slot<T>,N> slots;bool operator==(const Bank&)const=default;};
using LightBank=Bank<LightSettings,6>;using BackdropBank=Bank<BackdropSettings,9>;
inline LightBank DefaultLights(){LightBank bank;for(unsigned i=0;i<2;++i){LightSettings s;PhotoBackdrop::ApplyLightPreset(s,i+1);bank.slots[i].settings=s;bank.slots[i].name=i?"Light the centre":"Light from below";}return bank;}
template<class T,std::size_t N>nlohmann::json Encode(const Bank<T,N>& bank){
 auto rows=nlohmann::json::array();for(const auto& slot:bank.slots){if(!ValidName(slot.name))throw std::runtime_error("Invalid scene preset name");rows.push_back({{"name",slot.name},{"settings",slot.settings?Codec<T>::Encode(*slot.settings):nlohmann::json(nullptr)}});}return {{"schema",std::is_same_v<T,BackdropSettings>?2:1},{"slots",rows}};
}
template<class T,std::size_t N>Bank<T,N> Decode(const nlohmann::json& json){
 const auto& rows=json.at("slots");bool valid=json.at("schema")==1 && rows.is_array() && rows.size()==N;
 if constexpr(std::is_same_v<T,BackdropSettings> && N==9)valid=rows.is_array() && ((json.at("schema")==1 && rows.size()==7) || (json.at("schema")==2 && rows.size()==9));
 if(!valid)throw std::runtime_error("Invalid scene preset file");
 Bank<T,N> bank;for(std::size_t i=0;i<rows.size();++i){auto& slot=bank.slots[i];const auto& row=rows[i];slot.name=row.at("name").get<std::string>();if(!ValidName(slot.name))throw std::runtime_error("Invalid scene preset name");if(!row.at("settings").is_null())slot.settings=Codec<T>::Decode(row.at("settings"));}return bank;
}
template<class T,std::size_t N>Bank<T,N> Read(const std::filesystem::path& file,Bank<T,N> fallback={}){
 if(!std::filesystem::exists(file))return fallback;if(std::filesystem::file_size(file)>128*1024)throw std::runtime_error("Scene preset file too large");
 std::ifstream input(file);nlohmann::json json;input>>json;return Decode<T,N>(json);
}
template<class T,std::size_t N>void Write(const std::filesystem::path& file,const Bank<T,N>& bank){
 const auto json=Encode(bank);Decode<T,N>(json);
 if(!file.parent_path().empty())std::filesystem::create_directories(file.parent_path());auto temp=file;temp+=".tmp";
 {std::ofstream output(temp,std::ios::binary|std::ios::trunc);output<<json.dump(2)<<'\n';output.flush();if(!output)throw std::runtime_error("Could not write scene presets.");}
 if(!MoveFileExW(temp.c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))throw std::runtime_error("Could not replace scene presets.");
}
inline const std::filesystem::path LightFile="Data/SKSE/Plugins/OutfitGallery/BackdropLightPresets.json",BackdropFile="Data/SKSE/Plugins/OutfitGallery/BackdropPresets.json";
}
