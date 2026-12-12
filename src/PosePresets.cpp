#include "PCH.h"
#include "PosePresets.h"
#include "PoseRandom.h"
#include "PoseSwitchGate.h"
#include "PoseTrash.h"
#include <fstream>
#include <set>
#include <RE/H/hkbBehaviorGraph.h>
#include <RE/H/hkbClipGenerator.h>
#include <RE/H/hkbCharacterSetup.h>
#include <RE/H/hkbCharacterData.h>
#include <RE/H/hkbCharacterStringData.h>
namespace Gallery::PosePresets {
namespace {
std::mutex mutex;
Snapshot view;
std::vector<Entry> catalog;
RandomPools randomPools;std::optional<Entry> lastBrowse;bool randomPlayback{};
struct Command {Action action;std::optional<Entry> entry;std::string name;std::vector<Entry> entries;};
std::optional<Command> pending;
std::atomic<bool> busy{};
RE::ActorHandle owner;
std::uint32_t ownerCell{};
std::optional<Entry> playing;
ULONGLONG began{};
bool resumeFreeze{};
bool stopping{};
struct SwitchRequest {Entry next,previous;RE::ActorHandle actor;std::uint32_t cell{};bool random{};ULONGLONG started{};};
std::optional<SwitchRequest> switching;
RE::ActorHandle photoActor;
std::uint32_t photoCell{};
bool photoRegistration{};
std::vector<std::string> retiredPhotos;
const std::filesystem::path bank="Data/SKSE/Plugins/OutfitGallery/PosePresets.json";
const std::filesystem::path animations="Data/meshes/actors/character/animations";

std::vector<std::string> Clips(RE::Actor* actor,std::vector<Reference>* references=nullptr,std::string* tableStatus=nullptr) {
    std::set<std::string> paths;
    if(references)references->clear();
    if(tableStatus)*tableStatus="no active clip graph";
    RE::BSAnimationGraphManagerPtr manager;
    if(!actor || !actor->Get3D() || !actor->GetAnimationGraphManager(manager) || !manager)return {};
    // Use CommonLib's runtime accessor and its graph update lock. No OAR hooks,
    // API, code, guessed engine addresses or retained Havok pointers.
    RE::BSSpinLockGuard guard(manager->GetRuntimeData().updateLock);
    const auto index=manager->GetRuntimeData().activeGraph;
    if(index>=manager->graphs.size() || !manager->graphs[index])return {};
    auto* graph=manager->graphs[index]->behaviorGraph;
    if(!graph || !graph->activeNodes || graph->activeNodes->size()>8192)return {};
    // Only read the declared string-table field if the runtime objects have the
    // expected CommonLib vtables. A missing/unrecognized table stays diagnostic;
    // do not search other memory offsets or infer a path from a basename.
    const RE::hkbCharacterStringData* strings=nullptr;
    if(references) {
        if(tableStatus)*tableStatus="character setup missing or unrecognized";
        const auto& character=manager->graphs[index]->characterInstance;
        const auto* setup=character.setup.get();
        if(setup && *reinterpret_cast<const std::uintptr_t*>(setup)==REL::Relocation<std::uintptr_t>(RE::VTABLE_hkbCharacterSetup[0]).address()) {
            if(tableStatus)*tableStatus="character data missing or unrecognized";
            const auto* data=setup->data.get();
            if(data && *reinterpret_cast<const std::uintptr_t*>(data)==REL::Relocation<std::uintptr_t>(RE::VTABLE_hkbCharacterData[0]).address()) {
                if(tableStatus)*tableStatus="declared character string table missing, unrecognized or oversized";
                const auto* candidate=data->stringData.get();
                if(candidate && *reinterpret_cast<const std::uintptr_t*>(candidate)==REL::Relocation<std::uintptr_t>(RE::VTABLE_hkbCharacterStringData[0]).address() && candidate->animationNames.size()<=262144) {
                    strings=candidate;
                    if(tableStatus)*tableStatus="recognized character string table; entries="+std::to_string(candidate->animationNames.size());
                }
            }
        }
    }
    const auto clipVtable=REL::Relocation<std::uintptr_t>(RE::VTABLE_hkbClipGenerator[0]).address();
    for(const auto& info:*graph->activeNodes) {
        auto* node=info.nodeClone;
        if(!node || *reinterpret_cast<const std::uintptr_t*>(node)!=clipVtable)continue;
        const auto* clip=static_cast<const RE::hkbClipGenerator*>(node);
        const auto* name=clip->animationName.c_str();
        if(name && *name) {auto path=Normalize(name);if(ValidPath(path) && path.ends_with(".hkx"))paths.insert(std::move(path));}
        if(references) {
            Reference row;
            row.original=name?Normalize(name):std::string{};
            const auto* clipName=clip->name.c_str();row.clip=clipName?clipName:"";
            row.index=clip->animationBindingIndex;
            row.loaded=clip->animationControl && clip->animationControl->binding && clip->animationControl->binding->animation;
            if(strings) {
                const auto* project=strings->name.c_str();row.project=project?project:"";
                if(row.index<static_cast<std::uint32_t>(strings->animationNames.size())) {
                    const auto* path=strings->animationNames[row.index].c_str();
                    row.path=path?Normalize(path):std::string{};
                    row.status=ClassifyReference(row.original,row.path,row.loaded);
                }else row.status=ReferenceStatus::IndexOutOfRange;
            }
            references->push_back(std::move(row));
        }
    }
    return {paths.begin(),paths.end()};
}
void Inspect(RE::Actor* actor) {
    std::string tableStatus;
    view.clips=Clips(actor,&view.references,&tableStatus);view.current.clear();
    for(const auto& path:view.clips)if(auto entry=Match(catalog,path))view.current.push_back(*entry);
    SKSE::log::info("OG-POSE inspect actor={:08X} clips={} basicMatches={}",actor?actor->GetFormID():0,view.clips.size(),view.current.size());
    for(const auto& path:view.clips)SKSE::log::info("OG-POSE clip {}",path);
    SKSE::log::info("OG-POSE-REFERENCE table={}",tableStatus);
    for(const auto& row:view.references)SKSE::log::info("OG-POSE-REFERENCE project={} clip={} index={} loaded={} original={} reference={} status={}",row.project,row.clip,row.index,row.loaded,row.original,row.path,ReferenceStatusText(row.status));
}
bool Contains(const std::vector<std::string>& clips,const Entry& entry) {
    return std::find(clips.begin(),clips.end(),entry.path)!=clips.end();
}
bool OwnerMatches(RE::Actor* actor) {
    return actor && actor->GetParentCell() && actor->GetParentCell()->GetFormID()==ownerCell && playing && Contains(Clips(actor),*playing);
}
void StopOwned() {
    if(auto actor=owner.get();actor && OwnerMatches(actor.get()))actor->NotifyAnimationGraph(RE::BSFixedString("IdleForceDefaultState"));
    switching.reset();owner.reset();ownerCell=0;playing.reset();began=0;view.owned=false;view.playingPoseName.clear();randomPlayback=false;
}
void DispatchPose(RE::Actor* actor,const Entry& entry,bool random) {
    SKSE::log::info("OG-POSE-SWITCH1 phase=dispatch actor={:08X} source={} event={} path={} random={}",actor->GetFormID(),entry.source,entry.event,entry.path,random);
    const bool accepted=actor->NotifyAnimationGraph(RE::BSFixedString(entry.event));
    SKSE::log::info("OG-POSE-SWITCH1 phase=dispatch-result event={} accepted={}",entry.event,accepted);
    if(!accepted)throw std::runtime_error("The animation graph rejected this pose.");
    owner=actor->CreateRefHandle();ownerCell=actor->GetParentCell()?actor->GetParentCell()->GetFormID():0;playing=entry;began=GetTickCount64();
    randomPlayback=random;view.playingPoseName=entry.name;lastBrowse=entry;
    if(random){SKSE::log::info("OG-POSE-RANDOM1 source={} event={} path={}",entry.source,entry.event,entry.path);}
}
void SaveBank(const std::vector<Entry>& next) {
    if(!view.writable)throw std::runtime_error("Pose preset file is read-only after a load error.");
    std::filesystem::create_directories(bank.parent_path());auto temp=bank;temp+=".tmp";
    {std::ofstream out(temp,std::ios::binary|std::ios::trunc);out<<Encode(next).dump(2)<<'\n';out.flush();if(!out)throw std::runtime_error("Could not write pose presets.");}
    if(!MoveFileExW(temp.c_str(),bank.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))throw std::runtime_error("Could not replace pose presets.");
    view.saved=next;
}
void CancelPhotoLocked(){view.photo.reset();photoActor.reset();photoCell=0;photoRegistration=false;}
void RetirePhoto(const std::string& name) {
    if(ValidPhoto(name) && std::none_of(view.saved.begin(),view.saved.end(),[&](const auto& e){return e.photo==name;}))retiredPhotos.push_back(name);
}
}
void Initialize() {
    std::scoped_lock lock(mutex);catalog.clear();switching.reset();randomPools.clear();lastBrowse.reset();randomPlayback=false;view={};
    try {
        if(std::filesystem::exists(bank)) {
            if(std::filesystem::file_size(bank)>256*1024)throw std::runtime_error("Pose preset file too large.");
            std::ifstream in(bank,std::ios::binary);nlohmann::json data;in>>data;view.saved=Decode(data);
        }
    }catch(const std::exception& e){view.writable=false;view.message=e.what();SKSE::log::warn("OG-POSE bank {}",e.what());}
    try {
        std::error_code ec;
        if(std::filesystem::exists(animations,ec)) {
            std::filesystem::recursive_directory_iterator it(animations,std::filesystem::directory_options::skip_permission_denied,ec),end;
            std::size_t files=0;
            for(;it!=end && !ec && files<1024 && catalog.size()<100000;it.increment(ec)) {
                if(it->is_directory(ec)) {
                    auto name=Normalize(it->path().filename().string());
                    if(it.depth()>=2 || name=="openanimationreplacer" || name=="dynamicanimationreplacer")it.disable_recursion_pending();
                    continue;
                }
                const auto name=Normalize(it->path().filename().string());
                if(!name.starts_with("fnis_") || !name.ends_with("_list.txt") || it->file_size(ec)>2*1024*1024)continue;
                ++files;
                const auto relative=it->path().lexically_relative(animations);
                std::ifstream input(it->path());std::string line;
                for(std::size_t n=0;n<50000 && std::getline(input,line) && catalog.size()<100000;++n)
                    if(auto entry=ParseBasic(line,relative.parent_path().generic_string(),relative.generic_string()))catalog.push_back(std::move(*entry));
            }
            if(ec)SKSE::log::warn("OG-POSE catalog scan {}",ec.message());
        }
    }catch(const std::exception& e){SKSE::log::warn("OG-POSE catalog {}",e.what());}
    randomPools=BuildRandomPools(catalog,[](const Entry& e){std::error_code error;return std::filesystem::is_regular_file(animations/std::filesystem::path(e.path),error);});
    for(const auto& [source,rows]:randomPools)view.randomSources.push_back({source,rows.size()});
    SKSE::log::info("OG-POSE-RANDOM1 sources={}",view.randomSources.size());
    SKSE::log::info("OG-POSE basic catalog entries={}; independent Gallery implementation; no OAR dependency",catalog.size());
}
void Request(Action action,std::size_t index,std::string name) {
    std::scoped_lock lock(mutex);if(pending || busy.load())return;
    std::optional<Entry> entry;
    const auto& rows=view.saved;
    if(action==Action::Play || action==Action::Delete || action==Action::Photo) {
        if(index>=rows.size())return;entry=rows[index];
    }
    pending=Command{action,entry,std::move(name)};busy=true;
}
void RequestDeleteBatch(std::vector<Entry> approved){
    std::scoped_lock lock(mutex);if(pending || busy.load() || approved.empty() || approved.size()>MaxPresets)return;
    pending=Command{Action::DeleteBatch,{}, {},std::move(approved)};busy=true;
}
Snapshot Read(){std::scoped_lock lock(mutex);auto copy=view;copy.busy=busy;return copy;}
bool Busy(){return busy.load();}
void CommitPhoto(const Entry& target,const std::string& photo) {
    std::scoped_lock lock(mutex);
    if(!ValidPhoto(photo) || !view.photo || !SamePose(target,*view.photo))throw std::runtime_error("Pose photo request expired.");
    const bool registration=photoRegistration;
    const auto found=std::find_if(view.saved.begin(),view.saved.end(),[&](const auto& e){return SamePose(e,target);});
    const auto old=found!=view.saved.end()?found->photo:std::string{};
    SaveBank(WithPhoto(view.saved,target,photo,registration));
    RetirePhoto(old);CancelPhotoLocked();busy=false;view.message=registration?"Pose registered with photo.":"Pose photo saved.";
}
void CancelPhoto(std::string reason){std::scoped_lock lock(mutex);CancelPhotoLocked();busy=began!=0 || switching.has_value() || pending.has_value();if(!reason.empty())view.message=std::move(reason);}
std::vector<std::string> TakeRetiredPhotos(){std::scoped_lock lock(mutex);auto names=std::move(retiredPhotos);retiredPhotos.clear();return names;}
void Close() {
    std::scoped_lock lock(mutex);pending.reset();CancelPhotoLocked();StopOwned();stopping=false;resumeFreeze=false;busy=false;view.playingPoseName.clear();view.current.clear();view.clips.clear();view.references.clear();
}
void Tick(RE::Actor* actor,bool& frozen,PhotoPause& pause,bool blocked) {
    std::scoped_lock lock(mutex);
    if(!actor || actor->IsDead() || !actor->Get3D() || actor->IsInCombat()) {
        pending.reset();CancelPhotoLocked();StopOwned();stopping=false;if(resumeFreeze && !frozen)pause.Toggle(frozen);resumeFreeze=false;busy=false;return;
    }
    if(playing && owner.get().get()!=actor) {StopOwned();began=0;stopping=false;busy=false;if(resumeFreeze && !frozen)pause.Toggle(frozen);resumeFreeze=false;}
    if(switching) {
        const auto request=*switching;const auto elapsed=GetTickCount64()-request.started;
        const bool valid=request.actor.get().get()==actor && actor->GetParentCell() && actor->GetParentCell()->GetFormID()==request.cell &&
            !blocked && !actor->IsOnMount() && !actor->AsActorState()->IsSwimming() && actor->AsActorState()->GetSitSleepState()==RE::SIT_SLEEP_STATE::kNormal && (!frozen || pause.Owns());
        const bool previousActive=elapsed<120 || Contains(Clips(actor),request.previous);
        const auto step=CheckSwitch(elapsed,valid,previousActive);
        if(step==SwitchStep::Waiting)return;
        switching.reset();
        SKSE::log::info("OG-POSE-SWITCH1 phase=wait-end elapsed={} valid={} previousActive={} dispatch={} event={}",elapsed,valid,previousActive,step==SwitchStep::Dispatch,request.next.event);
        if(step==SwitchStep::Dispatch) {
            StopOwned(); // The old clip is gone: no second reset event is sent.
            try {DispatchPose(actor,request.next,request.random);}
            catch(const std::exception& e){view.message=e.what();SKSE::log::warn("OG-POSE {}",e.what());}
        }else {view.owned=OwnerMatches(actor);view.message="Pose switch cancelled before playback.";}
        if(!began){if(resumeFreeze && !frozen)pause.Toggle(frozen);resumeFreeze=false;}
        busy=began!=0;return;
    }
    if(view.photo) {
        if(photoActor.get().get()!=actor || !actor->GetParentCell() || actor->GetParentCell()->GetFormID()!=photoCell || !Contains(Clips(actor),*view.photo)) {
            CancelPhotoLocked();busy=false;view.message="The pose changed. Photo cancelled.";
        }
        return;
    }
    if(began) {
        const auto now=GetTickCount64();
        if(stopping && CheckStop(now-began,playing && Contains(Clips(actor),*playing))==StopResult::Stopped) {
            StopOwned();stopping=false;began=0;view.message="Gallery pose stopped.";
        } else if(stopping && now-began>=2500) {
            stopping=false;began=0;view.owned=OwnerMatches(actor);view.message="Could not confirm pose stop. Try stopping it again.";
        } else if(!stopping && now-began>=500 && playing && Contains(Clips(actor),*playing)) {
            SKSE::log::info("OG-POSE-SWITCH1 phase=confirmed event={} path={} elapsed={}",playing->event,playing->path,now-began);
            began=0;view.owned=true;view.message=randomPlayback?"Random pose is playing. Register it if you like.":"Saved pose is playing.";
        } else if(now-began>2500) {
            StopOwned();stopping=false;view.message="Could not confirm the saved animation. Use the pose mod to check or stop it.";
        }
        if(!began){if(resumeFreeze && !frozen)pause.Toggle(frozen);resumeFreeze=false;busy=false;Inspect(actor);}
        return;
    }
    if(blocked) {pending.reset();busy=false;return;}
    if(!pending)return;
    auto request=std::move(*pending);pending.reset();
    try {
        switch(request.action) {
        case Action::Inspect:
            Inspect(actor);view.message=view.current.empty()?"No supported basic pose detected. See the clip list below.":"Current pose detected. Register it to reuse it.";break;
        case Action::Save: {
            Inspect(actor);
            if(!view.writable)throw std::runtime_error("Pose preset file is read-only after a load error.");
            view.photo=RegistrationCandidate(view.saved,view.current);
            photoRegistration=true;photoActor=actor->CreateRefHandle();photoCell=actor->GetParentCell()?actor->GetParentCell()->GetFormID():0;
            view.message="Taking pose photo...";break;
        }
        case Action::DeleteBatch:
        case Action::Delete: {
            const bool batch=request.action==Action::DeleteBatch;
            const auto plan=PlanDelete(view.saved,batch?request.entries:std::vector<Entry>{*request.entry});
            if(plan.saved!=view.saved){SaveBank(plan.saved);for(const auto& photo:plan.photos)RetirePhoto(photo);}
            view.message=batch?"Pose trash emptied.":"Pose preset deleted.";break;
        }
        case Action::Previous:
        case Action::Next:
        case Action::Random:
        case Action::Play: {
            if(actor->IsOnMount() || actor->AsActorState()->IsSwimming() || actor->AsActorState()->GetSitSleepState()!=RE::SIT_SLEEP_STATE::kNormal)throw std::runtime_error("Leave furniture, mounts and swimming before changing poses.");
            const bool random=request.action==Action::Random;
            static std::mt19937_64 engine{std::random_device{}()};
            const auto entry=random?PickRandom(randomPools,request.name,lastBrowse,engine):
                request.action==Action::Previous?PickSequential(randomPools,request.name,lastBrowse,-1):
                request.action==Action::Next?PickSequential(randomPools,request.name,lastBrowse,1):*request.entry;
            if(request.action!=Action::Play)SKSE::log::info("OG-POSE-BROWSE1 action={} scope={} event={} path={}",static_cast<unsigned>(request.action),request.name.empty()?"ALL":request.name,entry.event,entry.path);
            const auto match=Match(catalog,entry.path);
            if(!match || match->event!=entry.event || match->source!=entry.source || !std::filesystem::exists(animations/std::filesystem::path(entry.path)))throw std::runtime_error("Required pose data is missing or changed.");
            if(frozen && !pause.Owns())throw std::runtime_error("Resume the external pause before changing poses.");
            const bool resetNeeded=OwnerMatches(actor);
            resumeFreeze=pause.Owns();pause.Release(frozen);
            if(resetNeeded) {
                const bool resetAccepted=actor->NotifyAnimationGraph(RE::BSFixedString("IdleForceDefaultState"));
                switching=SwitchRequest{entry,*playing,actor->CreateRefHandle(),ownerCell,random,GetTickCount64()};
                SKSE::log::info("OG-POSE-SWITCH1 phase=reset event={} previous={} source={} path={} resetAccepted={}",entry.event,playing->event,entry.source,entry.path,resetAccepted);
            }else {
                StopOwned();DispatchPose(actor,entry,random);
            }
            view.message="Changing pose...";break;
        }
        case Action::Stop:
            view.playingPoseName.clear();
            if(frozen && !pause.Owns())throw std::runtime_error("Resume the external pause before changing poses.");
            resumeFreeze=pause.Owns();pause.Release(frozen);
            if(OwnerMatches(actor))actor->NotifyAnimationGraph(RE::BSFixedString("IdleForceDefaultState"));
            stopping=true;began=GetTickCount64();view.message="Changing pose...";break;
        case Action::Photo:
            Inspect(actor);
            if(!view.writable)throw std::runtime_error("Pose preset file is read-only after a load error.");
            if(!Contains(view.clips,*request.entry))throw std::runtime_error("Play this pose before taking its photo.");
            view.photo=*request.entry;photoRegistration=false;photoActor=actor->CreateRefHandle();photoCell=actor->GetParentCell()?actor->GetParentCell()->GetFormID():0;
            view.message="Taking pose photo...";break;
        }
    }catch(const std::exception& e){view.message=e.what();SKSE::log::warn("OG-POSE {}",e.what());if(resumeFreeze && !frozen)pause.Toggle(frozen);resumeFreeze=false;}
    busy=began!=0 || switching.has_value() || view.photo.has_value();
}
}
