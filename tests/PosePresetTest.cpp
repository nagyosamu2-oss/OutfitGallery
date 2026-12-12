#include "PosePresetData.h"
#include <cassert>
#include <fstream>
#include <iostream>
using namespace Gallery::PosePresets;
int main(int argc,char** argv) {
    auto e=ParseBasic("b -h,md 1GOM1 1GOM01.hkx","GomaPeroPero1","gomaperopero1/FNIS_GomaPeroPero1_List.txt");
    assert(e && e->event=="1GOM1" && e->path=="gomaperopero1/1gom01.hkx");
    assert(Match({*e},"Animations\\GomaPeroPero1\\1GOM01.hkx"));
    assert(!Match({*e},"other/1GOM01.hkx"));
    auto conflict=*e;conflict.event="different";assert(!Match({*e,conflict},e->path));
    conflict=*e;conflict.path="other/pose.hkx";assert(!Match({*e,conflict},e->path));
    assert(!ParseBasic("o Pose file.hkx Object","poses","list.txt"));
    assert(!ParseBasic("b Pose ../file.hkx","poses","list.txt"));
    assert(!ParseBasic("b Pose file.hkx Extra","poses","list.txt"));
    assert(!ParseBasic("' b Pose file.hkx","poses","list.txt"));
    assert(Decode(Encode({*e}))[0]==*e);
    auto data=Encode({*e});data["poses"][0]["event"]="bad event";
    try{Decode(data);assert(false);}catch(const std::exception&){}
    data=Encode({*e});data["schema"]=2;
    try{Decode(data);assert(false);}catch(const std::exception&){}
    if(argc==3) {
        std::ifstream in(argv[1]);assert(in);std::string line;std::vector<Entry> rows;
        while(std::getline(in,line))if(auto row=ParseBasic(line,argv[2],"installed/FNIS_Test_List.txt"))rows.push_back(*row);
        assert(!rows.empty());assert(Decode(Encode({rows.front()}))[0]==rows.front());
        for(const auto& row:rows)assert(Match(rows,row.path));
        std::cout<<"Installed data: "<<rows.size()<<" basic entries; unambiguous paths, events and JSON round-trip verified\n";
    }
}
