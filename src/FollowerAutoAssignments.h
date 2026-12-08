#pragma once
#include "FollowerAutoState.h"
#include <fstream>
#include <functional>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
namespace Gallery::FollowerAssignments {
struct Form {std::string plugin;std::uint32_t localID{};};
struct Identity {Form reference,base;};
struct Profile {Identity actor;std::string name;AutoOutfitSettings settings;bool appearanceOnly{};};
inline std::string Lower(std::string value) {
    for(auto& c:value)if(c>='A' && c<='Z')c=static_cast<char>(c-'A'+'a');
    return value;
}
inline bool ValidForm(const Form& form) {
    if(!form.localID || form.localID>0xFFFFFF || form.plugin.empty() || form.plugin.size()>240 ||
       form.plugin.find_first_of("/\\:\0",0,4)!=std::string::npos)return false;
    const auto ext=Lower(std::filesystem::path(form.plugin).extension().string());
    return ext==".esp" || ext==".esm" || ext==".esl";
}
inline bool Valid(const Identity& id) {
    return ValidForm(id.reference) && ValidForm(id.base) &&
        !(Lower(id.reference.plugin)=="skyrim.esm" && id.reference.localID==0x14);
}
inline std::string Key(const Form& form){return Lower(form.plugin)+":"+std::to_string(form.localID);}
inline bool Same(const Identity& a,const Identity& b) {
    return Valid(a) && Valid(b) && Key(a.reference)==Key(b.reference) && Key(a.base)==Key(b.base);
}
using Profiles=std::map<std::string,Profile>;
constexpr std::size_t Limit=256,MaxBytes=4*1024*1024;
inline std::string DisplayName(const std::string& name) {
    auto safe=nlohmann::json::parse(nlohmann::json(name).dump(-1,' ',false,nlohmann::json::error_handler_t::replace)).get<std::string>();
    if(safe.size()>256) {
        std::size_t end=256;while(end && (static_cast<unsigned char>(safe[end])&0xC0)==0x80)--end;
        safe.resize(end);
    }
    return safe;
}
inline nlohmann::json FormJson(const Form& f){return {{"plugin",f.plugin},{"localID",f.localID}};}
inline Form ParseForm(const nlohmann::json& j) {
    if(!j.at("plugin").is_string() || !j.at("localID").is_number_integer() || j.at("localID")<1 || j.at("localID")>0xFFFFFF)
        throw std::runtime_error("Invalid shared follower identity");
    Form f{j.at("plugin").get<std::string>(),j.at("localID").get<std::uint32_t>()};
    if(!ValidForm(f))throw std::runtime_error("Invalid shared follower identity");return f;
}
inline std::string Encode(const Profiles& profiles) {
    if(profiles.size()>Limit)throw std::runtime_error("Too many shared followers");
    auto records=nlohmann::json::array();
    for(const auto& [key,p]:profiles) {
        if(!Valid(p.actor) || key!=Key(p.actor.reference) || p.name.size()>256)throw std::runtime_error("Invalid shared follower profile");
        records.push_back({{"reference",FormJson(p.actor.reference)},{"base",FormJson(p.actor.base)},
            {"name",p.name},{"appearanceOnly",p.appearanceOnly},{"settings",nlohmann::json::parse(FollowerAuto::Encode(p.settings))}});
    }
    return nlohmann::json{{"schema",1},{"followers",records}}.dump(2,' ',false,nlohmann::json::error_handler_t::replace);
}
inline Profiles Decode(const std::string& bytes) {
    if(bytes.size()>MaxBytes)throw std::runtime_error("Shared follower file too large");
    const auto j=nlohmann::json::parse(bytes);
    if(j.at("schema")!=1 || !j.at("followers").is_array() || j.at("followers").size()>Limit)
        throw std::runtime_error("Invalid shared follower file");
    Profiles result;
    for(const auto& entry:j.at("followers")) {
        if(!entry.at("name").is_string() || !entry.at("appearanceOnly").is_boolean())throw std::runtime_error("Invalid shared follower profile");
        Profile p{{ParseForm(entry.at("reference")),ParseForm(entry.at("base"))},entry.at("name").get<std::string>(),
            FollowerAuto::Decode(entry.at("settings").dump()),entry.at("appearanceOnly").get<bool>()};
        if(!Valid(p.actor) || p.name.size()>256 || !result.emplace(Key(p.actor.reference),p).second)
            throw std::runtime_error("Duplicate or invalid shared follower");
    }
    return result;
}
inline Profiles Read(const std::filesystem::path& file) {
    if(!std::filesystem::exists(file))return {};
    if(std::filesystem::file_size(file)>MaxBytes)throw std::runtime_error("Shared follower file too large");
    std::ifstream in(file,std::ios::binary);in.exceptions(std::ios::badbit);
    if(!in)throw std::runtime_error("Cannot read shared follower file");
    return Decode(std::string(std::istreambuf_iterator<char>(in),{}));
}
using Replace=std::function<bool(const std::filesystem::path&,const std::filesystem::path&)>;
inline void Write(const std::filesystem::path& file,const Profiles& profiles,Replace replace={}) {
    const auto bytes=Encode(profiles);if(bytes.size()>MaxBytes)throw std::runtime_error("Shared follower file too large");
    if(!file.parent_path().empty())std::filesystem::create_directories(file.parent_path());
    auto tmp=file;tmp+=L".tmp";
    {std::ofstream out(tmp,std::ios::binary|std::ios::trunc);out.exceptions(std::ios::badbit|std::ios::failbit);out<<bytes;out.close();}
    const bool ok=replace?replace(tmp,file):MoveFileExW(tmp.c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0;
    if(!ok)throw std::runtime_error("Cannot replace shared follower file");
}
// Co-save entries and explicit removals always win over shared defaults.
inline bool CanRestore(bool registered,bool removed,std::size_t count) {
    return !registered && !removed && count<FollowerAuto::StorageLimit;
}
}
