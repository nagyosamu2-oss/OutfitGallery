#define NOMINMAX
#include <Windows.h>
#include <cassert>
#include <iostream>
#include "WorldModelThumbnails.h"
#include "WorldModelPreview.h"
#include "ModelThumbnailPolicy.h"
namespace SKSE::log {template<class... T> void info(const char*,T&&...) {}}
namespace Gallery::WorldModel {
unsigned requests{},copies{},last{};bool missing{};unsigned pending{};
void Request(const Item& item,unsigned){++requests;last=item.localID;}
void ClearRequest(){}
std::string Message(){return {};}
ModelThumbnailOutcome ReadThumbnail(const Item& item,unsigned,ModelThumbnailImage& out) {
    if(item.localID==pending)return ModelThumbnailOutcome::Pending;
    if(missing)return ModelThumbnailOutcome::NoModel;
    ++copies;out={std::make_shared<int>(42),512,512,1024*1024};
    return ModelThumbnailOutcome::Ready;
}
}
// Exercise the real cache with the game-rendering boundary replaced by a
// deterministic image source. Actual D3D texture copying has its own WARP test.
ULONGLONG testClock{};
ULONGLONG TestThumbnailTick(){return testClock;}
#define GetTickCount64 TestThumbnailTick
#include "../src/WorldModelThumbnails.cpp"
#undef GetTickCount64
using namespace Gallery;
int main() {
    namespace Cache=WorldModelThumbnails;
    const auto item=[](unsigned id){return Item{"Test.esp",id,"part","armor"};};
    const auto load=[&](unsigned id,unsigned session=1){
        Cache::Begin(session);Cache::Pump({item(id)},session);
        Cache::Begin(session);Cache::Pump({item(id)},session);
    };
    Cache::Clear();
    for(unsigned id=1;id<=160;++id)load(id);
    assert(Cache::Statistics().ready==160);
    const auto before=WorldModel::requests;
    // Scroll back across more than the old 64-entry/64MiB window: no request
    // goes back to the model renderer, even across a pause/text-mode toggle.
    Cache::Pause();
    for(unsigned id=1;id<=160;++id){Cache::Begin(1);assert(Cache::View(item(id)));Cache::Pump({item(id)},1);}
    assert(WorldModel::requests==before && WorldModel::copies==160);
    // Extremely large lists remain bounded, with recent visible entries kept.
    for(unsigned id=161;id<=350;++id)load(id);
    assert(Cache::Statistics().bytes<=ModelThumbnailBytes && Cache::Statistics().ready<=ModelThumbnailLimit);
    assert(Cache::View(item(350)) && !Cache::View(item(1)));
    // A session change, and explicit editor close, both release retained images.
    Cache::Begin(2);assert(Cache::Statistics().bytes==0 && !Cache::View(item(350)));
    load(1,2);assert(Cache::View(item(1)));
    Cache::Clear();assert(Cache::Statistics().ready==0 && Cache::Statistics().bytes==0 && !Cache::View(item(1)));
    // Missing-image outcomes are cached too, so revisiting doesn't wait again.
    WorldModel::missing=true;load(1);assert(Cache::Skipped(item(1)));
    const auto skippedRequests=WorldModel::requests;
    for(unsigned id=2;id<=100;++id)load(id);
    Cache::Begin(1);Cache::Pump({item(1)},1);
    assert(Cache::Skipped(item(1)) && WorldModel::requests==skippedRequests+198);
    Cache::Clear();WorldModel::missing=false;
    const auto pump=[&](std::vector<Item> shown,std::vector<Item> neighbor){Cache::Begin(1);Cache::Pump(shown,1,neighbor);};
    const auto initialCopies=WorldModel::copies;
    pump({item(1),item(2)},{item(3),item(4)});assert(WorldModel::last==1);
    pump({item(1),item(2)},{item(3),item(4)});assert(WorldModel::last==2);
    pump({item(1),item(2)},{item(3),item(4)});assert(WorldModel::last==3 && WorldModel::copies==initialCopies+2);
    pump({item(1),item(2)},{item(3),item(4)});
    pump({item(1),item(2)},{item(3),item(4)});
    const auto warmRequests=WorldModel::requests;
    pump({item(3),item(4)},{});assert(Cache::View(item(3)) && WorldModel::requests==warmRequests);
    Cache::Clear();pump({item(1)},{item(2)});pump({item(1)},{item(2)});
    WorldModel::pending=2;pump({item(1)},{item(2)});assert(WorldModel::last==2);
    pump({item(3)},{item(2)});assert(WorldModel::last==3 && !Cache::View(item(2)));
    pump({item(3)},{item(2)});assert(Cache::View(item(3)));
    testClock+=ModelThumbnailFirstPassMs;
    pump({item(3)},{item(2)});const auto deferredRequests=WorldModel::requests;
    pump({item(3)},{item(2)});assert(WorldModel::requests==deferredRequests);
    WorldModel::pending=0;
    pump({item(2)},{});pump({item(2)},{});assert(Cache::View(item(2)));
    Cache::Clear();std::cout<<"Session thumbnails retained, reused, bounded and released\n";
}
