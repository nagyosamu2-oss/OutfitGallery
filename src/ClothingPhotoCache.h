#pragma once
#include <cstdint>
#include <map>
#include <string>

namespace Gallery {
// Keep a bounded working set of downscaled picker thumbnails across picker opens. Load only visible thumbnails,
// at most two new images per frame; never evict a texture drawn this frame or last.
struct ClothingPhotoCache {
    struct Entry {std::uint64_t used{},retry{};bool ready{};};
    std::map<std::string,Entry> entries;
    std::uint64_t frame{};
    unsigned session{},budget{};
    static constexpr std::size_t limit=128;
    template<class Release> void BeginFrame(unsigned nextSession,Release release) {
        if(session!=nextSession) {for(const auto& [path,e]:entries)release(path);entries.clear();session=nextSession;}
        ++frame;budget=2;
    }
    template<class Load,class Release> void* View(const std::string& path,bool visible,Load load,Release release) {
        if(!visible)return nullptr;
        auto it=entries.find(path);
        if(it==entries.end()) {
            if(entries.size()>=limit) {
                auto oldest=entries.end();
                for(auto p=entries.begin();p!=entries.end();++p)
                    if(p->second.used+1<frame && (oldest==entries.end() || p->second.used<oldest->second.used))oldest=p;
                if(oldest==entries.end())return nullptr;
                release(oldest->first);entries.erase(oldest);
            }
            it=entries.emplace(path,Entry{}).first;
        }
        auto& e=it->second;e.used=frame;
        if(e.ready)return load(path); // renderer's existing SRV cache lookup
        if(!budget || frame<e.retry)return nullptr;
        --budget;auto* view=load(path);e.ready=view!=nullptr;e.retry=e.ready?0:frame+120;
        return view;
    }
};
}
