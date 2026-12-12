#pragma once
#include "PosePresetData.h"
#include "PoseReferenceData.h"
#include "PhotoPause.h"
namespace RE {class Actor;}
namespace Gallery::PosePresets {
enum class Action {Inspect,Save,Play,Stop,Delete,Photo,Random,Previous,Next,DeleteBatch};
struct RandomSource {std::string id;std::size_t count{};};
struct Snapshot {
    std::vector<Entry> saved,current;
    std::vector<RandomSource> randomSources;
    std::string playingPoseName;
    std::vector<std::string> clips;
    std::vector<Reference> references;
    std::optional<Entry> photo;
    std::string message;
    bool writable=true,busy=false,owned=false;
};
void Initialize(); // main game thread, after DataLoaded
void Request(Action action,std::size_t index=0,std::string name={}); // UI -> game thread
void RequestDeleteBatch(std::vector<Entry> approved); // exact confirmation snapshot
Snapshot Read();
bool Busy();
// Render-thread callbacks: metadata/files only; never query engine objects here.
void CommitPhoto(const Entry& target,const std::string& photo);
void CancelPhoto(std::string reason={});
std::vector<std::string> TakeRetiredPhotos();
void Tick(RE::Actor* actor,bool& frozen,PhotoPause& pause,bool blocked);
void Close(); // cancels requests; only stops a matching Gallery-owned pose
}
