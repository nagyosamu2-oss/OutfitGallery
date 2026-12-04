#include "WeaponPolicy.h"
#include "WeaponSnapshotPolicy.h"
#include "MagicSelectionPolicy.h"
#include "VoiceAvailabilityPolicy.h"
#include "SpellHandPolicy.h"
#include "WeaponRegistrationPolicy.h"
#include "OutfitWeaponReturn.h"
#include "WeaponSmithingPolicy.h"
#include <limits>
#include "WeaponInstanceBindings.h"
#include "WeaponAttachmentPolicy.h"
#include "WeaponGenerationPolicy.h"
#include "WeaponPairPolicy.h"
#include "AmmunitionPolicy.h"
#include "Presets.h"
#include "WeaponAssignment.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <chrono>
#include <iostream>
#undef assert
#define assert(condition) do { if(!(condition)){std::cerr<<"Assertion failed at line "<<__LINE__<<": "<<#condition<<std::endl;std::abort();} } while(false)
int main() {
    using namespace Gallery;
    {
        using namespace WeaponSnapshotPolicy;
        // Strict registration AND recoverable preview reject summoned gear.
        for(bool ranged:{false,true}) {
            Filter strict;
            bool rejected=false;try {strict.IncludeWeapon(true,ranged);}catch(const std::runtime_error&){rejected=true;}
            assert(rejected);
        }
        // Switching away from summoned melee preserves the ordinary off hand
        // and ordinary ammunition in the rollback, never the summoned object.
        Filter melee{Purpose::SwitchRollback};
        assert(!melee.IncludeWeapon(true,false));
        assert(melee.IncludeWeapon(false,false) && melee.IncludeAmmo());
        // A summoned bow can occupy both reported hand slots. Neither it nor
        // its temporary arrows may enter Plan, UID tagging, or recovery data.
        Filter bow{Purpose::SwitchRollback};
        assert(!bow.IncludeWeapon(true,true) && !bow.IncludeWeapon(true,true));
        assert(!bow.IncludeAmmo());
        Filter ordinary;
        assert(ordinary.IncludeWeapon(false,true) && ordinary.IncludeAmmo());
    }

    {
        Preset source;source.weapons=true;
        source.items={Item{"Skyrim.esm",1,"Lightning Cloak","spell","right"},Item{"Skyrim.esm",2,"Candlelight","spell","left"}};
        source.shout=Item{"Skyrim.esm",3,"Unrelenting Force","shout",""};
        const auto partial=FilterAvailableMagic(source,[](const Item& item){return item.localID==2;},[](const Preset&){return false;});
        assert(partial.preset.items.size()==1 && partial.preset.items[0].hand=="left" && !partial.preset.shout);
        assert(partial.skipped.Message()=="Skipped unavailable magic: Lightning Cloak / Unrelenting Force");
        assert(!AllowMagicSelectionToggle(partial.skipped));
        assert(source.items.size()==2 && source.shout); // original stored set untouched
        const auto none=FilterAvailableMagic(source,[](const Item&){return false;},[](const Preset&){return false;});
        assert(none.preset.items.empty() && !none.preset.shout && none.skipped.names.size()==3);
        const auto all=FilterAvailableMagic(source,[](const Item&){return true;},[](const Preset&){return true;});
        assert(all.preset.items.size()==2 && all.preset.shout && all.skipped.Message().empty() && AllowMagicSelectionToggle(all.skipped));
        source.items[1]=source.items[0];source.items[1].hand="left";
        const auto duplicate=FilterAvailableMagic(source,[](const Item&){return false;},[](const Preset&){return true;});
        assert(duplicate.skipped.names==std::vector<std::string>{"Lightning Cloak"} && duplicate.preset.shout);
        source.items[0].kind="weapon";
        const auto equipment=FilterAvailableMagic(source,[](const Item&){return false;},[](const Preset&){return false;});
        assert(equipment.preset.items.size()==1 && equipment.preset.items[0].kind=="weapon");
    }

    static_assert(!VoiceAvailabilityPolicy::MustFail(false,true)); // apply known equipment, preserve current voice
    static_assert(!VoiceAvailabilityPolicy::MustFail(false,false)); // filtered all-skipped selection is a no-op
    static_assert(VoiceAvailabilityPolicy::MustFail(true,true)); // registration still requires learned voice
    static_assert(VoiceAvailabilityPolicy::MustFail(true,false));

    static_assert(SpellHandPolicy::Clear(true,false,false)); // empty off hand, including two-handed WEAP
    static_assert(!SpellHandPolicy::Clear(false,false,false)); // OFF retains off-hand spell
    static_assert(!SpellHandPolicy::Clear(true,true,false)); // explicit hand remains in the set
    static_assert(!SpellHandPolicy::Clear(true,false,true)); // a two-handed SPELL owns both hands

    static_assert(IsWeaponRegistration(kSaveWeaponSet) && IsWeaponRegistration(kSaveWeaponVoiceSet));
    static_assert(!IncludesRegisteredVoice(kSaveWeaponSet) && IncludesRegisteredVoice(kSaveWeaponVoiceSet));
    static_assert(!IsWeaponRegistration(kApplyWeaponSet) && !IsWeaponRegistration(3));
    {
        using namespace AmmunitionPolicy;
        assert(Compatible(true,false,false) && Compatible(false,true,true));
        assert(!Compatible(true,false,true) && !Compatible(false,true,false));
        assert(!Compatible(false,false,false) && !Compatible(false,false,true));
        for(int stock:{0,1,5,19,20,21,500,std::numeric_limits<int>::max(),-1,std::numeric_limits<int>::min()}) {
            const int expected=stock>=0 && stock<20?20-stock:0;
            assert(TopUp(true,true,true,stock)==expected);
            assert(TopUp(false,true,true,stock)==0 && TopUp(true,false,true,stock)==0 && TopUp(true,true,false,stock)==0);
        }
        int stock=0;stock+=TopUp(true,true,true,stock);assert(stock==20);
        for(int n=0;n<100;++n)stock+=TopUp(true,true,true,stock);
        assert(stock==20);stock-=7;stock+=TopUp(true,true,true,stock);assert(stock==20);
    }
    // Manual combat selection uses stable-state checks without becoming automatic:
    // selecting an already held exact set must still toggle it off.
    for(bool combat:{false,true})for(bool manual:{false,true})for(bool automatic:{false,true}) {
        const bool gate=WeaponPolicy::UseCombatTargetChecks(automatic,manual,combat);
        assert(gate==(automatic || (manual && combat)));
        assert(WeaponPolicy::CanToggleOff(manual,automatic,false,1,true,{10,0,0},{10,0,0},false)==(manual && !automatic));
    }
    assert(WeaponPolicy::UseCombatTargetChecks(false,true,true));
    assert(!WeaponPolicy::UseCombatTargetChecks(false,false,true));
    assert(!WeaponPolicy::UseCombatTargetChecks(false,true,false));
    {
        using namespace OutfitWeaponReturn;
        const auto hands=[](unsigned id,unsigned uid,const char* hand="right") {
            Hands h;h.weapons.weapons=true;Item i;i.plugin="Pack.esp";i.localID=id;i.kind="weapon";i.hand=hand;i.name="Saved weapon";i.preferred={true,42,static_cast<std::uint16_t>(uid),{}};h.weapons.items={i};return h;
        };
        const auto bow=hands(10,1),sword=hands(20,2),axe=hands(30,3),manual=hands(20,4);
        State chain;chain.Begin(bow,true,true);chain.Applied(sword);chain.Begin(sword,true,true);chain.Applied(axe);chain.Begin(axe,false,true);
        assert(chain.active && SameHands(chain.original,bow) && SameHands(chain.expected,axe));
        // Repeat-click clothing removal checks, but never starts/rebases a return session.
        State removal;removal.Begin(bow,true,true);removal.Applied(sword);removal.Begin(sword,false,true);
        assert(removal.active && SameHands(removal.original,bow) && SameHands(removal.expected,sword));
        State manualRemoval=removal;manualRemoval.Begin(manual,false,true);assert(!manualRemoval.active); // Same weapon form, different owned instance is a manual choice.
        State externalRemoval=removal;externalRemoval.Begin(axe,false,true);assert(!externalRemoval.active);
        State spellRemoval=removal;auto manualSpell=sword;manualSpell.spells[1]=77;spellRemoval.Begin(manualSpell,false,true);assert(!spellRemoval.active);
        State inactive;inactive.Begin(sword,false,true);assert(!inactive.active); // Never manufacture an original from current linked hands.
        State disabled=removal;disabled.Begin(sword,false,false);assert(!disabled.active);
        State emptyOriginal;emptyOriginal.Begin(Hands{},true,true);emptyOriginal.Applied(sword);emptyOriginal.Begin(sword,false,true);
        assert(emptyOriginal.active && emptyOriginal.original.weapons.items.empty()); // Originally unarmed returns to unarmed.
        State persistedRemoval=Decode(Encode(removal),[](std::uint32_t id)->std::optional<std::uint32_t>{return id;});
        persistedRemoval.Begin(sword,false,true);assert(persistedRemoval.active && SameHands(persistedRemoval.original,bow));
        auto consumed=axe;Item arrow;arrow.plugin="Arrows.esp";arrow.localID=50;arrow.kind="ammo";consumed.weapons.items.push_back(arrow);
        assert(SameHands(consumed,axe));
        auto smithing=axe;smithing.weapons.items[0].smithing.health=2.f;assert(SameHands(smithing,axe));
        const auto identity=[](std::uint32_t id)->std::optional<std::uint32_t>{return id;};
        const auto bytes=Encode(chain);auto loaded=Decode(bytes,identity);
        assert(loaded.active && SameHands(loaded.original,bow) && SameHands(loaded.expected,axe));
        loaded.Begin(manual,false,true);assert(!loaded.active); // deliberate change wins, no restore
        chain.Begin(manual,true,true);assert(SameHands(chain.original,manual)); // new baseline after manual choice
        chain.Begin(manual,false,false);assert(!chain.active);
        State naked;naked.Begin(Hands{},true,true);naked.Applied(sword);
        assert(Decode(Encode(naked),identity).original.weapons.items.empty());
        State spell;auto magic=Hands{};magic.spells={100,200};spell.Begin(magic,true,true);spell.Applied(sword);
        const auto remapped=Decode(Encode(spell),[](std::uint32_t id)->std::optional<std::uint32_t>{return id+1;});
        assert(remapped.original.spells[0]==101 && remapped.original.spells[1]==201);
        auto changedSpell=sword;changedSpell.spells[1]=100;spell.Begin(changedSpell,false,true);assert(!spell.active);
        const auto rejects=[&](const std::string& input) {bool rejected=false;try{Decode(input,identity);}catch(...){rejected=true;}assert(rejected);};
        auto json=nlohmann::json::parse(bytes);
        for(const auto* field:{"uid","scope"}) {auto bad=json;bad["original"]["items"][0][field]=0;rejects(bad.dump());}
        {auto bad=json;bad["original"]["items"][0]["uid"]=65536;rejects(bad.dump());}
        {auto bad=json;bad["original"]["items"][0]["id"]=-1;rejects(bad.dump());}
        {auto bad=json;bad["original"]["items"][0]["kind"]="spell";rejects(bad.dump());}
        {auto bad=json;bad["expected"]["items"].push_back(bad["expected"]["items"][0]);rejects(bad.dump());}
        {auto bad=json;bad["original"]["spells"]={1};rejects(bad.dump());}
        {auto bad=json;bad["original"]["items"][0]["plugin"]="../bad.esp";rejects(bad.dump());}
        rejects("{");rejects(std::string(maxBytes+1,'x'));
        bool unresolved=false;try {State x;x.Begin(magic,true,true);x.Applied(sword);Decode(Encode(x),[](std::uint32_t)->std::optional<std::uint32_t>{return {};});}catch(...){unresolved=true;}assert(unresolved);
        loaded.Cancel();assert(!loaded.active); // load/revert/NewGame reset
    }

    {
        using WeaponPolicy::ClearForUnlinkedOutfit;
        assert(ClearForUnlinkedOutfit(true,true,true,true,false));
        assert(!ClearForUnlinkedOutfit(false,true,true,true,false));
        assert(!ClearForUnlinkedOutfit(true,false,true,true,false));
        assert(!ClearForUnlinkedOutfit(true,true,false,true,false));
        assert(!ClearForUnlinkedOutfit(true,true,true,false,false));
        assert(!ClearForUnlinkedOutfit(true,true,true,true,true));
    }
    {
        using namespace WeaponPolicy;
        const HeldState swordShield{10,20,0};
        assert(CanToggleOff(true,false,false,2,true,swordShield,swordShield,false));
        assert(!CanToggleOff(false,false,false,2,true,swordShield,swordShield,false));
        assert(!CanToggleOff(true,true,false,2,true,swordShield,swordShield,false));
        assert(!CanToggleOff(true,false,true,2,true,swordShield,swordShield,false));
        assert(!CanToggleOff(true,false,false,0,true,{},{},false));
        assert(!CanToggleOff(true,false,false,2,false,swordShield,swordShield,false)); // same base, different UID
        assert(!CanToggleOff(true,false,false,2,true,swordShield,{10,21,0},false));
        assert(!CanToggleOff(true,false,false,1,true,{10,0,0},swordShield,false));
        assert(CanToggleOff(true,false,false,1,true,{10,0,0},{10,10,0},true));
        assert(!CanToggleOff(true,false,false,2,true,{10,0,30},{10,0,31},true));
    }
    {
        Item held;held.plugin="SwordPack.esp";held.kind="weapon";
        Preset weapon;weapon.weapons=true;weapon.items={held};weapon.photo="weapon.png";
        Item body;body.kind="armor";body.plugin="swordpack.ESP";
        Preset related;related.photo="related.png";related.name="Renamed freely";related.items={body};
        Preset other=related;other.photo="other.png";other.items[0].plugin="Other.esp";other.name=weapon.name;
        Preset partial=related;partial.photo="partial.png";partial.slotMask=8;
        Library lib;
        assert(WeaponAssignmentPolicy::RelatedSource(related,weapon));
        assert(!WeaponAssignmentPolicy::RelatedSource(other,weapon));
        assert(!WeaponAssignmentPolicy::RelatedSource(partial,weapon));
        assert(WeaponAssignmentPolicy::RelatedPhotos({other,related,partial},weapon,lib)==std::set<std::string>{"related.png"});
        auto order=std::vector<Preset>{other,related};
        WeaponAssignmentPolicy::SortRelatedFirst(order,{"related.png"});
        assert(order.front().photo=="related.png" && order.back().photo=="other.png");
        lib.labels[related.photo].deleted=true;
        assert(WeaponAssignmentPolicy::RelatedPhotos({related},weapon,lib).empty());
        weapon.items[0].kind="armor";assert(WeaponAssignmentPolicy::RelatedSource(related,weapon));
        weapon.items[0].kind="ammo";assert(!WeaponAssignmentPolicy::RelatedSource(related,weapon));
    }
    {
        using namespace WeaponSmithingPolicy;
        assert(GenerationHealth(1.7f,true)==1.7f && GenerationHealth(1.7f,false)==1.f);
        for(const float health:{1.f,0.f,-2.f,std::numeric_limits<float>::infinity(),std::numeric_limits<float>::quiet_NaN()}) {
            assert(GenerationHealth(health,true)==1.f);
            assert(!FreshRequest(true,true,true,0,health));
        }
        assert(FreshRequest(true,true,true,0,1.7f));
        assert(FreshRequest(true,true,true,0,1.f,true));
        assert(!FreshRequest(true,true,true,0,1.f)); // explicit base-generation opt-in
        assert(!FreshRequest(true,true,true,1,1.f,true));
        assert(!FreshRequest(true,true,true,-1,1.f,true));
        assert(!FreshRequest(false,true,true,0,1.f,true));
        assert(!FreshRequest(true,false,true,0,1.f,true));
        assert(!FreshRequest(true,true,false,0,1.f,true));
        for(float invalid:{0.f,.9f,std::numeric_limits<float>::infinity(),std::numeric_limits<float>::quiet_NaN()})
            assert(!FreshRequest(true,true,true,0,invalid,true));
        assert(!FreshRequest(false,true,true,0,1.7f));
        assert(!FreshRequest(true,false,true,0,1.7f));
        assert(!FreshRequest(true,true,false,0,1.7f));
        assert(!FreshRequest(true,true,true,1,1.7f));
        assert(!FreshRequest(true,true,true,-1,1.7f));
        assert(SavedHealthAllowed(true,false,true,1.7f));
        assert(SavedHealthAllowed(false,true,false,1.7f));
        assert(!SavedHealthAllowed(false,false,true,1.7f));
        assert(!SavedHealthAllowed(true,false,false,1.7f)); // ammo
    }
    {
        const PreferredItem saved{true,1001,1,{}},generated{true,2005,5,{}};
        WeaponInstanceBindings bindings;
        // Missing weapon generated as a fresh singleton, then tempered. A second
        // untempered copy must not make the successfully chosen ID disappear.
        assert(!bindings.Find(0x12EB7,saved));
        assert(bindings.Remember(0x12EB7,saved,generated));
        const auto wanted=bindings.Find(0x12EB7,saved);assert(wanted && wanted->id==5 && wanted->scope==2005);
        assert(!bindings.Find(0x12EB7,saved,false)); // never redirect preview/live originals
        assert(WeaponPolicy::ChooseRegistered(true,1,2,1,false,true)==WeaponPolicy::RegisteredChoice::Exact);
        // A binding is not permission to choose any copy when its target is gone,
        // duplicated, in a foreign scope, or requested in both hands.
        for(const auto choice:{WeaponPolicy::ChooseRegistered(true,0,2,1,false,true),
                              WeaponPolicy::ChooseRegistered(false,1,2,1,false,true),
                              WeaponPolicy::ChooseRegistered(true,2,2,1,false,true),
                              WeaponPolicy::ChooseRegistered(true,1,2,1,true,true)})
            assert(choice==WeaponPolicy::RegisteredChoice::Reject);
        assert(!bindings.Find(0x12EB8,saved));
        assert(!bindings.Find(0x12EB7,{true,9999,1,{}}));
        assert(!bindings.Remember(0,saved,generated));
        assert(!bindings.Remember(0xFF001234,saved,generated));
        assert(!bindings.Remember(0x12EB7,{},generated));
        assert(!bindings.Remember(0x12EB7,saved,{true,0,5,{}}));
        const auto bytes=bindings.Encode();
        auto loaded=WeaponInstanceBindings::Decode(bytes,[](std::uint32_t form)->std::optional<std::uint32_t>{return form+0x1000000;});
        assert(loaded.Find(0x1000000+0x12EB7,saved)->id==5 && !loaded.Find(0x12EB7,saved));
        auto absent=WeaponInstanceBindings::Decode(bytes,[](std::uint32_t)->std::optional<std::uint32_t>{return {};});assert(absent.Empty());
        const auto identity=[](std::uint32_t form)->std::optional<std::uint32_t>{return form;};
        for(const auto& bad:std::vector<std::string>{"{}","[[]]","[[1,1,1,1,65536]]","[[1,0,1,1,1]]","[[1,1,-1,1,1]]","[[1,1,1,1,1.0]]","[[4278190081,1,1,1,1]]",bytes.substr(0,bytes.size()-1),
             "[[1,1,1,2,2],[1,1,1,3,3]]"}) {
            bool rejected=false;try{(void)WeaponInstanceBindings::Decode(bad,identity);}catch(...){rejected=true;}assert(rejected);
        }
        bool collision=false;try{(void)WeaponInstanceBindings::Decode("[[1,1,1,2,2],[2,1,1,3,3]]",[](std::uint32_t)->std::optional<std::uint32_t>{return 1;});}catch(...){collision=true;}assert(collision);
        auto sameSave=WeaponInstanceBindings::Decode(bytes,identity);
        assert(sameSave.Find(0x12EB7,saved)->scope==2005);
        sameSave={};assert(!sameSave.Find(0x12EB7,saved)); // new game/load reset
        for(unsigned n=0;n<WeaponInstanceBindings::limit;++n)
            assert(sameSave.Remember(0x12EB7,{true,10000+n,1,{}},generated));
        assert(!sameSave.Remember(0x12EB7,{true,999999,1,{}},generated));
        assert(sameSave.Remember(0x12EB7,{true,10000,1,{}},{true,3006,6,{}}));
        assert(sameSave.Find(0x12EB7,{true,10000,1,{}})->id==6);
        assert(WeaponInstanceBindings::Decode(sameSave.Encode(),identity).Size()==WeaponInstanceBindings::limit);
    }
    {
        Preset a;a.photo="a.png";Preset b=a;b.photo="b.png";b.weaponPhoto="missing.png";
        Preset c=a;c.photo="c.png";c.weaponPhoto="embedded.png";
        Preset d=a;d.photo="d.png";d.weaponPhoto="embedded.png";
        Library links;links.labels[c.photo].weaponPhoto="";links.labels[a.photo].weaponPhoto="linked.png";
        std::vector<Preset> order{c,a,d,b};
        WeaponAssignmentPolicy::SortRegisteredFirst(order,links,true);
        assert(order[0].photo==a.photo && order[1].photo==d.photo && order[2].photo==b.photo && order[3].photo==c.photo);
        // Unavailable links are still registered and must remain easy to clear.
        assert(links.order.empty() && links.labels[c.photo].weaponPhoto->empty());
        std::vector<Preset> unchanged{c,a,d,b};WeaponAssignmentPolicy::SortRegisteredFirst(unchanged,links,false);
        assert(unchanged[0].photo==c.photo && unchanged[1].photo==a.photo);
    }
    {
        Preset outfit;outfit.photo="outfit.png";outfit.weaponPhoto="embedded.png";
        Preset second=outfit;second.photo="second.png";
        Preset weapon;weapon.photo="weapon.png";weapon.weapons=true;
        Preset head=outfit;head.photo="head.png";head.slotMask=1;
        Preset accessory=outfit;accessory.photo="accessory.png";accessory.accessories=true;
        Preset nude=outfit;nude.photo="nude.png";nude.bathingNude=true;
        std::vector<Preset> catalog{outfit,second,weapon,head,accessory,nude};
        Library links;links.labels[outfit.photo].name="Custom name";
        links.labels[outfit.photo].categories={"favorites"};links.order={outfit.photo};
        assert(WeaponAssignmentPolicy::Linked(outfit,links)=="embedded.png");
        assert(WeaponAssignmentPolicy::Assign(links,catalog,outfit.photo,weapon.photo));
        assert(WeaponAssignmentPolicy::Assign(links,catalog,second.photo,weapon.photo));
        assert(WeaponAssignmentPolicy::Linked(outfit,links)==weapon.photo);
        assert(WeaponAssignmentPolicy::Assign(links,catalog,outfit.photo,""));
        assert(WeaponAssignmentPolicy::Linked(outfit,links).empty()); // explicit unlink overrides embedded
        assert(WeaponAssignmentPolicy::Linked(second,links)==weapon.photo); // other outfit unaffected
        assert(links.labels[outfit.photo].name=="Custom name" && links.labels[outfit.photo].categories==std::vector<std::string>{"favorites"});
        assert(links.order==std::vector<std::string>{outfit.photo} && outfit.weaponPhoto=="embedded.png");
        for(const auto& invalid:{head,accessory,nude,weapon})assert(!WeaponAssignmentPolicy::Assign(links,catalog,invalid.photo,weapon.photo));
        assert(!WeaponAssignmentPolicy::Assign(links,catalog,outfit.photo,"missing.png"));
        assert(!WeaponAssignmentPolicy::Assign(links,catalog,outfit.photo,second.photo));
        links.labels[weapon.photo].deleted=true;
        assert(!WeaponAssignmentPolicy::Assign(links,catalog,outfit.photo,weapon.photo));
        assert(WeaponAssignmentPolicy::Assign(links,catalog,second.photo,"")); // unavailable link can still be removed
        links.labels[outfit.photo].deleted=true;
        assert(!WeaponAssignmentPolicy::Assign(links,catalog,outfit.photo,""));
        assert(!WeaponAssignmentPolicy::Assign(links,catalog,"absent.png",""));
    }
    {
        using namespace WeaponPairPolicy;
        for(int owned:{0,1,2,3,20}) {
            assert(Decide(owned,false,true,true,false)==Decision::CreatePair);
            assert(CreationAllowed(true,true,true,owned,owned));
            assert(CreationAllowed(true,true,true,owned+1,owned+1));
            assert(!CreationAllowed(true,true,true,owned+2,owned+1));
            assert(Decide(owned,false,false,true,false)==Decision::Refuse);
            assert(Decide(owned,false,true,true,true)==Decision::Refuse);
            assert(Decide(owned,false,true,false,false)==Decision::Refuse);
        }
        assert(Decide(2,true,false,false,true)==Decision::Reuse);
        assert(Decide(3,true,true,true,false)==Decision::Reuse);
        assert(Decide(-1,false,true,true,false)==Decision::Refuse);
        assert(Decide(std::numeric_limits<int>::max(),false,true,true,false)==Decision::Refuse);
        assert(!CreationAllowed(false,true,true,1,1));
        assert(!CreationAllowed(true,false,true,1,1));
        assert(!CreationAllowed(true,true,false,1,1));
        assert(!CreationAllowed(true,true,true,1,0));
        assert(!CreationAllowed(true,true,true,-1,-1));
        // The shared factory verifies each +1 addition independently even
        // when private same-base copies already exist. Old identities never
        // qualify as evidence for either newly created hand.
        for(int before:{0,1,2,10})for(unsigned id:{101u,102u}) {
            SmithingGenerationEvidence e;e.before=before;e.after=before+1;e.instanceCount=1;e.matches=1;
            e.actor=0x14;e.owner=0x14;e.expected=e.actual=static_cast<std::uint16_t>(id);
            assert(VerifiedSmithingGeneration(e));
            e.wasPresent=true;assert(!VerifiedSmithingGeneration(e));e.wasPresent=false;
            e.instanceCount=2;assert(!VerifiedSmithingGeneration(e));e.instanceCount=1;
            e.matches=2;assert(!VerifiedSmithingGeneration(e));e.matches=1;
            e.after=before+2;assert(!VerifiedSmithingGeneration(e));
        }
    }
    using G=WeaponGenerationPolicy::Decision;
    assert(WeaponGenerationPolicy::Decide(0,1,false,true,false,true)==G::Create);
    assert(WeaponGenerationPolicy::Decide(1,1,false,true,true,false)==G::Reuse); // existing possessions never regenerated
    assert(WeaponGenerationPolicy::Decide(0,1,false,false,false,true)==G::Refuse);
    assert(WeaponGenerationPolicy::Decide(0,1,false,true,true,true)==G::Refuse); // failed proof persists
    assert(WeaponGenerationPolicy::Decide(1,2,false,true,false,true)==G::Refuse); // no merge into owned stack
    assert(WeaponGenerationPolicy::Decide(0,2,false,true,false,true)==G::Refuse); // singleton proof only
    assert(WeaponGenerationPolicy::Decide(0,1,false,true,false,false)==G::Refuse);
    assert(WeaponGenerationPolicy::Decide(0,1,true,true,false,true)==G::OmitAmmo);
    assert(WeaponGenerationPolicy::Decide(3,1,true,true,false,true)==G::Reuse);
    assert(WeaponPolicy::RestorationMatches({},{},false));
    assert(!WeaponPolicy::RestorationMatches({},{0x801,0,0},false));
    assert(WeaponPolicy::RestorationMatches({0x801,0x802,0x803},{0x801,0x802,0x803},false));
    assert(!WeaponPolicy::RestorationMatches({0x801,0x802,0},{0x801,0x804,0},false)); // wrong spell/left hand
    assert(!WeaponPolicy::RestorationMatches({0x801,0,0x803},{0x801,0,0},false)); // missing original ammunition
    assert(WeaponPolicy::RestorationMatches({0x801,0,0},{0x801,0x801,0},true));
    assert(WeaponPolicy::RestorationMatches({0x801,0,0},{0x801,0,0},true));
    assert(!WeaponPolicy::RestorationMatches({0x801,0,0},{0x801,0x802,0},true));
    // UBE winner must retain the original mod's weapon pool. Sharing an override
    // patch alone must not admit unrelated weapon owners into that pool.
    assert(WeaponPolicy::DrawOwnerMatches("PinkyNurse.esp","PinkyNurse.esp","PinkyNurse UBE patch.esp"));
    assert(WeaponPolicy::DrawOwnerMatches("PinkyNurse UBE patch.esp","PinkyNurse.esp","PinkyNurse UBE patch.esp"));
    assert(!WeaponPolicy::DrawOwnerMatches("OtherWeapons.esp","PinkyNurse.esp","SharedPatch.esp"));
    assert(!WeaponPolicy::DrawOwnerMatches("","",""));
    using A=WeaponAttachmentPolicy::Entry;
    using D=WeaponAttachmentPolicy::Decision;
    assert(WeaponAttachmentPolicy::Decide(std::vector<A>{})==D::NoPending);
    assert(WeaponAttachmentPolicy::Decide(std::vector<A>{{false,false,false}})==D::NoPending);
    assert(WeaponAttachmentPolicy::Decide(std::vector<A>{{true,true,true},{false,false,false}})==D::Flush);
    assert(WeaponAttachmentPolicy::Decide(std::vector<A>{{true,true,true},{true,true,true}})==D::Flush);
    assert(WeaponAttachmentPolicy::Decide(std::vector<A>{{true,true,true},{true,false,true}})==D::ForeignPending);
    assert(WeaponAttachmentPolicy::Decide(std::vector<A>{{true,true,false}})==D::NotHeld);
    // Regression: selecting a visible, already-equipped weapon must not detach it.
    auto operations=[&](std::uint32_t current,std::uint32_t wanted,bool same) {
        std::string calls;
        WeaponPolicy::ApplyHeldTransition(WeaponPolicy::HeldTransition(current,wanted,same),[&]{calls+='U';},[&]{calls+='E';});
        return calls;
    };
    assert(operations(0x801,0x801,true).empty());
    assert(operations(0x801,0x802,false)=="E"); // native replacement, no preliminary removal
    assert(operations(0,0x801,false)=="E");
    assert(operations(0x801,0,false)=="U");
    assert(operations(0x801,0x801,false)=="UE"); // same base, different saved individual
    assert(operations(0,0,true).empty());
    using Choice=WeaponPolicy::RegisteredChoice;
    assert(WeaponPolicy::ChooseRegistered(true,1,3,1,false,true)==Choice::Exact);
    assert(WeaponPolicy::ChooseRegistered(false,1,1,1,false,true)==Choice::SoleOwned);
    assert(WeaponPolicy::ChooseRegistered(true,0,1,1,false,true)==Choice::SoleOwned);
    assert(WeaponPolicy::ChooseRegistered(false,0,0,1,false,true)==Choice::Reject);
    assert(WeaponPolicy::ChooseRegistered(false,0,2,1,false,true)==Choice::Reject);
    assert(WeaponPolicy::ChooseRegistered(false,0,1,2,false,true)==Choice::Reject);
    assert(WeaponPolicy::ChooseRegistered(true,1,1,1,true,true)==Choice::Reject);
    assert(WeaponPolicy::ChooseRegistered(true,2,1,1,false,true)==Choice::Reject);
    // Preview recovery must never substitute another owned item for its original.
    assert(WeaponPolicy::ChooseRegistered(false,1,1,1,false,false)==Choice::Reject);
    WeaponPolicy::Validate({{"right"},{"left",false,false,true}});
    WeaponPolicy::Validate({{"right",true},{"",false,true}});
    WeaponPolicy::Validate({{"right"},{"left"}});
    for(const auto& bad:std::vector<std::vector<WeaponPolicy::Slot>>{
        {{"left",true}},{{"right",true},{"left"}},{{"right"},{"right"}},{{"left",false,true}},{{"right",false,false,true}}}) {
        bool threw=false;try{WeaponPolicy::Validate(bad);}catch(...){threw=true;}assert(threw);
    }
    assert(WeaponPolicy::MayApplyLink(WeaponPolicy::Action::ManualOutfit));
    for(auto action:{WeaponPolicy::Action::Automatic,WeaponPolicy::Action::Crafting,WeaponPolicy::Action::Bathing,WeaponPolicy::Action::Transmog})assert(!WeaponPolicy::MayApplyLink(action));
    const auto root=std::filesystem::temp_directory_path()/("OG-Weapon-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    Preset p{"Sword and shield","weapon.png",{{"Weapons.esp",0x801,"Sword","weapon","right"},{"Weapons.esp",0x802,"Shield","armor","left"}}};p.weapons=true;
    p.items[0].preferred={true,12345,55,{}};
    WritePreset(p,root/"weapon.json");const auto q=ReadPreset(root/"weapon.json");
    assert(q.weapons && q.items.size()==2 && q.items[0].hand=="right" && q.items[1].hand=="left" && q.items[0].preferred.scope==12345);
    {
        auto magic=p;magic.items[1]={"Skyrim.esm",0x12FCD,"Flames","spell","left"};
        magic.shout=Item{"Skyrim.esm",0x13E07,"Unrelenting Force","shout",""};
        WritePreset(magic,root/"magic.json");const auto saved=ReadPreset(root/"magic.json");
        assert(saved.weapons && saved.items[0].preferred.id==55 && saved.items[1].kind=="spell" && saved.items[1].hand=="left");
        assert(saved.shout && saved.shout->plugin=="Skyrim.esm" && saved.shout->localID==0x13E07);
        nlohmann::json encoded;{std::ifstream f(root/"magic.json");f>>encoded;}
        assert(encoded.at("schema")==8);
        assert(encoded.at("shout").at("kind")=="shout");
        auto legacyShout=encoded;legacyShout["shout"].erase("kind");
        {std::ofstream f(root/"old-shout.json");f<<legacyShout;}
        assert(ReadPreset(root/"old-shout.json").shout->kind=="shout");
        auto power=magic;power.shout=Item{"Skyrim.esm",0xABC,"Battle Cry","power",""};
        WritePreset(power,root/"power.json");const auto savedPower=ReadPreset(root/"power.json");
        assert(savedPower.shout && savedPower.shout->kind=="power" && savedPower.shout->localID==0xABC);
        auto badPower=power;badPower.shout->kind="spell";bool powerRejected=false;
        try{Validate(badPower);}catch(...){powerRejected=true;}assert(powerRejected);
        auto dual=magic;dual.items={magic.items[1],magic.items[1]};dual.items[0].hand="right";
        WritePreset(dual,root/"magic-dual.json");assert(ReadPreset(root/"magic-dual.json").items.size()==2);
        auto voice=magic;voice.items.clear();WritePreset(voice,root/"voice.json");assert(ReadPreset(root/"voice.json").shout);
        for(unsigned n=0;n<9;++n) {
            auto bad=magic;
            if(n==0)bad.weapons=false;
            if(n==1)bad.items[1].hand="right";
            if(n==2)bad.items[1].preferred={true,123,9,{}};
            if(n==3)bad.items[1].smithing.health=1.5f;
            if(n==4)bad.shout->plugin="../bad.esp";
            if(n==5)bad.shout->localID=0;
            if(n==6)bad.shout->kind="spell";
            if(n==7)bad.shout->hand="left";
            if(n==8)bad.items[1].hand.clear();
            bool rejected=false;try{Validate(bad);}catch(...){rejected=true;}assert(rejected);
        }
        encoded["schema"]=6;{std::ofstream f(root/"bad-schema.json");f<<encoded;}
        bool rejected=false;try{ReadPreset(root/"bad-schema.json");}catch(...){rejected=true;}assert(rejected);
        // Ordinary weapon-only files still use schema 6 and do not gain a shout.
        assert(!ReadPreset(root/"weapon.json").shout);
        WeaponPolicy::Validate({{"right",true}}); // normalized two-hand spell
        WeaponPolicy::Validate({{"right"},{"left"}}); // dual spells or weapon + spell
        bool overlap=false;try{WeaponPolicy::Validate({{"right",true},{"left"}});}catch(...){overlap=true;}assert(overlap);
        const WeaponPolicy::HeldState hands{0x12FCD,0x12FCD,0};
        assert(WeaponPolicy::CanToggleOff(true,false,false,2,true,hands,hands,false));
        assert(!WeaponPolicy::CanToggleOff(true,false,false,2,false,hands,hands,false)); // different shout
    }
    auto upgraded=p;
    upgraded.items[0].smithing={1.7f,12345,55};upgraded.items[1].smithing={1.4f,22345,56};
    WritePreset(upgraded,root/"smithing-weapons.json");
    const auto savedUpgraded=ReadPreset(root/"smithing-weapons.json");
    assert(savedUpgraded.weapons && savedUpgraded.items[0].smithing==upgraded.items[0].smithing && savedUpgraded.items[1].smithing==upgraded.items[1].smithing);
    {std::ifstream f(root/"smithing-weapons.json");nlohmann::json json;f>>json;assert(json.at("schema")==7);}
    {std::ifstream f(root/"weapon.json");nlohmann::json json;f>>json;assert(json.at("schema")==6);} // legacy remains readable
    auto roundtrip=savedUpgraded;WritePreset(roundtrip,root/"smithing-weapons-copy.json");
    assert(ReadPreset(root/"smithing-weapons-copy.json").items[0].smithing.health==1.7f);
    for(unsigned n=0;n<4;++n) {
        auto bad=upgraded;
        if(n==0){bad.items[0].kind="ammo";bad.items[0].hand.clear();}
        if(n==1){bad.weapons=false;bad.items[1].hand.clear();}
        if(n==2)bad.items[0].smithing.health=std::numeric_limits<float>::infinity();
        if(n==3)bad.items[0].smithing.health=-1.f;
        bool rejected=false;try{Validate(bad);}catch(...){rejected=true;}assert(rejected);
    }
    auto dual=p;dual.items[1]=dual.items[0];dual.items[1].hand="left";dual.items[1].preferred.id=56;
    WritePreset(dual,root/"dual.json");const auto savedDual=ReadPreset(root/"dual.json");assert(savedDual.items.size()==2 && savedDual.items[1].preferred.id==56);
    auto bow=p;bow.items[1]={"Weapons.esp",0x900,"Arrows","ammo",""};WritePreset(bow,root/"bow.json");assert(ReadPreset(root/"bow.json").items[1].kind=="ammo");
    assert(CollectionFits(0,"#weapons",false,true));
    assert(!CollectionFits(0,"",false,true) && !CollectionFits(0,"#head",false,true) && !CollectionFits(0,"#weapons",false,false));
    for(unsigned n=0;n<5;++n) {
        auto bad=p;if(n==0)bad.slotMask=4;if(n==1)bad.accessories=true;if(n==2)bad.items[1].hand="right";if(n==3)bad.weaponPhoto="weapon.png";if(n==4)bad.bathingNude=true;
        bool threw=false;try{Validate(bad);}catch(...){threw=true;}assert(threw);
    }
    Preset clothing{"Clothes","clothes.png",{{"Clothes.esp",0x800,"Body","armor",""}}};
    clothing.weaponPhoto="weapon.png";WritePreset(clothing,root/"clothes.json");assert(ReadPreset(root/"clothes.json").weaponPhoto=="weapon.png");
    Library lib;lib.labels["clothes.png"].weaponPhoto="weapon.png";WriteLibrary(lib,root/"library.json");assert(ReadLibrary(root/"library.json").labels.at("clothes.png").weaponPhoto=="weapon.png");
    lib.labels["clothes.png"].weaponPhoto="";WriteLibrary(lib,root/"library.json");const auto noLink=ReadLibrary(root/"library.json").labels.at("clothes.png").weaponPhoto;assert(noLink && noLink->empty());
    lib.labels["clothes.png"].weaponPhoto="../bad.png";bool threw=false;try{WriteLibrary(lib,root/"library.json");}catch(...){threw=true;}assert(threw);
    StudioSettings studio;assert(studio.removeUnspecifiedShield && studio.clearUnspecifiedSpells);
    studio.clearUnspecifiedSpells=false;WriteStudioSettings(studio,root/"clear-spells.json");
    assert(!ReadStudioSettings(root/"clear-spells.json").clearUnspecifiedSpells);
    studio.clearUnspecifiedSpells=true;WriteStudioSettings(studio,root/"clear-spells.json");
    assert(ReadStudioSettings(root/"clear-spells.json").clearUnspecifiedSpells);
    studio.removeUnspecifiedShield=false;WriteStudioSettings(studio,root/"studio.json");
    assert(!ReadStudioSettings(root/"studio.json").removeUnspecifiedShield);
    studio.removeUnspecifiedShield=true;WriteStudioSettings(studio,root/"studio.json");
    assert(ReadStudioSettings(root/"studio.json").removeUnspecifiedShield);
    {std::ofstream f(root/"old-studio.json");f<<R"({"schema":1,"distance":217,"height":67,"orbit":0,"pitch":0,"fov":60})";}
    assert(ReadStudioSettings(root/"old-studio.json").removeUnspecifiedShield && ReadStudioSettings(root/"old-studio.json").clearUnspecifiedSpells);
    AutoOutfitSettings settings;assert(!settings.applyLinkedWeapons);
    settings.applyLinkedWeapons=true;WriteAutoOutfitSettings(settings,root/"auto.json");
    assert(ReadAutoOutfitSettings(root/"auto.json").applyLinkedWeapons);
    {std::ofstream f(root/"old-auto.json");f<<R"({"schema":1,"slots":["","",""]})";}
    assert(!ReadAutoOutfitSettings(root/"old-auto.json").applyLinkedWeapons);
    {std::ofstream f(root/"bad-auto.json");f<<R"({"schema":1,"slots":["","",""],"applyLinkedWeapons":1})";}
    {bool rejected=false;try{ReadAutoOutfitSettings(root/"bad-auto.json");}catch(...){rejected=true;}assert(rejected);}
    WeaponPolicy::CombatWeaponOnce once;once.Observe(true);
    assert(!once.Ready(false,true,false,false));assert(once.Ready(true,true,false,false));
    once.Consume();once.Observe(true);assert(!once.Ready(true,true,false,false));
    once.Observe(false);once.Observe(true);assert(once.Ready(true,true,false,false));
    assert(!once.Ready(true,true,true,false) && !once.Ready(true,true,false,true));
    for(unsigned slot=0;slot<31;++slot) {
        assert(!WeaponPolicy::AutomaticLinkAllowed(false,slot,false));
        assert(!WeaponPolicy::AutomaticLinkAllowed(true,slot,true));
    }
    assert(WeaponPolicy::AutomaticLinkAllowed(true,0,false));
    for(unsigned slot:{4u,10u,18u,19u,20u,21u,23u,24u,25u,27u,30u})assert(!WeaponPolicy::AutomaticLinkAllowed(true,slot,false));
    // Do not allow old mixed clothing files to start equipping weapons implicitly.
    p.weapons=false;p.items[1].hand.clear();WritePreset(p,root/"legacy.json");assert(ClothingPreset(ReadPreset(root/"legacy.json")).items.size()==1);
    for(const auto& entry:std::filesystem::directory_iterator(root))std::filesystem::remove(entry.path());std::filesystem::remove(root);
}
