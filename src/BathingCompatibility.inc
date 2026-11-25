// Read-only game-thread bridge, verified against BiSR 2.7.11 scripts/records.
RE::EffectSetting* bathingPlayerEffect{};
RE::EffectSetting* bathingFollowerEffect{};
std::map<std::uint32_t,BathingRecovery> bathingRecovery;
bool bathingSupported{};
std::uint64_t bathingResetSerial{};
void ResetBathingRecovery() {bathingRecovery.clear();++bathingResetSerial;}
void InitializeBathingCompatibility() {
    auto* data=RE::TESDataHandler::GetSingleton();
    const auto* file=FindActivePlugin(data,"Bathing in Skyrim.esp");
    auto resolve=[&](std::uint32_t id) {
        auto* e=file?data->LookupForm<RE::EffectSetting>(id,"Bathing in Skyrim.esp"):nullptr;
        const bool deleted=e && e->IsDeleted();
        const bool script=e && e->GetArchetype()==RE::EffectArchetypes::ArchetypeID::kScript;
        const bool valid=UsableBathingEffect(e!=nullptr,deleted,script);
        SKSE::log::info("OG-BATH2 resolve local={:06X} form={:08X} found={} deleted={} script={} accepted={}; runtime EditorID not required",
            id,e?e->GetFormID():0,e!=nullptr,deleted,script,valid);
        return valid?e:nullptr;
    };
    bathingPlayerEffect=resolve(0x2C);
    bathingFollowerEffect=resolve(0x2F);
    bathingSupported=bathingPlayerEffect && bathingFollowerEffect;
    ResetBathingRecovery();
    SKSE::log::info("OG-BATH1 bridge installed={} supported={} playerEffect={:08X} followerEffect={:08X}; plugin/local-ID/type/script checks, read-only effects",
        file!=nullptr,bathingSupported,bathingPlayerEffect?bathingPlayerEffect->GetFormID():0,bathingFollowerEffect?bathingFollowerEffect->GetFormID():0);
}
bool BathingBlocksEquipment(RE::Actor* actor) {
    if(!actor) return false;
    const auto id=actor->GetFormID();
    if(!pauseForBathing.load() || !bathingSupported) {bathingRecovery.erase(id);return false;}
    if(actor->IsDeleted() || actor->IsDisabled() || actor->IsDead()) {bathingRecovery.erase(id);return false;}
    const bool bathing=ActorHasBathingEffect(actor,bathingPlayerEffect,bathingFollowerEffect);
    auto it=bathingRecovery.find(id);
    if(!bathing && it==bathingRecovery.end()) return false;
    if(it==bathingRecovery.end()) {
        if(bathingRecovery.size()>=256) return bathing;
        it=bathingRecovery.emplace(id,BathingRecovery{}).first;
    }
    const bool blocked=it->second.Observe(true,bathing,GetTickCount64(),BathingRecoveryDelayMs(bathingRecoverySeconds.load()));
    if(!blocked) bathingRecovery.erase(it);
    return blocked;
}
