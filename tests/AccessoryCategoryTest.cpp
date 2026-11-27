#include "GalleryOrganize.h"
#include "LibraryReadCache.h"
#include <chrono>
#include "WeaponDisplaySettings.h"
#include <fstream>
#include <iostream>
#include <stdexcept>
using namespace Gallery;
void Check(bool value,const char* message){if(!value)throw std::runtime_error(message);}
int main(int argc,char** argv){try {
    Library library;
    library.categories={{"daily","Daily"},{"gloves","Gloves",true},{"shoes","Shoes",true}};
    library.labels["gloves.png"].categories={"gloves"};
    library.order={"gloves.png","full.png","head.png"};
    Preset accessory;accessory.photo="gloves.png";accessory.accessories=true;accessory.slotMask=8;
    accessory.items.push_back({"Gloves.esp",1,"Gloves","armor"});
    Preset outfit;outfit.photo="full.png";
    Preset head;head.photo="head.png";head.slotMask=2;
    Check(CollectionFits(8,"gloves",true,library),"accessory fits its custom tab");
    Check(CollectionFits(0,"gloves",true,library),"slotless accessory preset keeps its type");
    Check(!CollectionFits(0,"gloves",false,library),"full outfit cannot enter accessory view");
    Check(!CollectionFits(2,"gloves",false,library),"head preset does not become accessory");
    Check(!CollectionFits(8,"daily",true,library),"accessory stays out of full outfit tabs");
    Check(CollectionFits(0,"daily",false,library),"existing tab still accepts full outfit");
    Check(CollectionFits(8,"#accessories",true,library),"default collection remains available");
    Check(!CollectionFits(8,"",true,library),"full All view stays unchanged");
    Check(ResolveStartupTab("gloves",library)=="gloves","accessory tab supports startup selection");
    library.categories.push_back({"later-full","Later full outfit tab"});
    const auto registration=RegistrationTabs(library);
    std::vector<std::string> registrationIDs;for(const auto& c:registration)registrationIDs.push_back(c.id);
    Check(registrationIDs==std::vector<std::string>({"daily","later-full","gloves","shoes"}),"organizer registration puts normal tabs before accessories, stably");
    Check(library.categories[1].id=="gloves" && library.categories.back().id=="later-full","registration display does not reorder stored categories");
    Check(RegistrationTabs(Library{}).empty(),"empty organizer target list remains empty");
    const auto tabs=CollectionTabs(library);
    std::vector<std::string> tabIDs;for(const auto& c:tabs)tabIDs.push_back(c.id);
    Check(tabIDs==std::vector<std::string>({"","daily","later-full","#head","#accessories","gloves","shoes","#weapons","#trash"}),"custom accessories appear immediately after default accessories");
    Check(library.categories[1].id=="gloves" && library.categories.back().id=="later-full","display order does not modify saved library");
    {
        Library weapons;weapons.categories={{"outfit","Outfit"},{"bows","Bows",false,true},{"rings","Rings",true},{"swords","Swords",false,true}};
        Check(NextWeaponTab("outfit",weapons)=="#weapons","Start enters default weapons from another tab");
        Check(NextWeaponTab("rings",weapons)=="#weapons","Start enters weapons from accessories");
        Check(NextWeaponTab("#weapons",weapons)=="bows","Start advances to first weapon tab");
        Check(NextWeaponTab("bows",weapons)=="swords","Start skips other tab types");
        Check(NextWeaponTab("swords",weapons)=="#weapons","Start wraps to default weapons");
        Check(NextWeaponTab("deleted",weapons)=="#weapons","Start handles removed tabs");
        Check(NextWeaponTab("#weapons",Library{})=="#weapons","single weapon tab remains selected");
        std::swap(weapons.categories[1],weapons.categories[3]);
        Check(NextWeaponTab("#weapons",weapons)=="swords","Start follows saved weapon tab order");
    }
    Check(NextAccessoryTab("daily",library)=="#accessories","R2 enters default accessories from another category");
    Check(NextAccessoryTab("#head",library)=="#accessories","R2 enters default accessories from head category");
    Check(NextAccessoryTab("#accessories",library)=="gloves","R2 advances to first accessory tab");
    Check(NextAccessoryTab("gloves",library)=="shoes","R2 advances in display order");
    Check(NextAccessoryTab("shoes",library)=="#accessories","R2 wraps to default accessories");
    Check(NextAccessoryTab("removed-tab",library)=="#accessories","removed category safely returns to default");
    Check(NextAccessoryTab("#accessories",Library{})=="#accessories","no custom accessories retains original R2 shortcut");
    Check(CollectionTabs(library,true)[tabs.size()-1].id=="#legacy","legacy view follows accessory tabs");
    library.categories.pop_back();
    const std::vector<Preset> visible{accessory,outfit,head};
    const std::set<std::string> selected{"gloves.png","full.png","head.png","hidden.png"};
    const auto accessories=Organize::CategoryTargets(library,visible,selected,true);
    const auto outfits=Organize::CategoryTargets(library,visible,selected);
    Check(accessories==std::vector<std::string>{"gloves.png"},"batch separates accessory scope");
    Check(outfits==std::vector<std::string>{"full.png"},"batch preserves full outfit scope");
    const auto before=library;
    Check(Organize::AddToCategory(library,accessories,"shoes")==1,"accessory can have multiple memberships");
    Check(Organize::AddToCategory(library,accessories,"shoes")==0,"repeated registration is idempotent");
    Check(library.labels.at("gloves.png").categories==std::vector<std::string>({"gloves","shoes"}),"original membership preserved");
    Check(accessory.accessories && accessory.slotMask==8 && accessory.items.size()==1,"classification does not convert equipment scope");
    Check(before.labels.at("gloves.png").categories.size()==1,"cancelled draft remains untouched");

    const auto folder=std::filesystem::temp_directory_path()/"outfit-gallery-accessory-category-test";
    std::filesystem::create_directories(folder);
    const auto path=folder/"Library.json";
    WriteLibrary(library,path);
    auto saved=ReadLibrary(path);
    Check(saved.categories.size()==3 && !saved.categories[0].accessories && saved.categories[1].accessories && saved.categories[2].accessories,"tab types survive save and reopen");
    Check(saved.labels.at("gloves.png").categories==library.labels.at("gloves.png").categories,"memberships survive reopening");
    Check(Organize::RemoveFromCategory(saved,accessories,"gloves")==1,"remove membership only");
    Check(!saved.labels.at("gloves.png").deleted && saved.labels.at("gloves.png").categories==std::vector<std::string>{"shoes"} && saved.order==library.order,"removal retains photo and order");
    saved.categories[2].name="Footwear";WriteLibrary(saved,path);
    Check(ReadLibrary(path).categories[2].accessories,"renaming retains accessory type");
    {std::ofstream out(folder/"legacy.json");out<<R"({"schema":1,"categories":[{"id":"old","name":"Old tab"}],"labels":{}})";}
    Check(!ReadLibrary(folder/"legacy.json").categories[0].accessories,"legacy library defaults to full outfit categories");
    {std::ofstream out(folder/"invalid.json");out<<R"({"schema":1,"categories":[{"id":"bad","name":"Bad tab","accessories":"true"}],"labels":{}})";}
    bool refused=false;try{ReadLibrary(folder/"invalid.json");}catch(...){refused=true;}
    Check(refused,"invalid tab type is rejected");
    saved.categories.push_back({"blades","Blades",false,true});
    saved.categories.push_back({"bows","Bows",false,true});
    WriteLibrary(saved,path);auto weaponsSaved=ReadLibrary(path);
    Check(weaponsSaved.categories.back().weapons,"weapon type survives reopening");
    Check(IsWeaponCollection(weaponsSaved,"blades") && IsWeaponCollection(weaponsSaved,"#weapons") && !IsWeaponCollection(weaponsSaved,"daily"),"weapon display profile follows collection type");
    Check(CollectionFits(0,"blades",false,weaponsSaved,true) && !CollectionFits(0,"blades",false,weaponsSaved,false) && !CollectionFits(0,"daily",false,weaponsSaved,true),"weapon and outfit categories remain separate");
    Preset weapon;weapon.weapons=true;weapon.photo="weapon.png";
    Check(Organize::CategoryTargets(weaponsSaved,{weapon,outfit,accessory},{"weapon.png","full.png","gloves.png"},false,true)==std::vector<std::string>{"weapon.png"},"weapon registration targets only weapons");
    Check(Organize::CanMoveToCategory(weaponsSaved,"blades","bows") && !Organize::CanMoveToCategory(weaponsSaved,"blades","daily"),"weapon move rejects outfit destination");
    const auto wt=CollectionTabs(weaponsSaved);auto root=std::find_if(wt.begin(),wt.end(),[](const auto& c){return c.id=="#weapons";});
    Check(root!=wt.end() && (root+1)->id=="blades" && (root+2)->id=="bows","custom weapon tabs follow original weapon tab");
    auto bad=weaponsSaved;bad.categories.back().accessories=true;refused=false;try{WriteLibrary(bad,path);}catch(...){refused=true;}Check(refused,"mixed accessory and weapon type rejected");
    const auto displayPath=folder/"WeaponDisplay.txt";
    Check(ReadWeaponDisplaySettings(folder/"absent.txt")==WeaponDisplaySettings{false,4},"weapon defaults normal four columns");
    WriteWeaponDisplaySettings({true,6},displayPath);Check(ReadWeaponDisplaySettings(displayPath)==WeaponDisplaySettings{true,6},"weapon profile persists");
    {std::ofstream out(displayPath);out<<"1 99";}Check(ReadWeaponDisplaySettings(displayPath)==WeaponDisplaySettings{},"invalid profile safely defaults");
    auto editedTabs=weaponsSaved;
    editedTabs.labels[weapon.photo].categories={"blades","bows"};
    Check(Organize::MoveCategory(editedTabs,"bows","blades",false),"weapon category drag changes draft order");
    Check(Organize::SaveCategory(editedTabs,{"bows","Renamed bows",false,true},false),"category rename preserves type");
    WriteLibrary(editedTabs,path);auto reopenedTabs=ReadLibrary(path);
    const auto reopenedView=CollectionTabs(reopenedTabs);
    const auto weaponRoot=std::find_if(reopenedView.begin(),reopenedView.end(),[](const auto& c){return c.id=="#weapons";});
    Check((weaponRoot+1)->id=="bows" && (weaponRoot+1)->name=="Renamed bows" && (weaponRoot+2)->id=="blades","category name and visible order survive persistence");
    Check(Organize::RemoveCategory(reopenedTabs,"blades"),"remove custom tab from draft");
    WriteLibrary(reopenedTabs,path);reopenedTabs=ReadLibrary(path);
    Check(reopenedTabs.labels.at(weapon.photo).categories==std::vector<std::string>{"bows"} && !reopenedTabs.labels.at(weapon.photo).deleted,"tab removal retains photo and other memberships on disk");
    {
        LibraryReadCache cache;Library value;value.categories={{"tab","A"}};
        const auto file=folder/"CachedLibrary.json";WriteLibrary(value,file);
        unsigned reads=0;const auto reader=[&](const auto& path){++reads;return ReadLibrary(path);};
        bool hit=true;const auto first=cache.Get(file,reader,&hit);Check(!hit && reads==1 && first->categories[0].name=="A","initial cache read");
        for(unsigned n=0;n<200;++n)Check(cache.Get(file,reader,&hit)==first && hit,"unchanged file reuses immutable snapshot");
        Check(reads==1,"200 hits do not reread or parse JSON");
        const auto stamp=std::filesystem::last_write_time(file);
        const auto size=std::filesystem::file_size(file);
        value.categories[0].name="B";
        cache.Write(value,file,[&](const auto& v,const auto& path){WriteLibrary(v,path);std::filesystem::last_write_time(path,stamp);});
        Check(std::filesystem::file_size(file)==size,"same-size internal edit fixture");
        const auto second=cache.Get(file,reader);
        Check(reads==2 && second->categories[0].name=="B" && first->categories[0].name=="A","internal edit invalidates even with same stamp and keeps old reader immutable");
        value.categories[0].name="C";WriteLibrary(value,file);std::filesystem::last_write_time(file,stamp+std::chrono::seconds(2));
        Check(cache.Get(file,reader)->categories[0].name=="C" && reads==3,"external edit detected");
        {std::ofstream out(file);out<<"{bad";}
        bool rejected=false;try{cache.Get(file,reader);}catch(...){rejected=true;}
        Check(rejected && reads==4,"corrupt replacement is rejected instead of stale fallback");
        WriteLibrary(value,file);Check(cache.Get(file,reader)->categories[0].name=="C" && reads==5,"repaired file reloads");
        std::filesystem::remove(file);Check(!cache.Get(file,reader),"deleted library does not retain old links");
        WriteLibrary(value,file);Check(cache.Get(file,reader)->categories[0].name=="C" && reads==6,"recreated file reloads");
        rejected=false;try {cache.Write(value,file,[](const auto&,const auto&){throw std::runtime_error("write failed");});}catch(...){rejected=true;}
        Check(rejected && cache.Get(file,reader)->categories[0].name=="C" && reads==7,"failed writer invalidates safely");
        LibraryReadCache changing;
        rejected=false;try {changing.Get(file,[&](const auto& path){auto old=ReadLibrary(path);value.labels["extra.png"].name="Added";WriteLibrary(value,path);return old;});}catch(...){rejected=true;}
        Check(rejected && changing.Get(file,ReadLibrary)->labels.contains("extra.png"),"file changing during read never publishes stale content");
        std::cout<<"Library cache: 200 hits, internal/external edits, deletion, corruption and failed writes passed\n";
        Library projectionInput;projectionInput.categories={{"tab","Tab"}};projectionInput.order={"linked.png"};
        projectionInput.labels["linked.png"].weaponPhoto="weapon.png";projectionInput.labels["linked.png"].name="Name";
        projectionInput.labels["unlinked.png"].weaponPhoto="";projectionInput.labels["trash.png"].deleted=true;
        projectionInput.labels["ordinary.png"].name="Ordinary";
        const auto projection=WeaponLinkSnapshot(projectionInput);
        Check(projection.labels.size()==3 && projection.categories.empty() && projection.order.empty(),"weapon cache retains only link and deletion metadata");
        Check(projection.labels.at("linked.png").name.empty() && projection.labels.at("unlinked.png").weaponPhoto==std::optional<std::string>{""} && projection.labels.at("trash.png").deleted,"thin cache preserves explicit unlink and Trash guard");
        if(argc==2 && (std::string(argv[1])=="--bench" || std::string(argv[1])=="--bench-small")) {
            using Clock=std::chrono::steady_clock;
            const unsigned labels=std::string(argv[1])=="--bench-small"?150:2000;
            Library large;for(unsigned n=0;n<labels;++n){const auto photo="photo-"+std::to_string(n)+".png";large.labels[photo].name="Outfit "+std::to_string(n);large.order.push_back(photo);}
            large.labels["photo-0.png"].weaponPhoto="weapon.png";
            const auto bench=folder/"CacheBench.json";WriteLibrary(large,bench);std::size_t checksum=0;
            const auto oldStart=Clock::now();for(unsigned n=0;n<200;++n)checksum+=ReadLibrary(bench).labels.at("photo-0.png").weaponPhoto==std::optional<std::string>{"weapon.png"};
            const auto oldUs=std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-oldStart).count();
            const auto thin=[](const auto& path){return WeaponLinkSnapshot(ReadLibrary(path));};
            LibraryReadCache warm;const auto coldStart=Clock::now();checksum+=warm.Get(bench,thin)->labels.at("photo-0.png").weaponPhoto==std::optional<std::string>{"weapon.png"};
            const auto coldUs=std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-coldStart).count();
            const auto newStart=Clock::now();for(unsigned n=0;n<200;++n)checksum+=warm.Get(bench,thin)->labels.at("photo-0.png").weaponPhoto==std::optional<std::string>{"weapon.png"};
            const auto newUs=std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-newStart).count();
            Check(checksum==401,"benchmark returns identical linked weapon");
            std::cout<<"OG-CACHE-BENCH labels="<<labels<<" iterations=200 uncached_us="<<oldUs<<" cached_cold_us="<<coldUs<<" cached_warm_us="<<newUs<<" checksum="<<checksum<<'\n';
        }
    }
    std::cout<<"Accessory tab scope, membership, legacy loading and persistence passed\n";
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
