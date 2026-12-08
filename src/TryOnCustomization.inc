constexpr unsigned kOpenTryOnCustom=38, kChangeTryOnCustom=39, kPrepareTryOnItems=40, kAcquireTryOnItems=41;
struct TryOnInventoryState {
    unsigned session{}; bool ready{}, obtaining{}; std::size_t offset{};
    std::string plugin,error;std::vector<Item> rows;
};
TryOnCustomState tryOnCustom;
TryOnInventoryState tryOnInventory;
std::atomic<bool> tryOnCustomPending{},tryOnInventoryPending{};
bool tryOnCustomVisible{};
float clothingEditorTop{};
void ResetClothingEditorRequests() {
    std::scoped_lock lock(randomTryOnMutex);
    tryOnCustom.closeRequested=true;tryOnCustomPending=false;tryOnCustomVisible=false;
}
void UpdateClothingWeaponPreviewModels(RE::Actor* actor) {
    // Weapon try-on is still player-only; never use its global preview on an NPC.
    if(actor && actor->GetFormID()==0x14)UpdateWeaponPreviewModels(actor);
}
bool SameTryOnItems(const Preset& a,const Preset& b) {
    if(a.items.size()!=b.items.size())return false;
    for(std::size_t n=0;n<a.items.size();++n)if(ExchangeItemKey(a.items[n])!=ExchangeItemKey(b.items[n]))return false;
    return true;
}
std::size_t AddClothingEditRow(TryOnCustomState& state,const Item& item,RE::Actor* actor,bool existing=false) {
    for(std::size_t n=0;n<state.rows.size();++n)if(ExchangeItemKey(state.rows[n])==ExchangeItemKey(item))return n;
    auto* f=ResolveItem(item);auto* armor=f?f->As<RE::TESObjectARMO>():nullptr;
    const auto mask=armor?armor->GetSlotMask().underlying():0;
    if(!armor || !mask || (mask&(1u<<9)) || (!existing && !TryOnSlots(armor,actor->GetRace(),actor->GetActorBase()->IsFemale(),true)))
        return static_cast<std::size_t>(-1);
    state.rows.push_back(item);state.compatibleRows.push_back(TryOnSlots(armor,actor->GetRace(),actor->GetActorBase()->IsFemale())!=0);state.history.slots.push_back(mask);state.history.Normalize(state.history.current);
    return state.rows.size()-1;
}
std::vector<std::string> CurrentClothingSourcePlugins(const Preset& current,std::string_view origin={},bool includeWigs=true,std::uint32_t wigSlots=DefaultEditorWigSlots,bool excludeOfficial=false) {
    std::vector<std::pair<std::string,std::string>> references;
    if(!origin.empty())references.emplace_back(origin,origin);
    for(const auto& item:current.items) {
        if(origin.empty() && ClothingPhysicsHelper(item.plugin,item.localID))continue;
        if(!origin.empty() && ClothingSourceKey(item.plugin)!=ClothingSourceKey(std::string(origin)))continue;
        auto* form=ResolveItem(item);auto* armor=form?form->As<RE::TESObjectARMO>():nullptr;
        if(!armor || !ClothingEditOpeningVisualMask(armor->GetSlotMask().underlying()))continue;
        if(!IncludeEditorSource(armor->GetSlotMask().underlying(),includeWigs,wigSlots) || (excludeOfficial && OfficialClothingPlugin(item.plugin)))continue;
        const auto* winner=armor->GetFile();
        references.emplace_back(item.plugin,winner?std::string(winner->GetFilename()):item.plugin);
    }
    return ClothingSourcePlugins(references);
}
void LoadClothingPluginCandidates(TryOnCustomState& state,RE::Actor* actor,const std::vector<std::string>& sources,bool filterWigs=false) {
    auto candidates=ClothingCandidatesFromSources<Item>(sources,[&](const auto& plugin) {
        const auto catalog=ScanTryOnParts(actor,plugin,true,nullptr,true);std::vector<Item> items;
        for(const auto& [id,part]:catalog.parts)if((!filterWigs || (IncludeEditorSource(part.slots,state.includeWigs,state.wigSlots) && !ClothingPhysicsHelper(part.item.plugin,part.item.localID))) && !(filterWigs && state.excludeOfficial && OfficialClothingPlugin(part.item.plugin)))items.push_back(part.item);
        return items;
    });
    std::vector<std::size_t> visible;
    for(const auto& item:candidates) {
        const auto n=AddClothingEditRow(state,item,actor);
        if(n!=static_cast<std::size_t>(-1))visible.push_back(n);
    }
    std::stable_sort(visible.begin(),visible.end(),[&](auto a,auto b){return RandomTryOn::LowerAscii(state.rows[a].name)<RandomTryOn::LowerAscii(state.rows[b].name);});
    state.candidates=std::move(candidates);state.visibleRows=std::move(visible);state.sourcePlugins=sources;
    state.candidatePreset.reset();
    state.plugin=sources.empty()?std::string{}:sources.front();
    for(const auto& source:sources)if(std::find(state.plugins.begin(),state.plugins.end(),source)==state.plugins.end())state.plugins.push_back(source);
}
// Game-thread only, rebuilt at most once per studio session; no engine pointers cross to UI.
unsigned clothingNameIndexSession{};
std::vector<ClothingNameSearchEntry<Item>> clothingNameIndex;
void LoadClothingNameSearch(TryOnCustomState& state,RE::Actor* actor) {
    const ClothingNameQuery query(state.nameSearchQuery);
    if(query.Empty()) {
        if(state.nameSearchActive)state.visibleRows=std::move(state.nameBrowseRows);
        state.nameSearchActive=false;state.nameSearchMatches=0;return;
    }
    if(clothingNameIndexSession!=state.session) {
        const auto catalog=ScanTryOnParts(actor,{},false,nullptr,true);
        std::vector<ClothingNameSearchEntry<Item>> index;index.reserve(catalog.parts.size());
        for(const auto& [id,part]:catalog.parts) {
            auto* form=ResolveItem(part.item);auto* armor=form?form->As<RE::TESObjectARMO>():nullptr;
            index.push_back({part.item,ClothingSearchLower(part.item.name),armor && TryOnSlots(armor,actor->GetRace(),actor->GetActorBase()->IsFemale())!=0});
        }
        std::stable_sort(index.begin(),index.end(),[](const auto& a,const auto& b){return a.name<b.name;});
        clothingNameIndex=std::move(index);clothingNameIndexSession=state.session;
    }
    auto result=FindClothingNames(clothingNameIndex,query,state.nameSearchRaceOnly);
    std::vector<std::size_t> visible;visible.reserve(result.items.size());
    for(const auto& item:result.items) {
        const auto n=AddClothingEditRow(state,item,actor);
        if(n!=static_cast<std::size_t>(-1))visible.push_back(n);
    }
    if(!state.nameSearchActive)state.nameBrowseRows=state.visibleRows;
    state.visibleRows=std::move(visible);state.nameSearchActive=true;state.nameSearchMatches=result.total;
}
void ProcessTryOnCustomization(unsigned request,RE::Actor* actor) {
    if(request!=kOpenTryOnCustom && request!=kChangeTryOnCustom)return;
    TryOnCustomState state;{std::scoped_lock lock(randomTryOnMutex);state=tryOnCustom;}
    try {
        if(!actor || !ClothingEditTargetMatches(state.session,studioOpenSerial.load(),state.actorID,actor->GetFormID(),studioActorID.load()) || saveBusy || verificationTicks)
            throw std::runtime_error("Clothing edit session changed. Reopen the editor.");
        if(actor->GetFormID()!=0x14 && !IsCurrentOutfitFollower(actor))
            throw std::runtime_error("Follower is no longer accompanying you.");
        state.error.clear();
        if(request==kOpenTryOnCustom) {
            state.appearanceOnly=TargetAppearanceMode(actor->GetFormID());
            state.current=BeginClothingEdit(actor);
            for(const auto& item:state.current.items) {
                auto n=AddClothingEditRow(state,item,actor,true);
                if(n!=static_cast<std::size_t>(-1)){state.history.current.selected[n]=true;state.visibleRows.push_back(n);}
            }
            state.history.opening=state.history.current;
            if(!state.plugin.empty())LoadClothingPluginCandidates(state,actor,CurrentClothingSourcePlugins(state.current,state.plugin));
        } else {
            if(!state.ready || !ClothingEditActive())throw std::runtime_error("Clothing edit session changed.");
            if(state.operation==4) {CancelClothingEdit(actor);state.hoverPreview.reset();state.hoverRow.reset();state.closeRequested=true;}
            else {
                const auto applied=GetTransmogTryOnPreset(actor);
                const auto& expected=state.hoverPreview?*state.hoverPreview:state.current;
                if(!applied || !SameTryOnItems(*applied,expected))throw std::runtime_error("Appearance changed. Cancel and reopen the editor.");
                const auto present=[&](const Preset& target) {
                    ApplyClothingPreview(target,state.current,state.hoverPreview,
                        [&](const auto& p){ApplyClothingEdit(p,actor);},[&]{return GetTransmogTryOnPreset(actor);},SameTryOnItems);
                    if(!state.hoverPreview)state.hoverRow.reset();
                };
                if(state.operation==10) {
                    const auto selected=ClothingPreviewSelection(state.history.current.selected,state.history.slots,state.action,state.locked);
                    Preset target;target.name=state.current.name;
                    for(std::size_t n=0;n<state.rows.size();++n)if(selected[n])target.items.push_back(state.rows[n]);
                    present(target);if(state.hoverPreview)state.hoverRow=state.action;
                    UpdateClothingWeaponPreviewModels(actor);
                } else if(state.operation==11) {
                    present(state.current);UpdateClothingWeaponPreviewModels(actor);
                } else if(state.operation==14) {
                    const auto gesture=ApplyClothingLockGesture(state.history,state.locked,state.action,[&](const auto& next) {
                        Preset target;target.name=state.current.name;
                        for(std::size_t n=0;n<state.rows.size();++n)if(next.current.selected[n])target.items.push_back(state.rows[n]);
                        present(target);
                    });
                    state.current=*GetTransmogTryOnPreset(actor);state.hoverPreview.reset();state.hoverRow.reset();
                    SetStatus(gesture==ClothingLockGestureResult::Locked?EquipmentText("装備をロックしました。","Equipment locked."):
                        gesture==ClothingLockGestureResult::Unlocked?EquipmentText("装備のロックを解除しました。","Equipment unlocked."):
                        EquipmentText("ロック中の装備を維持しました。","Locked equipment kept."));
                    UpdateClothingWeaponPreviewModels(actor);
                } else if(state.operation==12) {
                    // Lock the confirmed worn item, never a temporary hover look.
                    present(state.current);
                    if(ToggleClothingPartLock(state.locked,state.history.current.selected,state.action))
                        SetStatus(ClothingPartLocked(state.locked,state.history.current.selected,state.action)?EquipmentText("装備をロックしました。","Equipment locked."):EquipmentText("装備のロックを解除しました。","Equipment unlocked."));
                    UpdateClothingWeaponPreviewModels(actor);
                } else if(state.operation==5) {
                    if(state.hoverPreview)present(state.current);
                    if(state.appearanceOnly)CommitClothingEdit(actor);
                    else {
                        auto snapshot=[&] {
                            auto p=SnapshotEquipment(actor,0,true,true,true);p.bathingNude=false;
                            std::erase_if(p.items,[](const Item& item) {
                                auto* form=ResolveItem(item);auto* armor=form?form->As<RE::TESObjectARMO>():nullptr;
                                return !armor || !ClothingEditOpeningVisualMask(armor->GetSlotMask().underlying());
                            });
                            return p;
                        };
                        const auto original=snapshot();
                        CommitClothingEquipment(
                            [&]{ApplyEquipment(actor,state.current,state.addMissing,preferEnchanted.load(),{},false,true);},
                            [&]{return SameEquipment(snapshot(),state.current);},
                            [&]{if(!SameEquipment(snapshot(),original))ApplyEquipment(actor,original,false,true,{},false,true);if(!SameEquipment(snapshot(),original))throw std::runtime_error("Restore not confirmed");},
                            [&]{CommitClothingEdit(actor,false);});
                    }
                    AutoManualChange(actor);
                    state.closeRequested=true;
                    SetStatus(state.appearanceOnly?EquipmentText("見た目を適用しました。装備を登録すると保存できます。","Appearance applied. Use Save outfit to keep this combination."):EquipmentText("編集した組み合わせに着替えました。","Edited outfit equipped."));
                } else if(state.operation==13) {
                    if(state.hoverPreview)present(state.current);
                    LoadClothingNameSearch(state,actor);
                } else if(state.operation==9) {
                    state.nameSearchActive=false;state.nameBrowseRows.clear();
                    if(state.hoverPreview)present(state.current);
                    LoadClothingPluginCandidates(state,actor,CurrentClothingSourcePlugins(state.current,{},state.includeWigs,state.wigSlots,state.excludeOfficial),true);state.sameSourceCandidates=true;
                } else if(state.operation==6) {
                    state.nameSearchActive=false;state.nameBrowseRows.clear();
                    if(state.hoverPreview)present(state.current);
                    state.sourcePlugins.clear();state.sameSourceCandidates=false;
                    state.visibleRows.clear();
                    if(!state.plugin.empty()) {
                        state.candidatePreset.reset();
                        const auto catalog=ScanTryOnParts(actor,state.plugin,true,nullptr,true);
                        state.candidates.clear();
                        for(const auto& [id,part]:catalog.parts)state.candidates.push_back(part.item);
                        if(state.candidates.empty())throw std::runtime_error("No clothing with a display model in this plugin.");
                        if(std::find(state.plugins.begin(),state.plugins.end(),state.plugin)==state.plugins.end())state.plugins.push_back(state.plugin);
                    }
                    else if(state.candidatePreset) {
                        auto preset=*state.candidatePreset;
                        if(preset.outfitItems && !preset.slotMask && !preset.accessories)preset=FilterExchangeSlots(preset,{});
                        else if(preset.exchangeSlots)preset=FilterExchangeSlots(preset,ResolvePresetSlots(preset));
                        state.candidates=ClothingPreset(preset).items;
                    }
                    for(const auto& item:state.candidates) {
                        auto n=AddClothingEditRow(state,item,actor);
                        if(n!=static_cast<std::size_t>(-1) && std::find(state.visibleRows.begin(),state.visibleRows.end(),n)==state.visibleRows.end())state.visibleRows.push_back(n);
                    }
                    std::stable_sort(state.visibleRows.begin(),state.visibleRows.end(),[&](auto a,auto b){return RandomTryOn::LowerAscii(state.rows[a].name)<RandomTryOn::LowerAscii(state.rows[b].name);});
                } else {
                    std::vector<std::size_t> group;std::uint32_t scope{};
                    if(state.operation==7) {
                        if(!state.candidatePreset)throw std::runtime_error("Choose a headgear or accessory set.");
                        auto candidate=*state.candidatePreset;
                        if(!candidate.accessories && !candidate.slotMask)throw std::runtime_error("Choose a headgear or accessory set.");
                        if(candidate.exchangeSlots)candidate=FilterExchangeSlots(candidate,ResolvePresetSlots(candidate));
                        for(const auto& item:ClothingPreset(candidate).items) {
                            const auto n=AddClothingEditRow(state,item,actor);
                            if(n==static_cast<std::size_t>(-1))throw std::runtime_error("This set contains clothing that cannot be tried on.");
                            if(std::find(group.begin(),group.end(),n)==group.end())group.push_back(n);
                        }
                        if(group.empty())throw std::runtime_error("No clothing selected in this set.");
                        if(!candidate.accessories)scope=candidate.slotMask;
                    }
                    auto next=state.history;
                    if(state.operation==8)next.SetEnabled(state.action,state.enabled);
                    else if(state.operation==7)next.ToggleSet(group,scope);
                    else if(state.operation==1)next.Undo();else if(state.operation==2)next.Redo();else if(state.operation==3)next.Reset();else next.Toggle(state.action);
                    const bool explicitOff=state.operation==8 && !state.enabled;
                    const bool protectedChange=GuardClothingEditLocks(state.history,next,state.locked,explicitOff,state.operation>=1 && state.operation<=3);
                    Preset preset;preset.name=state.current.name;
                    for(std::size_t n=0;n<state.rows.size();++n)if(next.current.selected[n])preset.items.push_back(state.rows[n]);
                    present(preset);
                    const auto result=GetTransmogTryOnPreset(actor);
                    state.history=std::move(next);state.current=*result;state.hoverPreview.reset();state.hoverRow.reset();
                    ReconcileClothingLocks(state.locked,state.history.current.selected);
                    if(protectedChange)SetStatus(EquipmentText("ロック中の装備を維持しました。","Locked equipment kept."));
                    if(state.operation==7)state.photoRows[state.candidatePreset->photo]=group;
                    UpdateClothingWeaponPreviewModels(actor);
                }
            }
        }
        if(state.operation!=10 && state.operation!=11)++state.revision;
    } catch(const std::exception& e){state.error=e.what();SetStatus(state.error);}
    state.wearingSeen.resize(state.rows.size());
    for(std::size_t n=0;n<state.history.current.selected.size();++n)
        if(state.history.current.selected[n])state.wearingSeen[n]=true;
    if(!state.closeRequested && (request==kOpenTryOnCustom || state.operation==6 || state.operation==9 || state.operation==13)) {
        std::vector<Item> first;
        for(auto n:state.visibleRows){if(first.size()==8)break;first.push_back(state.rows[n]);}
        WorldModel::Prime(first,state.session);
    }
    state.ready=true;
    {std::scoped_lock lock(randomTryOnMutex);tryOnCustom=std::move(state);}
    tryOnCustomPending=false;
}
bool ClothingEditorCaptureReady() {
    if(!clothingEditorInput)return true;
    if(!tryOnCustomVisible || tryOnCustomPending)return false;
    std::scoped_lock lock(randomTryOnMutex);
    return tryOnCustom.ready && !tryOnCustom.hoverPreview && !tryOnCustom.closeRequested && tryOnCustom.session==studioOpenSerial.load();
}
void OpenClothingEditor(bool samePlugin=false) {
    if(tryOnCustomPending || clothingEditorInput)return;
    {std::scoped_lock lock(randomTryOnMutex);tryOnCustom={};tryOnCustom.session=studioOpenSerial.load();tryOnCustom.actorID=studioActorID.load();tryOnCustom.addMissing=addMissing;
      if(samePlugin && randomTryOnOriginSession==studioOpenSerial.load())tryOnCustom.plugin=randomTryOnOrigin;}
    clothingEditorInput=true;tryOnCustomVisible=true;tryOnCustomPending=true;command=kOpenTryOnCustom;
}
void ClothingEditRequest(int op,std::size_t row=0) {
    if(tryOnCustomPending || command.load() || saveBusy)return;
    {std::scoped_lock lock(randomTryOnMutex);tryOnCustom.operation=op;tryOnCustom.action=row;if(op==9){tryOnCustom.includeWigs=editorIncludeWigs;tryOnCustom.wigSlots=editorWigSlots;tryOnCustom.excludeOfficial=editorExcludeOfficial;}}
    tryOnCustomPending=true;command=kChangeTryOnCustom;
}

void ClothingEditNameSearch(const std::string& query) {
    if(tryOnCustomPending || command.load() || saveBusy)return;
    {std::scoped_lock lock(randomTryOnMutex);tryOnCustom.operation=13;tryOnCustom.nameSearchQuery=query;tryOnCustom.nameSearchRaceOnly=editorRaceOnly;}
    tryOnCustomPending=true;command=kChangeTryOnCustom;
}

void ProcessTryOnInventory(unsigned request, RE::Actor* actor) {
    if (request != kPrepareTryOnItems && request != kAcquireTryOnItems && !tryOnInventoryPending) return;
    TryOnInventoryState state;
    std::string filter; bool exact{};
    { std::scoped_lock lock(randomTryOnMutex);
      state = tryOnInventory; filter = requestedPluginFilter; exact = requestedExactPlugin; }
    try {
        if (!actor || state.session != studioOpenSerial.load())
            throw std::runtime_error("Gallery session changed. Open the list again.");
        if (request == kPrepareTryOnItems) {
            auto* data = RE::TESDataHandler::GetSingleton();
            if (!data) throw std::runtime_error("Game data unavailable.");
            if (!exact) {
                const auto current = GetTransmogTryOnPreset(actor);
                if (current) {
                    std::scoped_lock lock(randomTryOnMutex);
                    if (randomTryOnOriginSession == state.session) {filter=randomTryOnOrigin; exact=true;}
                }
            }
            const auto query = RandomTryOn::LowerAscii(filter);
            if (!exact && query.empty()) throw std::runtime_error("Select one plugin from the dropdown first.");
            std::set<std::string> plugins;
            for (auto* armor : data->GetFormArray<RE::TESObjectARMO>()) {
                if (!armor || armor->IsDeleted() || armor->IsIgnored() ||
                    (armor->GetFormFlags() & RE::TESObjectARMO::RecordFlags::kNonPlayable)) continue;
                const auto* owner = FormOwner(data, armor->GetFormID());
                if (!owner || !armor->GetName() || !*armor->GetName()) continue;
                const auto name = std::string(owner->GetFilename());
                const auto* winner = armor->GetFile();
                const auto match = RandomTryOn::MatchEquipmentPlugin(name,
                    winner ? winner->GetFilename() : owner->GetFilename(), query, exact);
                if (match.empty()) continue;
                if (data->LookupForm(LocalFormID(armor->GetFormID()), owner->GetFilename()) != armor) continue;
                plugins.insert(match);
                state.rows.push_back({name, LocalFormID(armor->GetFormID()), armor->GetName(), "armor", {}, {}, {}});
            }
            if (plugins.size() != 1) throw std::runtime_error("Select one plugin from the dropdown first.");
            std::stable_sort(state.rows.begin(), state.rows.end(), [](const auto& a, const auto& b) {
                return RandomTryOn::LowerAscii(a.name) < RandomTryOn::LowerAscii(b.name);
            });
            state.plugin = *plugins.begin(); state.ready = true;
            SKSE::log::info("Equipment acquisition selection={} exact={} items={}", state.plugin, exact, state.rows.size());
        } else {
            if (request == kAcquireTryOnItems) {
                if (!state.ready || !state.error.empty() || state.obtaining || state.offset)
                    throw std::runtime_error("Open the list again before acquiring items.");
                state.obtaining = true;
            }
            if (state.obtaining) {
                const auto end = std::min(state.offset + 16, state.rows.size());
                while (state.offset < end) {
                    auto* form = ResolveItem(state.rows[state.offset]);
                    auto* armor = form ? form->As<RE::TESObjectARMO>() : nullptr;
                    if (!armor) throw std::runtime_error("Equipment is no longer available.");
                    actor->AddObjectToContainer(armor, nullptr, 1, nullptr);
                    ++state.offset;
                }
                if (state.offset == state.rows.size()) {
                    state.obtaining = false;
                    SetStatus((EquipmentText("装備を各1個取得しました：", "Acquired one of each item: ")) + std::to_string(state.offset));
                    SKSE::log::info("Random try-on inventory acquired plugin={} count={}", state.plugin, state.offset);
                }
            }
        }
    } catch (const std::exception& e) { state.ready = true; state.obtaining = false; state.error = e.what(); }
    const bool pending = state.obtaining;
    { std::scoped_lock lock(randomTryOnMutex); tryOnInventory = std::move(state); }
    tryOnInventoryPending = pending;
}


void ClothingEditSetChecked(std::size_t row,bool enabled) {
    if(tryOnCustomPending || command.load() || saveBusy)return;
    {std::scoped_lock lock(randomTryOnMutex);tryOnCustom.enabled=enabled;}
    ClothingEditRequest(8,row);
}
#include "ClothingEditorUI.inc"

void RenderTryOnInventoryDialog() {
    const auto display=UI::GetIO()->DisplaySize;
    const auto framebuffer=UI::GetIO()->DisplayFramebufferScale;
    const auto layout=ResolveLayoutSize({display.x,display.y},{framebuffer.x,framebuffer.y},ReadLayoutSurface());
    UI::SetNextWindowSize({layout.width*.48f,layout.height*.65f}, UI::ImGuiCond_Appearing);
    UI::SetNextWindowBgAlpha(1.f);
    if (UI::BeginPopupModal("装備を一括取得 / Acquire###tryOnInventory", nullptr, UI::ImGuiWindowFlags_NoSavedSettings)) {
        TryOnInventoryState state; { std::scoped_lock lock(randomTryOnMutex); state=tryOnInventory; }
        UI::TextWrapped("%s",state.plugin.c_str());
        UI::TextWrapped(EquipmentText("対象 %zu種類を各1個取得します。色違い・差分も含み、所持済みでも追加します。", "Acquire one of each of %zu items, including variants and items already owned."), state.rows.size());
        if (!state.error.empty()) UI::TextWrapped("%s",state.error.c_str());
        if (!state.ready) UI::TextUnformatted(EquipmentText("取得中…", "Loading..."));
        UI::BeginChild("AcquisitionList", {0,-UI::GetFrameHeightWithSpacing()*3});
        for (const auto& item : state.rows) UI::TextUnformatted(item.name.c_str());
        UI::EndChild();
        UI::Text("%zu / %zu",state.offset,state.rows.size());
        UI::BeginDisabled(tryOnInventoryPending || !state.ready || !state.error.empty() || state.offset || state.rows.empty());
        if (UI::Button(EquipmentText("各1個をインベントリへ追加", "Add one of each to inventory"))) {
            tryOnInventoryPending=true; command=kAcquireTryOnItems;
        }
        UI::EndDisabled(); UI::SameLine();
        UI::BeginDisabled(tryOnInventoryPending);
        if (UI::Button(EquipmentText("閉じる", "Close"))) UI::CloseCurrentPopup();
        UI::EndDisabled(); UI::EndPopup();
    }
}
