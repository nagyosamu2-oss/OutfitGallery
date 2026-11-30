// Game-thread-only temporary appearance. Player-only in this trial.
void TickBathingAppearance() {
    static std::uint64_t due{},seenReset{};
    static unsigned seenRevision{};
    static std::string seenPhoto,previousRandomPhoto;
    const auto now=GetTickCount64();
    if(now<due && seenReset==bathingResetSerial)return;
    due=now+200;
    if(seenReset!=bathingResetSerial) {seenReset=bathingResetSerial;seenPhoto.clear();}
    auto* actor=RE::PlayerCharacter::GetSingleton();if(!actor)return;
    const bool blocked=BathingBlocksEquipment(actor);
    const bool enabled=autoEnabled.load() && !autoPaused.load() && pauseForBathing.load() && !OStimBlocksAutomatic(actor);
    std::string photo;{std::scoped_lock lock(autoMutex);photo=autoSlots[30];}
    if(!blocked || !enabled || photo.empty()) {SetBathingTransmog(nullptr,actor);seenPhoto.clear();return;}
    const auto revision=autoRevision.load();
    if(photo==seenPhoto && seenRevision==revision)return;
    seenPhoto=photo;seenRevision=revision; // Retry on reassignment or next bath, not every tick.
    try {
        const bool randomOutfit=AutoRandom::IsRandom(photo);
        photo=ResolveRandomAutoPhoto(photo,previousRandomPhoto,true);
        Preset p;bool found=false;
        {std::scoped_lock lock(presetsMutex);for(const auto& entry:presets)if(entry.photo==photo){p=entry;found=true;break;}}
        if(!found)throw std::runtime_error("Assigned preset not found");
        const auto file=std::filesystem::path("Data/SKSE/Plugins/OutfitGallery/Library.json");
        if(std::filesystem::exists(file)) {
            const auto labels=ReadLibrary(file);const auto it=labels.labels.find(photo);
            if(it!=labels.labels.end()) {
                if(it->second.deleted)throw std::runtime_error("Assigned preset is in Trash");
                if(it->second.exchangeSlots)throw std::runtime_error("Assign a full outfit without slot overrides");
                p.outfitItems=it->second.outfitItems;
                if(!it->second.name.empty())p.name=it->second.name;
            }
        }
        if(p.outfitItems)p=FilterExchangeSlots(p,{});
        Validate(p);
        SetBathingTransmog(&p,actor);
        if(randomOutfit)previousRandomPhoto=photo;
    }catch(const std::exception& e) {
        SetBathingTransmog(nullptr,actor);
        SKSE::log::warn("OG-BATH3 appearance skipped photo={}: {}; existing pause retained",photo,e.what());
        SetStatus(e.what());
    }
}
