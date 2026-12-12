#include "PosePresetData.h"
#include <cassert>
using namespace Gallery::PosePresets;
int main() {
    auto pose=*ParseBasic("b Pose01 p01.hkx","poses","poses/FNIS_Poses_List.txt");
    auto old=Encode({pose});assert(!old["poses"][0].contains("photo"));assert(Decode(old)[0].photo.empty());
    pose.photo="portrait-123456789.png";assert(Decode(Encode({pose}))[0]==pose);
    auto replacement=pose;replacement.name="Renamed";replacement.photo="portrait-234567890.png";
    assert(SamePose(pose,replacement));assert(pose!=replacement);
    replacement.event="Other";assert(!SamePose(pose,replacement));
    for(const auto* invalid:{"../portrait-123.png","portrait-123.png/../other.png","C:/portrait-123.png","portrait-.png","portrait-abc.png","portrait-123.tmp.png","portrait-123.PNG","portrait-123.png:stream"}) {
        assert(!ValidPhoto(invalid));auto data=Encode({pose});data["poses"][0]["photo"]=invalid;
        try{Decode(data);assert(false);}catch(const std::exception&){}
    }
    assert(CheckStop(100,false)==StopResult::Waiting);
    assert(CheckStop(350,false)==StopResult::Stopped);
    assert(CheckStop(1000,true)==StopResult::Waiting);
    assert(CheckStop(2500,true)==StopResult::Failed);
    assert(CheckStop(2500,false)==StopResult::Stopped);
    auto current=pose;current.photo.clear();
    assert(SamePose(RegistrationCandidate({}, {current}),current));
    for(const auto& candidates:std::vector<std::vector<Entry>>{{},{current,replacement}}) {
        try{RegistrationCandidate({},candidates);assert(false);}catch(const std::exception&){}
    }
    try{RegistrationCandidate({pose},{current});assert(false);}catch(const std::exception&){}
    const auto registered=WithPhoto({},current,"portrait-777.png",true);
    assert(registered.size()==1 && registered[0].photo=="portrait-777.png");
    assert(Decode(Encode(registered))==registered);
    auto updated=WithPhoto(registered,current,"portrait-888.png",false);
    assert(updated.size()==1 && updated[0].photo=="portrait-888.png");
    assert(registered[0].photo=="portrait-777.png");
    try{WithPhoto(registered,current,"portrait-999.png",true);assert(false);}catch(const std::exception&){}
    try{WithPhoto({},current,"portrait-999.png",false);assert(false);}catch(const std::exception&){}
    try{WithPhoto(registered,current,"../other.png",false);assert(false);}catch(const std::exception&){}
    assert(registered[0].photo=="portrait-777.png");
    assert(PoseDeleteHit(95,5,100,20));
    assert(!PoseDeleteHit(50,5,100,20));
    assert(!PoseDeleteHit(95,25,100,20));
    assert(!PoseDeleteHit(100,5,100,20));
    assert(!PoseDeleteHit(-1,5,100,20));
    assert(!PoseDeleteHit(95,-1,100,20));
}
