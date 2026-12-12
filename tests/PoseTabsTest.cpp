#include "PoseTabs.h"
#include <cassert>
int main(){
    using namespace Gallery;using namespace PoseTabs;
    PosePresets::Entry a{"Pose A","poseA","poses/a.hkx","poses/FNIS_list.txt","portrait-1.png"},b{"Pose B","poseB","poses/b.hkx","poses/FNIS_list.txt"};
    Data data;assert(Visible(data,a,"1") && !Visible(data,a,"2"));
    Move(data,a,"2");assert(Visible(data,a,"2") && !Visible(data,a,"1"));
    Rename(data,"2","撮影用");assert(Visible(data,a,"2"));
    Move(data,a,"#trash");assert(Visible(data,a,"#trash") && !Visible(data,a,"2") && Get(data,a).tab=="2");
    Move(data,a,Get(data,a).tab);assert(Visible(data,a,"2") && !Visible(data,a,"#trash"));
    auto key=Key(a);a.name="renamed";a.photo="portrait-2.png";assert(Key(a)==key && Visible(data,a,"2"));
    auto id=Add(data,"武器なし");Move(data,b,id);assert(Visible(data,b,id) && !Visible(data,a,id));
    assert(Decode(Encode(data))==data);
    const auto file=std::filesystem::path("pose-tabs-test-output/PoseTabs.json");Write(data,file);assert(Read(file)==data);
    auto before=data;try{Move(data,a,"missing");assert(false);}catch(const std::exception&){}assert(before==data);
    try{Rename(data,"2","\n");assert(false);}catch(const std::exception&){}assert(before==data);
    auto bad=Encode(data);bad["tabs"].push_back(bad["tabs"][0]);try{Decode(bad);assert(false);}catch(const std::exception&){}
    bad=Encode(data);bad["labels"][key]["tab"]="missing";try{Decode(bad);assert(false);}catch(const std::exception&){}
    while(data.tabs.size()<12)Add(data,"extra");try{Add(data,"too many");assert(false);}catch(const std::exception&){}
    std::ifstream input(file);nlohmann::json json;input>>json;assert(Decode(json)==before);
    input.close();
    Data arranged;PosePresets::Entry c{"C","poseC","poses/c.hkx","poses/FNIS_list.txt"},d{"D","poseD","poses/d.hkx","poses/FNIS_list.txt"};
    std::vector<PosePresets::Entry> saved{a,b,c,d};Move(arranged,b,"2");
    assert((Ordered(arranged,saved,"1")==std::vector<std::size_t>{0,2,3}));
    assert(Reorder(arranged,saved,"1",Key(d),Key(a),false));
    assert((Ordered(arranged,saved,"1")==std::vector<std::size_t>{3,0,2}));
    assert((Ordered(arranged,saved,"2")==std::vector<std::size_t>{1}));
    assert(Reorder(arranged,saved,"1",Key(a),Key(c),true));
    assert((Ordered(arranged,saved,"1")==std::vector<std::size_t>{3,2,0}));
    auto unchanged=arranged;assert(!Reorder(arranged,saved,"1",Key(b),Key(a),false));assert(arranged==unchanged);
    assert(!Reorder(arranged,saved,"1",Key(a),Key(a),false));
    auto legacy=Encode(unchanged);legacy.erase("order");auto decoded=Decode(legacy);assert((Ordered(decoded,saved,"1")==std::vector<std::size_t>{0,2,3}));
    Write(arranged,file);assert(Read(file)==arranged);Move(arranged,c,"#trash");Move(arranged,c,"1");assert((Ordered(arranged,saved,"1")==std::vector<std::size_t>{3,2,0}));
    saved.erase(saved.begin()+2);NormalizeOrder(arranged,saved);assert(std::find(arranged.order.begin(),arranged.order.end(),Key(c))==arranged.order.end());
    auto invalidOrder=Encode(arranged);invalidOrder["order"].push_back(invalidOrder["order"][0]);try{Decode(invalidOrder);assert(false);}catch(const std::exception&){}
}
