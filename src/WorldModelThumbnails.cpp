#include "WorldModelThumbnails.h"
#include "WorldModelPreview.h"
#include "ModelThumbnailPolicy.h"
#include <map>
#include <optional>
#include <set>
namespace Gallery::WorldModelThumbnails {
namespace {
struct Entry {Item item;ModelThumbnailImage image;bool skipped{},deferred{};unsigned frame{};};
std::map<std::string,Entry> entries;
std::vector<std::shared_ptr<void>> pins,previousPins;
std::optional<Item> active;std::uint64_t started{};unsigned serial{},frame{},lastMs{};
std::size_t usedBytes{};
std::string Key(const Item& item) {
    std::string value=item.plugin;for(auto& c:value)if(c>='A' && c<='Z')c=char(c-'A'+'a');
    return value+"|"+std::to_string(item.localID);
}
bool Evict() {
    auto oldest=entries.end();
    for(auto it=entries.begin();it!=entries.end();++it)
        if(it->second.frame!=frame && (oldest==entries.end() || it->second.frame<oldest->second.frame))oldest=it;
    if(oldest==entries.end())return false;
    usedBytes-=oldest->second.image.bytes;entries.erase(oldest);return true;
}
}
void Pause(){if(active)WorldModel::ClearRequest();active.reset();}
void Clear(){Pause();entries.clear();pins.clear();previousPins.clear();usedBytes=0;lastMs=0;serial=0;frame=0;}
void Begin(unsigned session) {
    if(serial!=session){Clear();serial=session;}
    ++frame;previousPins=std::move(pins);pins.clear();
}
void* View(const Item& item) {
    const auto it=entries.find(Key(item));if(it==entries.end())return nullptr;
    it->second.frame=frame;if(it->second.image.texture)pins.push_back(it->second.image.texture);
    return it->second.image.texture.get();
}
float Aspect(const Item& item){const auto it=entries.find(Key(item));return it!=entries.end() && it->second.image.height?float(it->second.image.width)/it->second.image.height:1.f;}
bool Skipped(const Item& item){const auto it=entries.find(Key(item));return it!=entries.end() && it->second.skipped;}
Stats Statistics(){Stats stats;stats.bytes=usedBytes;stats.lastMs=lastMs;for(const auto& [key,e]:entries){stats.ready+=bool(e.image.texture);stats.skipped+=e.skipped;}return stats;}
void Pump(const std::vector<Item>& visible,unsigned session,const std::vector<Item>& nearby) {
    if(session!=serial || visible.empty()){Pause();return;}
    std::set<std::string> visibleKeys,wanted;
    for(const auto& item:visible)visibleKeys.insert(Key(item));
    wanted=visibleKeys;
    std::vector<Item> candidates=visible;
    for(std::size_t n=0;n<nearby.size() && n<ModelThumbnailPrefetchLimit;++n)
        if(wanted.insert(Key(nearby[n])).second)candidates.push_back(nearby[n]);
    for(const auto& item:candidates) {
        const auto key=Key(item);wanted.insert(key);
        if(!entries.contains(key)) {
            while(entries.size()>=ModelThumbnailLimit && Evict()){}
            if(entries.size()<ModelThumbnailLimit)entries.emplace(key,Entry{item,{},false,false,frame});
        }
        if(auto it=entries.find(key);it!=entries.end())it->second.frame=frame;
    }
    if(active && !wanted.contains(Key(*active)))Pause();
    if(active) {
        const auto it=entries.find(Key(*active));
        if(it==entries.end())Pause();
        else {
            const bool background=!visibleKeys.contains(Key(*active));
            // Scrolling may reveal a missing image during speculative work.
            // Immediately yield, even to a visible retry. Fresh visible items
            // also preempt the existing slow-visible retry path as before.
            for(const auto& item:visible)if(const auto front=entries.find(Key(item));front!=entries.end() &&
                !front->second.image.texture && !front->second.skipped &&
                (background || (it->second.deferred && !front->second.deferred))){Pause();break;}
        }
    }
    if(active) {
        WorldModel::Request(*active,session);
        ModelThumbnailImage snapshot;
        const auto now=GetTickCount64();
        auto it=entries.find(Key(*active));
        if(it==entries.end()){Pause();return;}
        const auto outcome=WorldModel::ReadThumbnail(*active,session,snapshot);
        if(outcome==ModelThumbnailOutcome::Ready) {
            while(!ModelThumbnailBudget(usedBytes,snapshot.bytes) && Evict()){}
            if(ModelThumbnailBudget(usedBytes,snapshot.bytes)) {
                lastMs=static_cast<unsigned>(now-started);usedBytes+=snapshot.bytes;it->second.image=std::move(snapshot);
                SKSE::log::info("OG-MODEL-GRID ready plugin={} local={:06X} waitMs={} bytes={} cached={}",active->plugin,active->localID,lastMs,usedBytes,entries.size());
            } else it->second.skipped=true;
            Pause();
        } else {
            const auto decision=ModelThumbnailNext(it->second.deferred,now,started,outcome);
            if(decision!=ModelThumbnailWait::Wait) {
                const auto reason=outcome==ModelThumbnailOutcome::NoModel?std::string{"No world model."}:
                    outcome==ModelThumbnailOutcome::Outside?std::string{"Model is outside the preview area (settled)."}:
                    WorldModel::Message();
                if(decision==ModelThumbnailWait::Defer)it->second.deferred=true;
                else it->second.skipped=true;
                SKSE::log::info("OG-MODEL-GRID {} plugin={} local={:06X} waitMs={} outcome={} reason={}",
                    decision==ModelThumbnailWait::Defer?"defer":"skip",active->plugin,active->localID,now-started,static_cast<unsigned>(outcome),reason);
                Pause();
            }
        }
    }
    if(!active) {
        std::vector<ModelThumbnailPhase> phases;phases.reserve(candidates.size());
        for(std::size_t n=0;n<candidates.size();++n) {
            const auto it=entries.find(Key(candidates[n]));
            phases.push_back(it==entries.end() || it->second.image.texture || it->second.skipped?ModelThumbnailPhase::Done:
                it->second.deferred?(n<visible.size()?ModelThumbnailPhase::Retry:ModelThumbnailPhase::Done):ModelThumbnailPhase::Fresh);
        }
        // Finish all visible work (including retries) before nearby fresh items.
        auto next=NextModelThumbnail(std::span<const ModelThumbnailPhase>{phases}.first(visible.size()));
        if(!next)if(auto neighbor=NextModelThumbnail(std::span<const ModelThumbnailPhase>{phases}.subspan(visible.size())))next=visible.size()+*neighbor;
        if(next) {
            active=candidates[*next];started=GetTickCount64();WorldModel::Request(*active,session);
        }
    }
}
}
