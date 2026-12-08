#include "FollowerAutoAssignments.h"
#include "FormIdentityPolicy.h"
#include <cassert>
#include <atomic>
#include <mutex>
#include <set>
#include <optional>
#include <memory>
namespace RE {
unsigned lookupCount{};
struct TESForm {
    std::uint32_t id{};virtual ~TESForm()=default;
    auto GetFormID() const{return id;}
    template<class T> static T* LookupByID(std::uint32_t id);
};
struct NPC:TESForm {};
struct Actor:TESForm {
    NPC* base{};bool loaded=true,following=true,disabled{},deleted{};std::string name="Follower";
    NPC* GetActorBase(){return base;}void* Get3D(){return loaded?this:nullptr;}
    bool IsDisabled(){return disabled;}bool IsDeleted(){return deleted;}
    bool HasKeywordString(const char*){return true;}const char* GetName(){return name.c_str();}
};
Actor* player{};
struct PlayerCharacter {static Actor* GetSingleton(){return player;}};
struct UI {
    bool paused{};std::set<std::string> menus;
    static UI* GetSingleton(){static UI ui;return &ui;}
    bool GameIsPaused(){return paused;}bool IsMenuOpen(const char* name){return menus.contains(name);}
};
struct File {std::string name;std::string_view GetFilename() const{return name;}};
struct TESDataHandler {
    std::map<unsigned,File> full,light;
    std::map<std::string,TESForm*> forms;
    static TESDataHandler* GetSingleton(){static TESDataHandler data;return &data;}
    const File* LookupLoadedModByIndex(unsigned id){return full.contains(id)?&full.at(id):nullptr;}
    const File* LookupLoadedLightModByIndex(unsigned id){return light.contains(id)?&light.at(id):nullptr;}
    TESForm* LookupForm(std::uint32_t local,std::string_view plugin){
        ++lookupCount;
        const auto key=Gallery::FollowerAssignments::Key({std::string(plugin),local});return forms.contains(key)?forms.at(key):nullptr;
    }
    template<class T>T* LookupForm(std::uint32_t local,std::string_view plugin){return dynamic_cast<T*>(LookupForm(local,plugin));}
};
template<class T>T* TESForm::LookupByID(std::uint32_t id) {
    ++lookupCount;
    for(const auto& [key,f]:TESDataHandler::GetSingleton()->forms)if(f->id==id)return dynamic_cast<T*>(f);
    return nullptr;
}
}
namespace SKSE::log {template<class... T>void info(const char*,T&&...){}template<class... T>void error(const char*,T&&...) {}}
namespace Gallery {
struct FollowerAutoEntry {AutoOutfitSettings settings;std::string name,status;unsigned revision{};std::optional<bool> deferredMode;};
std::mutex followerAutoMutex;
std::map<std::uint32_t,FollowerAutoEntry> followerAutos;
std::map<std::uint32_t,std::optional<FollowerAutoEntry>> followerSharedPending;
std::set<std::uint32_t> followerSharedRemoved;
std::atomic<bool> followerAutoAny{},followerSharedWork{true},followerSharedReset{true};
bool active{},saveBusy{},transmogAvailable=true;
std::map<std::uint32_t,bool> modes;
std::map<std::uint32_t,bool> pendingModes;
std::vector<std::string> statuses;
bool FollowerTransmogMode(std::uint32_t id){return modes[id];}
bool FollowerTransmogModeForBackup(std::uint32_t id){return pendingModes.contains(id)?pendingModes.at(id):FollowerTransmogMode(id);}
bool TransmogAvailable(){return transmogAvailable;}
void SetFollowerTransmogMode(RE::Actor* actor,bool mode){assert(actor!=RE::player);modes[actor->id]=mode;}
bool IsCurrentOutfitFollower(RE::Actor* actor){return actor!=RE::player && actor->following;}
void SetStatus(const std::string& text){statuses.push_back(text);}
#include "FollowerAutoAssignments.inc"
}
int main() {
    using namespace Gallery;
    namespace FA=FollowerAssignments;
    auto fail=[](auto fn){bool failed{};try{fn();}catch(const std::exception&){failed=true;}assert(failed);};
    const auto start=std::filesystem::current_path();
    const auto fixture=start/("FollowerAssignmentsTest-"+std::to_string(GetCurrentProcessId()));
    std::filesystem::create_directories(fixture);std::filesystem::current_path(fixture);
    RE::Actor player,actor,clone;RE::NPC base,otherBase;
    player.id=0x14;RE::player=&player;
    base.id=0x05000800;actor.id=0x05000801;actor.base=&base;
    otherBase.id=0x05000802;clone.id=0x05000803;clone.base=&base;clone.name=actor.name;
    auto* data=RE::TESDataHandler::GetSingleton();data->full[5]={"Follower.esp"};
    data->forms={{FA::Key({"Follower.esp",0x800}),&base},{FA::Key({"Follower.esp",0x801}),&actor},
        {FA::Key({"Follower.esp",0x802}),&otherBase},{FA::Key({"Follower.esp",0x803}),&clone}};
    AutoOutfitSettings old;old.enabled=true;old.slots[1]="town-old.png";old.slots[2]="home.png";
    auto latest=old;latest.slots[1]="town-new.png";latest.slots[4]="combat.png";
    auto queue=[&](const AutoOutfitSettings& settings){FollowerAutoEntry e;e.settings=settings;e.name=actor.name;followerAutos[actor.id]=e;followerSharedPending[actor.id]=e;};
    auto fresh=[&]{followerAutos.clear();followerSharedPending.clear();followerSharedRemoved.clear();followerSharedReset=true;followerAutoAny=false;modes.clear();};
    // One-time migration from an existing game save; all assignments survive.
    followerAutos[actor.id].settings=old;followerAutos[actor.id].name=actor.name;pendingModes[actor.id]=true;
    MaintainSharedFollowerAssignments(1000);
    auto profiles=FA::Read(followerAssignmentsFile);const auto key=FA::Key({"Follower.esp",0x801});
    assert(profiles.size()==1 && profiles.at(key).settings.slots[2]=="home.png");
    assert(profiles.at(key).actor.base.localID==0x800);
    assert(profiles.at(key).appearanceOnly);pendingModes.clear();
    // Recover an old blank name while disabled/unloaded, without changing the
    // current save's settings or the shared assignment's enabled state.
    followerAutos.at(actor.id).name.clear();followerAutos.at(actor.id).settings.enabled=false;actor.loaded=false;
    MaintainSharedFollowerAssignments(1500,true);
    assert(followerAutos.at(actor.id).name==actor.name && !followerAutos.at(actor.id).settings.enabled);
    assert(FA::Read(followerAssignmentsFile).at(key).settings.enabled);
    const auto liveName=actor.name;actor.name.clear();followerAutos.at(actor.id).name.clear();
    MaintainSharedFollowerAssignments(1600,true);assert(followerAutos.at(actor.id).name==liveName);
    actor.name=liveName;actor.loaded=true;
    queue(latest);modes[actor.id]=true;MaintainSharedFollowerAssignments(2000);
    const auto saved=FA::Read(followerAssignmentsFile);
    assert(saved.at(key).settings.slots[1]=="town-new.png" && saved.at(key).appearanceOnly);
    // An idle timer pass performs no disabled/saved actor lookups or settings migration.
    RE::lookupCount=0;MaintainSharedFollowerAssignments(2500);MaintainSharedFollowerAssignments(8000);
    assert(RE::lookupCount==0);
    // Old co-save takes priority locally, and must not overwrite the latest shared copy.
    fresh();followerAutos[actor.id].settings=old;MaintainSharedFollowerAssignments(3000);
    assert(followerAutos.at(actor.id).settings.slots[1]=="town-old.png");
    assert(FA::Read(followerAssignmentsFile).at(key).settings.slots[1]=="town-new.png");
    // New game, different load order, same stable reference and NPC base.
    fresh();data->full.clear();data->full[9]={"FOLLOWER.ESP"};
    actor.id=0x09000801;base.id=0x09000800;clone.id=0x09000803;otherBase.id=0x09000802;
    actor.following=false;MaintainSharedFollowerAssignments(4000);assert(followerAutos.empty());
    actor.following=true;actor.loaded=false;MaintainSharedFollowerAssignments(10000);assert(followerAutos.empty());
    actor.loaded=true;MaintainSharedFollowerAssignments(16000);
    assert(followerAutos.size()==1 && followerAutos.contains(actor.id) && !followerAutos.contains(clone.id));
    assert(followerAutos.at(actor.id).settings.slots==latest.slots && modes.at(actor.id));
    // Opening the gallery can restore before the normal scan deadline; never
    // replace a target's settings while its gallery is already active.
    fresh();active=true;MaintainSharedFollowerAssignments(16100,true);assert(followerAutos.empty());
    active=false;followerSharedScanDue=999999;MaintainSharedFollowerAssignments(16200,true);assert(followerAutos.contains(actor.id));
    // No identity match on name or base alone; reject a changed NPC base.
    fresh();actor.base=&otherBase;MaintainSharedFollowerAssignments(20000);assert(followerAutos.empty());actor.base=&base;
    // Missing plugin must not bind the profile to another loaded reference.
    fresh();data->forms.erase(key);MaintainSharedFollowerAssignments(21000);assert(followerAutos.empty());data->forms[key]=&actor;
    // Saved configurations and enabled capacity are separate.
    fresh();followerAutos[1].settings.enabled=true;followerAutos[2].settings.enabled=true;MaintainSharedFollowerAssignments(22000);assert(followerAutos.contains(actor.id) && !followerAutos.at(actor.id).settings.enabled);
    assert(!FA::CanRestore(true,false,0) && !FA::CanRestore(false,true,0) && FA::CanRestore(false,false,2) && !FA::CanRestore(false,false,256));
    // Restoring a transmog profile waits until that integration is available.
    fresh();transmogAvailable=false;MaintainSharedFollowerAssignments(23000);assert(followerAutos.empty());
    transmogAvailable=true;MaintainSharedFollowerAssignments(29000);assert(followerAutos.contains(actor.id));
    // A failed atomic replacement leaves both the original file and cache intact.
    auto blocked=latest;blocked.slots[1]="retry.png";queue(blocked);
    auto tmp=followerAssignmentsFile;tmp+=L".tmp";std::filesystem::create_directory(tmp);
    MaintainSharedFollowerAssignments(30000);
    assert(followerSharedPending.contains(actor.id) && FA::Read(followerAssignmentsFile).at(key).settings.slots[1]=="town-new.png");
    std::filesystem::remove(tmp);MaintainSharedFollowerAssignments(31000);
    assert(followerSharedPending.empty() && FA::Read(followerAssignmentsFile).at(key).settings.slots[1]=="retry.png");
    fail([&]{FA::Write(followerAssignmentsFile,saved,[](const auto&,const auto&){return false;});});
    assert(FA::Read(followerAssignmentsFile).at(key).settings.slots[1]=="retry.png");std::filesystem::remove(tmp);
    // Explicit removal erases the shared default; it cannot immediately reappear.
    followerAutos.erase(actor.id);followerSharedPending[actor.id]=std::nullopt;followerSharedRemoved.insert(actor.id);
    MaintainSharedFollowerAssignments(37000);assert(!FA::Read(followerAssignmentsFile).contains(key) && followerAutos.empty());
    // ESL load-order indices also change independently of the local identity.
    fresh();data->light[0x123]={"LightFollower.esl"};actor.id=0xFE123801;base.id=0xFE123800;
    const auto lightKey=FA::Key({"LightFollower.esl",0x801});
    data->forms[lightKey]=&actor;data->forms[FA::Key({"LightFollower.esl",0x800})]=&base;
    queue(latest);MaintainSharedFollowerAssignments(37100);
    assert(FA::Read(followerAssignmentsFile).at(lightKey).actor.reference.localID==0x801);
    fresh();data->light.clear();data->light[0x234]={"LightFollower.esl"};actor.id=0xFE234801;base.id=0xFE234800;
    MaintainSharedFollowerAssignments(37200);assert(followerAutos.contains(actor.id));
    followerAutos.erase(actor.id);followerSharedPending[actor.id]=std::nullopt;followerSharedRemoved.insert(actor.id);
    MaintainSharedFollowerAssignments(37300);assert(FA::Read(followerAssignmentsFile).empty());
    // Runtime-spawned actors remain co-save-only, never guessed by name/base.
    actor.id=0xFF000123;queue(latest);MaintainSharedFollowerAssignments(38000);
    assert(FA::Read(followerAssignmentsFile).empty() && followerAutos.contains(actor.id));
    assert(!SharedFollowerIdentity(&actor) && !SharedFollowerIdentity(&player));
    // Codec rejects duplicate identities, paths, invalid IDs/settings and future schemas.
    auto json=nlohmann::json::parse(FA::Encode(saved));
    auto named=saved;named.at(key).name=FA::DisplayName(std::string(255,'x')+"同行者");
    assert(FA::Decode(FA::Encode(named)).at(key).name==std::string(255,'x'));
    named.at(key).name=FA::DisplayName(std::string(256,static_cast<char>(0xFF)));
    assert(FA::Decode(FA::Encode(named)).at(key).name.size()<=256);
    auto broken=json;broken["followers"].push_back(broken["followers"][0]);fail([&]{FA::Decode(broken.dump());});
    broken=json;broken["followers"][0]["reference"]["plugin"]="../Follower.esp";fail([&]{FA::Decode(broken.dump());});
    broken=json;broken["followers"][0]["reference"]["localID"]=0xFF000123;fail([&]{FA::Decode(broken.dump());});
    broken=json;broken["followers"][0]["settings"]["delay"]=999;fail([&]{FA::Decode(broken.dump());});
    broken=json;broken["followers"][0]["settings"]["slots"][1]="../bad.png";fail([&]{FA::Decode(broken.dump());});
    fail([&]{FA::Decode(std::string(FA::MaxBytes+1,' '));});
    broken=json;broken["schema"]=2;fail([&]{FA::Decode(broken.dump());});
    assert(!FA::Valid({{"Skyrim.esm",0x14},{"Follower.esp",0x800}}));
    // All 256 OFF configurations restore without loading/accompanying their actors.
    // No runtime outfit processing is armed by storing them.
    fresh();FA::Profiles many;std::vector<std::unique_ptr<RE::Actor>> stored;
    for(unsigned i=0;i<256;++i) {
        auto a=std::make_unique<RE::Actor>();a->id=0xFE234900+i;a->base=&base;a->loaded=false;a->following=false;a->name="Stored "+std::to_string(i);
        FA::Identity identity{{"LightFollower.esl",0x900+i},{"LightFollower.esl",0x800}};
        AutoOutfitSettings settings;settings.slots[0]="stored"+std::to_string(i)+".png";
        const auto k=FA::Key(identity.reference);many[k]={identity,a->name,settings,false};data->forms[k]=a.get();stored.push_back(std::move(a));
    }
    FA::Write(followerAssignmentsFile,many);followerSharedLoaded=false;
    MaintainSharedFollowerAssignments(38500);
    assert(followerAutos.size()==256 && !followerAutoAny && !followerSharedWork);
    assert(modes.empty());for(const auto& [id,e]:followerAutos)assert(e.deferredMode.has_value());
    for(const auto& a:stored)assert(followerAutos.at(a->id).settings.slots[0]==many.at(FA::Key({"LightFollower.esl",a->id&0xFFF})).settings.slots[0]);
    RE::lookupCount=0;MaintainSharedFollowerAssignments(60000);assert(RE::lookupCount==0);
    stored[0]->loaded=true;stored[0]->following=true;
    MaintainSharedFollowerAssignments(60001,true);
    assert(modes.contains(stored[0]->id) && !followerAutos.at(stored[0]->id).deferredMode.has_value());
    assert(followerAutos.at(stored[1]->id).deferredMode.has_value());
    auto excess=many;auto extra=many.begin()->second;extra.actor.reference.localID=0xA00;excess[FA::Key(extra.actor.reference)]=extra;
    fail([&]{FA::Encode(excess);});
    // Paused ON followers still reserve their enabled slots; OFF retains assignments.
    followerAutos.at(stored[0]->id).settings.enabled=true;followerAutos.at(stored[0]->id).settings.paused=true;
    followerAutos.at(stored[1]->id).settings.enabled=true;
    assert(FollowerAuto::EnabledCount(followerAutos)==2 && !FollowerAuto::CanEnable(FollowerAuto::EnabledCount(followerAutos),false));
    followerAutos.at(stored[0]->id).settings.enabled=false;
    assert(FollowerAuto::CanEnable(FollowerAuto::EnabledCount(followerAutos),false));
    assert(!followerAutos.at(stored[0]->id).settings.slots[0].empty());
    // An unreadable/newer shared file is retained, even if a setting edit follows.
    {std::ofstream out(followerAssignmentsFile);out<<broken.dump();}
    followerSharedLoaded=false;followerSharedReadable=true;MaintainSharedFollowerAssignments(39000);
    assert(!followerSharedReadable);queue(old);MaintainSharedFollowerAssignments(40000);
    {std::ifstream in(followerAssignmentsFile);nlohmann::json retained;in>>retained;assert(retained["schema"]==2);}
    std::filesystem::current_path(start);
}
