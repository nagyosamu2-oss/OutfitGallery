#pragma once
#include "Presets.h"
#include <filesystem>
#include <memory>
#include <mutex>
#include <optional>
namespace Gallery {
inline Library WeaponLinkSnapshot(Library full) {
    Library result;
    for(auto& [photo,label]:full.labels)if(label.weaponPhoto || label.deleted) {
        auto& retained=result.labels[photo];retained.weaponPhoto=std::move(label.weaponPhoto);retained.deleted=label.deleted;
    }
    return result;
}
// Immutable metadata only. Never cache inventory entries, extra lists or game forms.
class LibraryReadCache {
    struct Stamp {
        bool exists{};
        std::filesystem::file_time_type time{};
        std::uintmax_t size{};
        bool operator==(const Stamp&) const=default;
    };
    std::mutex mutex;
    std::filesystem::path path;
    std::optional<Stamp> stamp;
    std::shared_ptr<const Library> snapshot;
    static Stamp Inspect(const std::filesystem::path& file) {
        if(!std::filesystem::exists(file))return {};
        return {true,std::filesystem::last_write_time(file),std::filesystem::file_size(file)};
    }
public:
    template<class Read> std::shared_ptr<const Library> Get(const std::filesystem::path& file,Read read,bool* hit=nullptr) {
        std::scoped_lock lock(mutex);if(hit)*hit=false;
        const auto current=Inspect(file);
        if(stamp && path==file && *stamp==current) {if(hit)*hit=true;return snapshot;}
        stamp.reset();snapshot.reset();
        if(!current.exists){path=file;stamp=current;return {};}
        auto next=std::make_shared<const Library>(read(file));
        if(Inspect(file)!=current)throw std::runtime_error("Library changed while reading; retry the outfit change");
        path=file;stamp=current;snapshot=std::move(next);return snapshot;
    }
    template<class Writer> void Write(const Library& value,const std::filesystem::path& file,Writer write) {
        std::scoped_lock lock(mutex);
        // Serialize internal writes with readers and invalidate even after failed writes.
        stamp.reset();snapshot.reset();write(value,file);
    }
};
}
