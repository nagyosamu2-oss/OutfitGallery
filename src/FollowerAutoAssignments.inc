// Game thread only: no runtime FormID is stored in the shared JSON.
const std::filesystem::path followerAssignmentsFile="Data/SKSE/Plugins/OutfitGallery/FollowerAutoAssignments.json";
FollowerAssignments::Profiles followerSharedProfiles;
bool followerSharedLoaded{},followerSharedReadable{true};
std::map<std::uint32_t,std::string> followerSharedKeys;
// Do not create a transmog ActorLook for every stored OFF follower. Its saved
// mode is applied only when that actor is opened or starts automatic processing.
void RestoreDeferredFollowerMode(RE::Actor* actor) {
    if(!actor)return;
    std::optional<bool> mode;
    {std::scoped_lock lock(followerAutoMutex);
        if(auto it=followerAutos.find(actor->GetFormID());it!=followerAutos.end()) {mode=it->second.deferredMode;it->second.deferredMode.reset();}}
    if(mode)SetFollowerTransmogMode(actor,*mode);
}
std::uint64_t followerSharedScanDue{};
bool followerSharedStorageScanPending=true;
bool followerSharedMigrationRetry{};
std::optional<FollowerAssignments::Identity> SharedFollowerIdentity(RE::Actor* actor) {
    auto* data=RE::TESDataHandler::GetSingleton();auto* base=actor?actor->GetActorBase():nullptr;
    if(!data || !actor || !base || actor->GetFormID()==0x14 || (actor->GetFormID()>>24)==0xFF || (base->GetFormID()>>24)==0xFF)return {};
    const auto* refOwner=FormOwner(data,actor->GetFormID());const auto* baseOwner=FormOwner(data,base->GetFormID());
    if(!refOwner || !baseOwner || data->LookupForm(LocalFormID(actor->GetFormID()),refOwner->GetFilename())!=actor ||
       data->LookupForm(LocalFormID(base->GetFormID()),baseOwner->GetFilename())!=base)return {};
    FollowerAssignments::Identity id{{std::string(refOwner->GetFilename()),LocalFormID(actor->GetFormID())},
        {std::string(baseOwner->GetFilename()),LocalFormID(base->GetFormID())}};
    return FollowerAssignments::Valid(id)?std::optional{id}:std::nullopt;
}
void MaintainSharedFollowerAssignments(std::uint64_t now,bool forceScan=false) {
    auto* player=RE::PlayerCharacter::GetSingleton();auto* ui=RE::UI::GetSingleton();auto* data=RE::TESDataHandler::GetSingleton();
    if(!player || !player->Get3D() || !ui || !data || ui->IsMenuOpen("Main Menu") || ui->IsMenuOpen("Loading Menu"))return;
    const bool reset=followerSharedReset.exchange(false);
    if(reset){followerSharedKeys.clear();followerSharedScanDue=0;followerSharedStorageScanPending=true;}
    if(forceScan){followerSharedScanDue=0;followerSharedStorageScanPending=true;}
    if(!followerSharedLoaded) {
        followerSharedLoaded=true;
        try {followerSharedProfiles=FollowerAssignments::Read(followerAssignmentsFile);}
        catch(const std::exception& e) {
            followerSharedReadable=false;
            SKSE::log::error("OG-FOLLOWER-SHARED read refused; original file retained: {}",e.what());
            SetStatus("Shared follower assignments are unavailable. Settings remain in this game save.");
        }
    }
    if(!followerSharedReadable){followerSharedWork=false;return;} // Never overwrite an unreadable/newer schema.
    std::map<std::uint32_t,std::optional<FollowerAutoEntry>> pending;
    std::map<std::uint32_t,FollowerAutoEntry> registered;
    {std::scoped_lock lock(followerAutoMutex);pending.swap(followerSharedPending);
        if(reset || forceScan || followerSharedMigrationRetry || !pending.empty())registered=followerAutos;}
    bool refreshWork=reset || forceScan || followerSharedMigrationRetry || !pending.empty();
    followerSharedMigrationRetry=false;
    if(!registered.empty() || !pending.empty()) {
    auto next=followerSharedProfiles;bool changed=false;
    // Migrate legacy co-save settings only when no shared copy exists. Merely
    // loading an older save must not overwrite the latest external assignment.
    for(const auto& [id,e]:registered) {
        auto* actor=RE::TESForm::LookupByID<RE::Actor>(id);const auto identity=SharedFollowerIdentity(actor);
        if(actor && actor->Get3D() && IsCurrentOutfitFollower(actor))RestoreDeferredFollowerMode(actor);
        auto name=e.name;const auto* liveName=actor?actor->GetName():nullptr;
        FollowerAuto::RememberName(name,liveName);
        if(name.empty() && identity) {
            if(auto saved=next.find(FollowerAssignments::Key(identity->reference));saved!=next.end() && FollowerAssignments::Same(saved->second.actor,*identity))
                FollowerAuto::RememberName(name,saved->second.name.c_str());
        }
        if(!name.empty()) {
            std::scoped_lock lock(followerAutoMutex);
            if(auto current=followerAutos.find(id);current!=followerAutos.end() && current->second.revision==e.revision)current->second.name=name;
        }
        if(!identity)continue;
        const auto key=FollowerAssignments::Key(identity->reference);followerSharedKeys[id]=key;
        if(auto saved=next.find(key);saved!=next.end() && liveName && *liveName && FollowerAssignments::Same(saved->second.actor,*identity)) {
            const auto displayName=FollowerAssignments::DisplayName(name);
            if(saved->second.name!=displayName){saved->second.name=displayName;changed=true;}
        }
        if(!pending.contains(id) && !next.contains(key) && next.size()<FollowerAssignments::Limit) {
            next[key]={*identity,FollowerAssignments::DisplayName(name),e.settings,e.deferredMode.value_or(FollowerTransmogModeForBackup(id))};changed=true;
        }
    }
    for(const auto& [id,entry]:pending) {
        auto* actor=RE::TESForm::LookupByID<RE::Actor>(id);const auto identity=SharedFollowerIdentity(actor);
        if(identity)followerSharedKeys[id]=FollowerAssignments::Key(identity->reference);
        const auto found=followerSharedKeys.find(id);
        if(!entry) {
            if(found!=followerSharedKeys.end())changed=next.erase(found->second)>0 || changed;
            continue;
        }
        if(!identity) {
            SKSE::log::info("OG-FOLLOWER-SHARED actor={:08X} has no stable placed-reference identity; co-save only",id);
            SetStatus("This follower's assignments can only be kept in this game save.");continue;
        }
        const auto key=FollowerAssignments::Key(identity->reference);
        if(!next.contains(key) && next.size()>=FollowerAssignments::Limit) {
            SetStatus("Shared follower assignments could not be saved. Settings remain in this game save.");continue;
        }
        auto name=entry->name;FollowerAuto::RememberName(name,actor?actor->GetName():nullptr);
        if(name.empty())if(auto saved=next.find(key);saved!=next.end() && FollowerAssignments::Same(saved->second.actor,*identity))name=saved->second.name;
        const auto mode=entry->deferredMode.value_or(FollowerTransmogMode(id));
        next[key]={*identity,FollowerAssignments::DisplayName(name),entry->settings,mode};changed=true;
    }
    if(changed) {
        try {
            FollowerAssignments::Write(followerAssignmentsFile,next);followerSharedProfiles=std::move(next);
            SKSE::log::info("OG-FOLLOWER-SHARED saved {} profiles",followerSharedProfiles.size());
        }catch(const std::exception& e) {
            followerSharedMigrationRetry=true;
            // Retain the previous file/cache and retry explicit changes next pass.
            {std::scoped_lock lock(followerAutoMutex);for(auto& [id,entry]:pending)if(!followerSharedPending.contains(id))followerSharedPending[id]=std::move(entry);}
            SKSE::log::error("OG-FOLLOWER-SHARED write failed; previous file retained: {}",e.what());
            SetStatus("Shared follower assignments could not be saved. Settings remain in this game save.");
        }
    }
    } // No shared-profile copies or actor lookups on idle timer passes.
    if(!active && !ui->GameIsPaused() && !ui->IsMenuOpen("Dialogue Menu") && !saveBusy && now>=followerSharedScanDue) {
        refreshWork=true;
        followerSharedScanDue=now+5000;
        const bool restoreStored=followerSharedStorageScanPending;
        followerSharedStorageScanPending=false;
        std::set<std::string> registeredKeys;
        {std::scoped_lock lock(followerAutoMutex);for(const auto& [id,key]:followerSharedKeys)
            if(followerAutos.contains(id) || followerSharedRemoved.contains(id))registeredKeys.insert(key);}
        for(const auto& [key,profile]:followerSharedProfiles) {
            if(registeredKeys.contains(key))continue;
            if(!profile.settings.enabled && !restoreStored)continue;
            auto* actor=data->LookupForm<RE::Actor>(profile.actor.reference.localID,profile.actor.reference.plugin);
            if(!actor || actor->IsDeleted() || !actor->HasKeywordString("ActorTypeNPC"))continue;
            // Saved OFF profiles do not need a loaded/accompanying actor.
            if(profile.settings.enabled && (!actor->Get3D() || actor->IsDisabled() || !IsCurrentOutfitFollower(actor)))continue;
            const auto identity=SharedFollowerIdentity(actor);
            if(!identity || !FollowerAssignments::Same(*identity,profile.actor) || (profile.appearanceOnly && !TransmogAvailable()))continue;
            const auto id=actor->GetFormID();
            bool enabled{};
            {std::scoped_lock lock(followerAutoMutex);
                if(!FollowerAssignments::CanRestore(followerAutos.contains(id),followerSharedRemoved.contains(id),followerAutos.size()))continue;
                FollowerAutoEntry entry;entry.settings=profile.settings;
                if(entry.settings.enabled && !FollowerAuto::CanEnable(FollowerAuto::EnabledCount(followerAutos),false))entry.settings.enabled=false;
                enabled=entry.settings.enabled;
                if(!enabled && !(forceScan && actor->Get3D() && IsCurrentOutfitFollower(actor)))entry.deferredMode=profile.appearanceOnly;
                entry.name=profile.name;FollowerAuto::RememberName(entry.name,actor->GetName());entry.revision=1;
                entry.status=!entry.settings.enabled?"Disabled":entry.settings.paused?"Paused":"Waiting for normal play";
                followerAutos.emplace(id,std::move(entry));followerAutoAny=FollowerAuto::EnabledCount(followerAutos)>0;
            }
            followerSharedKeys[id]=key;
            if(enabled || (forceScan && actor->Get3D() && IsCurrentOutfitFollower(actor)))SetFollowerTransmogMode(actor,profile.appearanceOnly);
            SKSE::log::info("OG-FOLLOWER-SHARED restored actor={:08X} reference={}:{:06X}",id,profile.actor.reference.plugin,profile.actor.reference.localID);
        }
    }
    if(refreshWork) {std::scoped_lock lock(followerAutoMutex);
        std::set<std::string> registeredKeys;
        for(const auto& [id,key]:followerSharedKeys)if(followerAutos.contains(id) || followerSharedRemoved.contains(id))registeredKeys.insert(key);
        followerSharedWork=followerSharedMigrationRetry || followerSharedStorageScanPending || !followerSharedPending.empty() ||
            std::any_of(followerSharedProfiles.begin(),followerSharedProfiles.end(),[&](const auto& item){return item.second.settings.enabled && !registeredKeys.contains(item.first);});}
}
