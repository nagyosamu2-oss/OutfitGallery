#include "AutoRandom.h"
#include "AutoOutfitPolicy.h"
#include "FollowerAutoState.h"
#include <iostream>
using namespace Gallery;
void check(bool b,const char* message){if(!b)throw std::runtime_error(message);}
int main(){try {
    Library lib;lib.categories={{"casual","普段着"},{"combat","戦闘"},{"weapons","Weapons",false,true},{"acc","Accessories",true,false}};
    for(const auto& id:{std::string{},std::string("casual"),std::string("タブ/名前:テスト")}) {
        const auto token=AutoRandom::Token(id);
        check(AutoRandom::CategoryID(token)==id,"token roundtrip");
        check(token.find_first_of("/\\:")==std::string::npos,"token is path-safe");
    }
    for(const auto* token:{"@random-0.png","@random-gg.png","@random-00.png","@random-63.jpg"})check(!AutoRandom::CategoryID(token),"reject malformed token");
    Preset a;a.photo="a.png";a.name="A";Item armor;armor.kind="armor";a.items.push_back(armor);
    auto b=a;b.photo="b.png";b.weaponPhoto="weapon.png";Item spell;spell.kind="spell";b.items.push_back(spell);b.shout=spell;
    auto partial=a;partial.photo="partial.png";partial.slotMask=1;
    auto weapons=a;weapons.photo="weapon.png";weapons.weapons=true;
    auto trash=a;trash.photo="trash.png";
    auto override=a;override.photo="override.png";
    auto naked=a;naked.photo="bath.png";naked.items.clear();naked.bathingNude=true;
    auto other=a;other.photo="other.png";
    std::vector<Preset> all{a,b,partial,weapons,trash,override,naked,other};
    for(const auto& p:all)lib.labels[p.photo].categories={"casual"};
    lib.labels[trash.photo].deleted=true;lib.labels[override.photo].exchangeSlots=1;lib.labels[other.photo].categories={"combat"};
    check(AutoRandom::Candidates(all,lib,"casual")==std::vector<std::string>{"a.png","b.png"},"only full, live outfits in selected tab, linked weapons allowed as clothing");
    check(AutoRandom::Candidates(all,lib,"missing").empty(),"deleted tab produces no candidates");
    check(AutoRandom::Candidates(all,lib,"weapons").empty(),"weapon tab excluded");
    check(AutoRandom::Candidates(all,lib,"acc").empty(),"accessory tab excluded");
    check(AutoRandom::Candidates(all,lib,"casual",true).size()==3,"bathing-only outfit restricted to bathing");
    check(AutoRandom::Candidates(all,lib,"").size()==3,"all tab includes all eligible normal outfits");
    auto changed=lib;changed.labels["a.png"].categories={"combat"};
    check(AutoRandom::Candidates(all,changed,"casual")==std::vector<std::string>{"b.png"},"tab edits affect next draw");
    changed=lib;changed.categories.erase(changed.categories.begin());
    check(AutoRandom::Candidates(all,changed,"casual").empty(),"deleted tab does not fall back to all outfits");
    std::mt19937 rng{7};
    for(int i=0;i<100;++i)check(AutoRandom::Pick({"a.png","b.png"},"a.png",rng)=="b.png","avoid immediate repeat");
    check(AutoRandom::Pick({"a.png"},"a.png",rng)=="a.png","one candidate remains usable");
    check(AutoRandom::Pick({},"a.png",rng).empty(),"empty candidate list no selection");
    const auto clothing=AutoRandom::ClothingOnly(b);
    check(clothing.items.size()==1 && clothing.items[0].kind=="armor" && !clothing.shout && clothing.weaponPhoto.empty(),"random never applies weapons, spells or voice");
    check(b.items.size()==2 && b.shout && b.weaponPhoto=="weapon.png","registration remains unchanged");
    AutoOutfit::Policy policy;const auto token=AutoRandom::Token("casual");
    check(policy.Observe(1,10000,0),"first transition ready");check(policy.Attempt(token,10000),"consume random assignment");policy.Applied("a.png");
    for(auto now:{11000ull,20000ull,100000ull})check(!policy.Observe(1,now,0),"no reroll on unchanged condition");
    policy.Block();check(!policy.Observe(1,110000,0),"menu block does not rearm random draw");
    check(policy.Observe(2,120000,0),"next condition draws again");
    policy.Manual(2);check(!policy.Observe(2,130000,0),"manual change retains override until condition changes");
    AutoOutfitSettings settings;settings.slots[0]=token;settings.slots[1]="a.png";settings.slots[30]=AutoRandom::Token("");
    const auto dir=std::filesystem::temp_directory_path()/"OutfitGallery-AutoRandomTest";std::filesystem::create_directories(dir);
    const auto file=dir/"AutoOutfits.json";WriteAutoOutfitSettings(settings,file);const auto read=ReadAutoOutfitSettings(file);
    check(read.slots==settings.slots,"mixed fixed/random assignments persist across restart");
    check(AutoOutfit::Choose(AutoOutfit::Place::Town,settings.slots,false)=="a.png","fixed town assignment still chosen");
    check(AutoOutfit::Choose(AutoOutfit::Place::Normal,settings.slots,false)==token,"random default assignment uses existing fallback");
    settings.slots[30].clear();const auto follower=FollowerAuto::Decode(FollowerAuto::Encode(settings));
    check(follower.slots==settings.slots,"follower assignments persist independently");
    std::filesystem::remove(file);std::filesystem::remove(dir);
    std::cout<<"Automatic random selection, isolation, transitions and persistence passed\n";
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
