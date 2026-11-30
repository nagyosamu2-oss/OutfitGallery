// Game-thread only; called at an accepted outfit attempt, never from polling/UI.
std::string ResolveRandomAutoPhoto(const std::string& assignment,const std::string& previous={},bool bathing=false) {
    if(!AutoRandom::IsRandom(assignment))return assignment;
    const auto category=AutoRandom::CategoryID(assignment);
    if(!category)throw std::runtime_error("Invalid random outfit tab");
    const auto file=std::filesystem::path("Data/SKSE/Plugins/OutfitGallery/Library.json");
    const auto labels=std::filesystem::exists(file)?ReadLibrary(file):Library{};
    std::vector<std::string> candidates;
    {std::scoped_lock lock(presetsMutex);candidates=AutoRandom::Candidates(presets,labels,*category,bathing);}
    static std::mt19937 random{std::random_device{}()};
    const auto photo=AutoRandom::Pick(candidates,previous,random);
    SKSE::log::info("OG-AUTO-RANDOM tab={} candidates={} previous={} selected={}; linked weapons excluded",*category,candidates.size(),previous,photo);
    if(photo.empty())throw std::runtime_error("No eligible outfits in the random tab; current equipment kept.");
    return photo;
}
