#pragma once
#include <algorithm>
#include <cctype>
#include <optional>
#include <sstream>
#include <string>
#include <vector>
#include <nlohmann/json.hpp>
namespace Gallery::PosePresets {
// Gallery's own small bookmark format. Contains references, never animation data.
struct Entry {
    std::string name,event,path,source,photo;
    bool operator==(const Entry&) const = default;
};
inline constexpr std::size_t MaxPresets=128;
inline bool SamePose(const Entry& a,const Entry& b) {return a.event==b.event && a.path==b.path && a.source==b.source;}
inline bool ValidPhoto(const std::string& name) {
    constexpr std::string_view prefix="portrait-",suffix=".png";
    if(name.size()<=prefix.size()+suffix.size() || name.size()>64 || !name.starts_with(prefix) || !name.ends_with(suffix))return false;
    return std::all_of(name.begin()+prefix.size(),name.end()-suffix.size(),[](unsigned char c){return c>='0' && c<='9';});
}
enum class StopResult {Waiting,Stopped,Failed};
inline StopResult CheckStop(unsigned long long elapsed,bool stillPlaying) {
    if(elapsed>=350 && !stillPlaying)return StopResult::Stopped;
    return elapsed>=2500?StopResult::Failed:StopResult::Waiting;
}
inline std::string Normalize(std::string path) {
    for(auto& c:path) { if(c=='\\')c='/'; else c=static_cast<char>(std::tolower(static_cast<unsigned char>(c))); }
    constexpr std::string_view marker="animations/";
    if(const auto n=path.find(marker);n!=std::string::npos)path.erase(0,n+marker.size());
    return path;
}
inline bool ValidPath(const std::string& path) {
    if(path.empty() || path.size()>512 || path.front()=='/' || path.find_first_of(":\\")!=std::string::npos || std::any_of(path.begin(),path.end(),[](unsigned char c){return c<32;}))return false;
    std::istringstream parts(path);std::string part;
    while(std::getline(parts,part,'/'))if(part.empty() || part=="." || part=="..")return false;
    return true;
}
inline bool ValidEvent(const std::string& event) {
    return !event.empty() && event.size()<=128 && std::all_of(event.begin(),event.end(),[](unsigned char c){return std::isalnum(c) || c=='_' || c=='-';});
}
// Only FNIS basic entries. Objects, paired/furniture definitions and includes are
// intentionally outside this trial. No third-party parser implementation used.
inline std::optional<Entry> ParseBasic(std::string line,const std::string& folder,const std::string& source) {
    if(line.size()>2048)return {};
    std::istringstream input(line);std::string kind,event,file,tail;
    if(!(input>>kind) || kind!="b" || !(input>>event))return {};
    if(event.starts_with('-') && !(input>>event))return {};
    if(!(input>>file) || input>>tail || !ValidEvent(event))return {};
    auto path=Normalize(folder+"/"+file);
    if(!ValidPath(path) || !path.ends_with(".hkx"))return {};
    return Entry{event,event,path,source};
}
inline std::optional<Entry> Match(const std::vector<Entry>& catalog,const std::string& path) {
    const auto wanted=Normalize(path);std::optional<Entry> result;
    for(const auto& e:catalog)if(e.path==wanted) {
        if(result && result->event!=e.event)return {}; // never guess an ambiguous event
        result=e;
    }
    if(result)for(const auto& e:catalog)if(e.event==result->event && e.path!=result->path)return {};
    return result;
}
inline Entry RegistrationCandidate(const std::vector<Entry>& saved,const std::vector<Entry>& current) {
    if(current.empty())throw std::runtime_error("No supported pose is playing. Start a pose mod pose, then register it.");
    if(current.size()!=1)throw std::runtime_error("Several supported poses are active. Wait for the transition and try again.");
    if(saved.size()>=MaxPresets)throw std::runtime_error("Pose preset limit reached (128).");
    if(std::any_of(saved.begin(),saved.end(),[&](const auto& e){return SamePose(e,current.front());}))throw std::runtime_error("This pose is already registered.");
    return current.front();
}
inline std::vector<Entry> WithPhoto(const std::vector<Entry>& saved,const Entry& target,const std::string& photo,bool registration) {
    if(!ValidPhoto(photo))throw std::runtime_error("Invalid pose photo reference");
    auto next=saved;auto found=std::find_if(next.begin(),next.end(),[&](const auto& e){return SamePose(e,target);});
    if(registration) {
        if(found!=next.end())throw std::runtime_error("This pose is already registered.");
        if(next.size()>=MaxPresets)throw std::runtime_error("Pose preset limit reached (128).");
        auto added=target;added.photo=photo;next.push_back(std::move(added));
    }else {
        if(found==next.end())throw std::runtime_error("Pose photo request expired.");
        found->photo=photo;
    }
    return next;
}
inline bool PoseDeleteHit(float localX,float localY,float width,float side) {
    return side>0 && width>0 && localX>=std::max(0.f,width-side) && localX<width && localY>=0 && localY<side;
}
inline nlohmann::json Encode(const std::vector<Entry>& entries) {
    nlohmann::json rows=nlohmann::json::array();
    for(const auto& e:entries) {
        nlohmann::json row={{"name",e.name},{"event",e.event},{"path",e.path},{"source",e.source}};
        if(!e.photo.empty())row["photo"]=e.photo;
        rows.push_back(std::move(row));
    }
    return {{"schema",1},{"poses",rows}};
}
inline std::vector<Entry> Decode(const nlohmann::json& data) {
    if(data.at("schema")!=1 || !data.at("poses").is_array() || data.at("poses").size()>MaxPresets)throw std::runtime_error("Invalid pose preset file");
    std::vector<Entry> result;
    for(const auto& row:data.at("poses")) {
        Entry e{row.at("name").get<std::string>(),row.at("event").get<std::string>(),row.at("path").get<std::string>(),row.at("source").get<std::string>()};
        e.photo=row.value("photo",std::string{});
        if(!e.photo.empty() && !ValidPhoto(e.photo))throw std::runtime_error("Invalid pose photo reference");
        if(e.name.empty() || e.name.size()>160 || e.name.find('\0')!=std::string::npos || !ValidEvent(e.event) || e.path!=Normalize(e.path) || !ValidPath(e.path) || !e.path.ends_with(".hkx") || !ValidPath(e.source))throw std::runtime_error("Invalid pose preset entry");
        result.push_back(std::move(e));
    }
    return result;
}
}
