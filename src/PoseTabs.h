#pragma once
#include "PosePresetData.h"
#include <map>
#include <set>
#include <filesystem>
#include <fstream>
#include <Windows.h>
namespace Gallery::PoseTabs {
struct Tab {std::string id,name;bool operator==(const Tab&)const=default;};
struct Label {std::string tab="1";bool deleted{};bool operator==(const Label&)const=default;};
struct Data {
    std::vector<Tab> tabs{{"1","Tab 1"},{"2","Tab 2"}};
    std::map<std::string,Label> labels;
    std::vector<std::string> order;
    bool operator==(const Data&)const=default;
};
inline const std::filesystem::path File="Data/SKSE/Plugins/OutfitGallery/PoseTabs.json";
inline std::string Key(const PosePresets::Entry& e){return nlohmann::json::array({e.event,e.path,e.source}).dump();}
inline bool Has(const Data& data,const std::string& id){return std::any_of(data.tabs.begin(),data.tabs.end(),[&](const auto& t){return t.id==id;});}
inline Label Get(const Data& data,const PosePresets::Entry& e){auto it=data.labels.find(Key(e));return it==data.labels.end()?Label{}:it->second;}
inline bool Visible(const Data& data,const PosePresets::Entry& e,const std::string& tab){auto label=Get(data,e);return tab=="#trash"?label.deleted:!label.deleted && label.tab==tab;}
inline void Move(Data& data,const PosePresets::Entry& e,const std::string& tab){
    if(tab!="#trash" && !Has(data,tab))throw std::runtime_error("Invalid pose tab");
    auto& label=data.labels[Key(e)];if(tab=="#trash")label.deleted=true;else {label.deleted=false;label.tab=tab;}
}
inline std::vector<std::size_t> OrderedAll(const Data& data,const std::vector<PosePresets::Entry>& saved){
    std::map<std::string,std::size_t> index;for(std::size_t i=0;i<saved.size();++i)index.emplace(Key(saved[i]),i);
    std::vector<std::size_t> result;std::set<std::size_t> seen;
    for(const auto& key:data.order)if(auto found=index.find(key);found!=index.end() && seen.insert(found->second).second)result.push_back(found->second);
    for(std::size_t i=0;i<saved.size();++i)if(seen.insert(i).second)result.push_back(i);
    return result;
}
inline std::vector<std::size_t> Ordered(const Data& data,const std::vector<PosePresets::Entry>& saved,const std::string& tab){
    auto result=OrderedAll(data,saved);std::erase_if(result,[&](auto i){return !Visible(data,saved[i],tab);});return result;
}
inline void NormalizeOrder(Data& data,const std::vector<PosePresets::Entry>& saved){
    auto ordered=OrderedAll(data,saved);data.order.clear();std::set<std::string> seen;
    for(auto i:ordered){auto key=Key(saved[i]);if(seen.insert(key).second)data.order.push_back(std::move(key));}
}
inline bool Reorder(Data& data,const std::vector<PosePresets::Entry>& saved,const std::string& tab,const std::string& source,const std::string& target,bool after){
    if(source==target)return false;
    const auto visible=Ordered(data,saved,tab);std::vector<std::string> keys;
    for(auto i:visible)keys.push_back(Key(saved[i]));
    if(std::count(keys.begin(),keys.end(),source)!=1 || std::count(keys.begin(),keys.end(),target)!=1)return false;
    auto before=keys;std::erase(keys,source);auto where=std::find(keys.begin(),keys.end(),target);keys.insert(where+(after?1:0),source);if(keys==before)return false;
    const auto all=OrderedAll(data,saved);std::vector<std::string> order;std::size_t n=0;
    for(auto i:all)order.push_back(Visible(data,saved[i],tab)?keys[n++]:Key(saved[i]));
    data.order=std::move(order);return true;
}
inline bool ValidName(const std::string& name){return !name.empty() && name.size()<=96 && std::none_of(name.begin(),name.end(),[](unsigned char c){return c<32;});}
inline std::string Add(Data& data,const std::string& name){
    if(data.tabs.size()>=12 || !ValidName(name))throw std::runtime_error("Invalid pose tab name or tab limit");
    unsigned n=1;while(Has(data,std::to_string(n)))++n;auto id=std::to_string(n);data.tabs.push_back({id,name});return id;
}
inline void Rename(Data& data,const std::string& id,const std::string& name){
    if(!Has(data,id) || !ValidName(name))throw std::runtime_error("Invalid pose tab name");
    for(auto& tab:data.tabs)if(tab.id==id)tab.name=name;
}
inline nlohmann::json Encode(const Data& data){
    auto tabs=nlohmann::json::array();for(const auto& t:data.tabs)tabs.push_back({{"id",t.id},{"name",t.name}});
    auto labels=nlohmann::json::object();for(const auto& [key,label]:data.labels)labels[key]={{"tab",label.tab},{"deleted",label.deleted}};
    return {{"schema",1},{"tabs",tabs},{"labels",labels},{"order",data.order}};
}
inline Data Decode(const nlohmann::json& value){
    if(value.at("schema")!=1 || !value.at("tabs").is_array() || value.at("tabs").empty() || value.at("tabs").size()>12 || !value.at("labels").is_object() || value.at("labels").size()>512)throw std::runtime_error("Invalid pose tabs file");
    Data data;data.tabs.clear();std::set<std::string> ids;
    for(const auto& row:value.at("tabs")){
        auto id=row.at("id").get<std::string>(),name=row.at("name").get<std::string>();
        if(id.empty() || id.size()>8 || !std::all_of(id.begin(),id.end(),[](unsigned char c){return c>='0' && c<='9';}) || !ids.insert(id).second || !ValidName(name))throw std::runtime_error("Invalid pose tab");
        data.tabs.push_back({id,name});
    }
    if(!Has(data,"1"))throw std::runtime_error("Missing default pose tab");
    for(const auto& [key,row]:value.at("labels").items()){
        auto identity=nlohmann::json::parse(key);if(!identity.is_array() || identity.size()!=3 || key.size()>1200)throw std::runtime_error("Invalid pose identity");
        for(const auto& part:identity)if(!part.is_string())throw std::runtime_error("Invalid pose identity");
        Label label{row.at("tab").get<std::string>(),row.at("deleted").get<bool>()};if(!Has(data,label.tab))throw std::runtime_error("Invalid pose tab reference");data.labels[key]=label;
    }
    if(value.contains("order")){
        const auto& order=value.at("order");if(!order.is_array() || order.size()>512)throw std::runtime_error("Invalid pose order");std::set<std::string> seen;
        for(const auto& item:order){const auto key=item.get<std::string>();if(key.size()>1200 || !seen.insert(key).second)throw std::runtime_error("Invalid pose order");const auto identity=nlohmann::json::parse(key);if(!identity.is_array() || identity.size()!=3)throw std::runtime_error("Invalid pose order");for(const auto& part:identity)if(!part.is_string())throw std::runtime_error("Invalid pose order");data.order.push_back(key);}
    }return data;
}
inline Data Read(const std::filesystem::path& file=File){
    if(!std::filesystem::exists(file))return {};
    if(std::filesystem::file_size(file)>1024*1024)throw std::runtime_error("Pose tabs file too large");
    std::ifstream input(file);nlohmann::json value;input>>value;return Decode(value);
}
inline void Write(const Data& data,const std::filesystem::path& file=File){
    auto value=Encode(data);Decode(value);const auto text=value.dump(2)+'\n';if(text.size()>1024*1024)throw std::runtime_error("Pose tabs file too large");
    if(!file.parent_path().empty())std::filesystem::create_directories(file.parent_path());auto temp=file;temp+=".tmp";
    {std::ofstream output(temp,std::ios::binary|std::ios::trunc);output<<text;output.flush();if(!output)throw std::runtime_error("Could not write pose tabs.");}
    if(!MoveFileExW(temp.c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))throw std::runtime_error("Could not replace pose tabs.");
}
}
