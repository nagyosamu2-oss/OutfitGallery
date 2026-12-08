#include "Weapons.h"
#include "WornShieldPolicy.h"
#include "MagicSelectionPolicy.h"
#include "VoiceAvailabilityPolicy.h"
#include "SpellHandPolicy.h"
#include "OutfitWeaponReturn.h"
#include "Transmog.h"
#include "ManagedItems.h"
#include "WeaponPolicy.h"
#include "WeaponAttachmentPolicy.h"
#include "WeaponGenerationPolicy.h"
#include "WeaponPairPolicy.h"
#include "AmmunitionPolicy.h"
#include "WeaponInstanceBindings.h"
#include "WeaponSmithingPolicy.h"
#include "UpgradeReproduction.h"
#include "DiagnosticSettings.h"
#include "Diagnostics.h"
#include "ModelRefreshBatch.h"
#include "ItemIdentity.h"
#include <nlohmann/json.hpp>
#include <set>
#include <random>
#undef GetObject
namespace Gallery {
extern std::atomic<bool> clearUnspecifiedSpells;
bool OStimBlocksAutomatic(RE::PlayerCharacter*);
void SetStatus(std::string);
void NotifySkippedMagic(const std::string&);
namespace {
using Json=nlohmann::json;
constexpr std::uint32_t record=0x57505256;
constexpr std::uint32_t blockedGenerationRecord=0x5747424C;
constexpr std::uint32_t bindingsRecord=0x57424944;
constexpr std::uint32_t outfitReturnRecord=0x574F5254;
OutfitWeaponReturn::State outfitReturn;
bool outfitReturnSeen{};
WeaponInstanceBindings instanceBindings;
bool bindingsRecordSeen{};
std::set<RE::FormID> blockedGeneration;
struct Preview {bool active{},recover{};Preset before;std::array<RE::FormID,2> spells{};unsigned attempts{};std::uint64_t due{};} preview;
const RE::BGSEquipSlot* Hand(const std::string& hand) {
    auto* defaults=RE::BGSDefaultObjectManager::GetSingleton();
    return defaults?defaults->GetObject<RE::BGSEquipSlot>(hand=="left"?RE::DEFAULT_OBJECT::kLeftHandEquip:RE::DEFAULT_OBJECT::kRightHandEquip):nullptr;
}
bool TwoHand(RE::TESObjectWEAP* w) {return w && (w->IsTwoHandedSword() || w->IsTwoHandedAxe() || w->IsBow() || w->IsCrossbow());}
// Game-thread reads only. Check record identity without changing the source ARMO.
bool StableShield(RE::TESObjectARMO* armor) {
    if(!armor || !armor->GetFormID() || armor->IsDeleted() || armor->IsIgnored() || armor->GetFormID()>>24==0xFF)return false;
    auto* data=RE::TESDataHandler::GetSingleton();const auto* owner=data?FormOwner(data,armor->GetFormID()):nullptr;
    return owner && data->LookupForm(LocalFormID(armor->GetFormID()),owner->GetFilename())==armor;
}
bool SupplementShield(RE::TESObjectARMO* armor) {
    return armor && armor->IsShield() && WornShieldPolicy::Eligible({armor->GetEquipSlot()==nullptr,
        armor->GetSlotMask().underlying()==(1u<<9),armor->HasKeywordString("ArmorShield"),StableShield(armor),false});
}
RE::TESForm* HeldObject(RE::Actor* actor,bool left) {
    auto* native=actor->GetEquippedObject(left);
    if(!left || native)return native;
    auto* right=actor->GetEquippedObject(false);
    const bool blocked=right && (TwoHand(right->As<RE::TESObjectWEAP>()) ||
        (right->As<RE::SpellItem>() && right->As<RE::SpellItem>()->IsTwoHanded()) || right->As<RE::TESObjectARMO>());
    if(blocked)return nullptr;
    std::vector<WornShieldPolicy::Candidate> candidates;
    RE::TESObjectARMO* candidate=nullptr;
    for(const auto& [object,data]:actor->GetInventory()) {
        auto* armor=object?object->As<RE::TESObjectARMO>():nullptr;
        if(!armor || !armor->IsShield() || data.first<=0 || !data.second || !data.second->IsWorn())continue;
        unsigned worn{};bool exact=false;
        if(data.second->extraLists)for(auto* extra:*data.second->extraLists)
            if(extra && (extra->HasType<RE::ExtraWorn>() || extra->HasType<RE::ExtraWornLeft>())){++worn;exact=extra->GetCount()==1;}
        candidates.push_back({armor->GetEquipSlot()==nullptr,armor->GetSlotMask().underlying()==(1u<<9),armor->HasKeywordString("ArmorShield"),StableShield(armor),worn==1 && exact});
        candidate=armor;
    }
    return WornShieldPolicy::CanSupplement(false,blocked,candidates)?candidate:nullptr;
}
void LogShieldSnapshot(RE::Actor* actor,RE::TESForm* effectiveLeft) {
    bool refused=false;
    auto* right=actor->GetEquippedObject(false);auto* left=actor->GetEquippedObject(true);
    SKSE::log::info("OG-SHIELD-COMMON2 snapshot rawRight={:08X} rawLeft={:08X} effectiveLeft={:08X} supplement={}",
        right?right->GetFormID():0,left?left->GetFormID():0,effectiveLeft?effectiveLeft->GetFormID():0,!left && effectiveLeft);
    for(const auto& [object,data]:actor->GetInventory()) {
        auto* armor=object?object->As<RE::TESObjectARMO>():nullptr;
        if(!armor || data.first<=0 || !data.second || !data.second->IsWorn())continue;
        if(!armor->IsShield() && !(armor->GetSlotMask().underlying()&(1u<<9)))continue;
        unsigned worn{},wornLeft{};bool exact=true;
        if(data.second->extraLists)for(auto* extra:*data.second->extraLists)if(extra) {
            const bool a=extra->HasType<RE::ExtraWorn>(),b=extra->HasType<RE::ExtraWornLeft>();
            worn+=a;wornLeft+=b;if(a || b)exact&=extra->GetCount()==1;
        }
        refused|=SupplementShield(armor) && effectiveLeft!=armor;
        const auto* slot=armor->GetEquipSlot();
        SKSE::log::info("OG-SHIELD-COMMON2 worn form={:08X} name={} nativeShield={} mask={:08X} equipType={:08X} eligible={} worn={} wornLeft={} exactCount={}",
            armor->GetFormID(),armor->GetName()?armor->GetName():"",armor->IsShield(),armor->GetSlotMask().underlying(),slot?slot->GetFormID():0,SupplementShield(armor),worn,wornLeft,exact);
    }
    if(refused) {
        SKSE::log::warn("OG-SHIELD-COMMON2 snapshot refused: eligible worn shield cannot be represented without ambiguity or hand conflict");
        throw std::runtime_error("Weapon instance cannot be identified safely");
    }
}
void Target(RE::Actor* actor,bool automaticCombat=false) {
    if(!actor || actor->GetFormID()!=0x14 || actor->IsDead() || actor->IsDisabled() || (actor->IsInCombat() && !automaticCombat))
        throw std::runtime_error("Weapon trial requires the living player outside combat.");
    if(automaticCombat) {
        const auto* state=actor->AsActorState();const auto weaponState=state->GetWeaponState();
        if(actor->IsAttacking() || actor->IsInKillMove() || actor->IsInRagdollState() || state->IsUnconscious() || state->IsStaggered() ||
           !actor->GetActorRuntimeData().currentProcess || (weaponState!=RE::WEAPON_STATE::kDrawn && weaponState!=RE::WEAPON_STATE::kSheathed))
            throw std::runtime_error("Waiting for stable equipment before weapon change");
    }
    if(BathingBlocksEquipment(actor) || OStimBlocksAutomatic(RE::PlayerCharacter::GetSingleton()))throw std::runtime_error("Weapon changes are suspended during bathing or scenes.");
}
Item EncodeWeapon(RE::TESBoundObject* object,const std::string& hand) {
    auto* data=RE::TESDataHandler::GetSingleton();
    auto* owner=data?FormOwner(data,object->GetFormID()):nullptr;
    if(!owner || object->GetFormID()>>24==0xFF)throw std::runtime_error("Cannot register a dynamic weapon");
    return {std::string(owner->GetFilename()),LocalFormID(object->GetFormID()),object->GetName()?object->GetName():"Weapon",object->As<RE::TESAmmo>()?"ammo":object->As<RE::TESObjectWEAP>()?"weapon":"armor",hand};
}
RE::ExtraDataList* WornExtra(RE::Actor* actor,RE::TESBoundObject* object,bool left) {
    auto inventory=actor->GetInventory([&](RE::TESBoundObject& o){return &o==object;});
    const auto it=inventory.find(object);if(it==inventory.end() || !it->second.second || !it->second.second->extraLists)return nullptr;
    RE::ExtraDataList* found=nullptr;
    for(auto* extra:*it->second.second->extraLists)if(extra && (object->As<RE::TESObjectWEAP>()?
        (left?extra->HasType<RE::ExtraWornLeft>():extra->HasType<RE::ExtraWorn>()):(extra->HasType<RE::ExtraWorn>() || (SupplementShield(object->As<RE::TESObjectARMO>()) && extra->HasType<RE::ExtraWornLeft>())))) {
        if(found)throw std::runtime_error("Ambiguous worn weapon instance");found=extra;
    }
    return found;
}
void Remember(Item& item,RE::Actor* actor,RE::ExtraDataList* extra) {
    if(!extra || extra->GetCount()!=1)throw std::runtime_error("Weapon instance cannot be identified safely");
    item.preferred=RememberOwnedInstance(actor,extra);
    if(!item.preferred.id || !item.preferred.scope)throw std::runtime_error("Weapon identity belongs to another scope; this trial will not replace it");
    item.preferred.signature.clear(); // exact instance only, never regenerate or substitute
}
bool MagicHands(const Preset& p) {
    return std::any_of(p.items.begin(),p.items.end(),[](const auto& i){return i.kind=="spell";});
}
RE::SpellItem* CheckedSpell(RE::Actor* actor,const Item& item,bool strict=true) {
    auto* form=ResolveItem(item);auto* spell=form?form->As<RE::SpellItem>():nullptr;
    if(!spell || spell->IsDeleted() || spell->IsIgnored() || !actor->HasSpell(spell)) {
        if(!strict)return nullptr;
        throw std::runtime_error("Registered spell is unavailable or not learned: "+item.name);
    }
    if(spell->GetSpellType()!=RE::MagicSystem::SpellType::kSpell || !Hand(item.hand))
        throw std::runtime_error("Registered spell cannot use this hand: "+item.name);
    auto* slot=spell->GetEquipSlot();auto* defaults=RE::BGSDefaultObjectManager::GetSingleton();
    const auto* either=defaults?defaults->GetObject<RE::BGSEquipSlot>(RE::DEFAULT_OBJECT::kEitherHandEquip):nullptr;
    if(!slot || (!spell->IsTwoHanded() && slot!=Hand(item.hand) && slot!=either))
        throw std::runtime_error("Registered spell cannot use this hand: "+item.name);
    return spell;
}
RE::TESForm* SelectedVoice(RE::Actor* actor) {
    // The menu's selected voice is not AIProcess::high->currentShout.
    // Read the runtime-varying Actor structure through CommonLib's accessor.
    return actor->GetActorRuntimeData().selectedPower;
}
bool IsPower(RE::SpellItem* spell) {
    return spell && (spell->GetSpellType()==RE::MagicSystem::SpellType::kPower ||
                     spell->GetSpellType()==RE::MagicSystem::SpellType::kLesserPower);
}
const RE::BGSEquipSlot* VoiceSlot() {
    auto* defaults=RE::BGSDefaultObjectManager::GetSingleton();
    return defaults?defaults->GetObject<RE::BGSEquipSlot>(RE::DEFAULT_OBJECT::kVoiceEquip):nullptr;
}
RE::TESForm* CheckedVoice(RE::Actor* actor,const Preset& source,bool strict=true) {
    if(!source.shout)return nullptr;
    if(source.shout->kind!="shout" && source.shout->kind!="power")throw std::runtime_error("Invalid weapon set");
    auto* form=ResolveItem(*source.shout);
    auto* shout=form?form->As<RE::TESShout>():nullptr;
    auto* power=form?form->As<RE::SpellItem>():nullptr;
    const bool learned=source.shout->kind=="shout"?(shout && actor->HasShout(shout)):
        source.shout->kind=="power" && IsPower(power) && VoiceSlot() && actor->HasSpell(power);
    if(!form || form->IsDeleted() || form->IsIgnored() || !learned) {
        if(VoiceAvailabilityPolicy::MustFail(strict,!source.items.empty()))
            throw std::runtime_error("Registered shout or power is unavailable or not learned: "+source.shout->name);
        GALLERY_DIAG("OG-MAGIC skip unavailable voice plugin={} local={:06X} kind={} name={} resolved={} learned={}; keep current voice",source.shout->plugin,source.shout->localID,source.shout->kind,source.shout->name,form!=nullptr,learned);
        return nullptr;
    }
    return form;
}
void ApplyVoice(RE::Actor* actor,RE::TESForm* voice) {
    if(!voice || SelectedVoice(actor)==voice)return;
    auto* manager=RE::ActorEquipManager::GetSingleton();
    if(!manager)throw std::runtime_error("Equipment manager unavailable");
    if(auto* shout=voice->As<RE::TESShout>())manager->EquipShout(actor,shout);
    else if(auto* power=voice->As<RE::SpellItem>();IsPower(power))manager->EquipSpell(actor,power,VoiceSlot());
}
Item EncodeMagic(RE::TESForm* form,const std::string& kind,const std::string& hand={}) {
    const auto* owner=ItemOwner(form);
    if(form->GetFormID()>>24==0xFF)throw std::runtime_error("Cannot register a dynamic spell or shout");
    return {std::string(owner->GetFilename()),LocalFormID(form->GetFormID()),form->GetName()?form->GetName():"Magic",kind,hand};
}
struct Planned {Item item;RE::TESBoundObject* object{};};
struct Verification {std::vector<Planned> plan;std::uint64_t due{};unsigned attempts{};bool removing{};RE::TESForm* voice{};bool magicHands{},voiceOnly{};} verification;
WeaponPolicy::HeldState HeldEquipmentState(RE::Actor* actor,bool includeSpells=false) {
    const auto held=[&](RE::TESForm* form) -> RE::FormID {
        if(!form)return 0;
        const auto* shield=form->As<RE::TESObjectARMO>();
        return (includeSpells && form->As<RE::SpellItem>()) || form->As<RE::TESObjectWEAP>() || (shield && shield->IsShield())?form->GetFormID():0;
    };
    const auto* ammo=actor->GetCurrentAmmo();
    return {held(HeldObject(actor,false)),held(HeldObject(actor,true)),ammo?ammo->GetFormID():0};
}
bool WornShield(RE::Actor* actor) {
    for(const auto& [object,data]:actor->GetInventory())
        if(object && data.first>0 && data.second && data.second->IsWorn())
            if(auto* armor=object->As<RE::TESObjectARMO>();armor && armor->IsShield())return true;
    return false;
}
void ObserveWeapons() {
    if(!verification.due || GetTickCount64()<verification.due)return;
    auto* actor=RE::PlayerCharacter::GetSingleton();
    if(!actor || !actor->Get3D() || actor->IsDead() || actor->IsInCombat() || BathingBlocksEquipment(actor) || OStimBlocksAutomatic(actor)) {verification={};return;}
    LogWeaponModels(actor,"settled");
    bool matched=true;
    if(verification.removing) {
        const auto actual=HeldEquipmentState(actor,verification.magicHands);
        matched=WeaponPolicy::RestorationMatches({},actual,false);
        SKSE::log::info("OG-WEAPON verify removal right={:08X} left={:08X} ammo={:08X} matched={}",actual.right,actual.left,actual.ammo,matched);
    }
    for(const auto& p:verification.plan) {
        const bool ammo=p.item.kind=="ammo";
        auto* actual=ammo?static_cast<RE::TESForm*>(actor->GetCurrentAmmo()):HeldObject(actor,p.item.hand=="left");
        auto* extra=ammo || p.item.kind=="spell"?nullptr:WornExtra(actor,p.object,p.item.hand=="left");
        const auto* id=extra?extra->GetByType<RE::ExtraUniqueID>():nullptr;
        const bool same=actual==p.object && (!p.item.preferred.custom || (id && id->uniqueID==p.item.preferred.id && id->baseID==0x14));
        matched&=same;
        GALLERY_DIAG("OG-WEAPON verify plugin={} hand={} expected={:08X} actual={:08X} uid={} matched={}",p.item.plugin,p.item.hand,p.object->GetFormID(),actual?actual->GetFormID():0,p.item.preferred.id,same);
    }
    if(verification.magicHands && !verification.removing && !verification.voiceOnly) {
        bool twoHandSpell=false;
        for(const auto& item:verification.plan)if(item.item.kind=="spell" && item.item.hand=="right")twoHandSpell=item.object->As<RE::SpellItem>()->IsTwoHanded();
        for(bool left:{true,false}) {
            const bool target=std::any_of(verification.plan.begin(),verification.plan.end(),[&](const auto& p){return p.item.kind!="ammo" && p.item.hand==(left?"left":"right");});
            if(!SpellHandPolicy::Clear(true,target,left && twoHandSpell))continue;
            const auto* current=actor->GetEquippedObject(left);const bool remaining=current && current->As<RE::SpellItem>();
            matched&=!remaining;
            GALLERY_DIAG("OG-MAGIC verify empty hand={} actual={:08X} spellRemaining={}",left?"left":"right",current?current->GetFormID():0,remaining);
        }
    }
    const bool wantsShield=std::any_of(verification.plan.begin(),verification.plan.end(),[](const auto& p){return p.item.kind=="armor";});
    if(verification.voice)matched&=SelectedVoice(actor)==verification.voice;
    if(!wantsShield && !verification.voiceOnly) {
        const bool worn=WornShield(actor);matched&=!worn;
        SKSE::log::info("OG-WEAPON verify shieldAbsent={} (worn armor inventory)",!worn);
    }
    if(!matched && ++verification.attempts<3) {verification.due=GetTickCount64()+250;return;}
    if(!matched)SetStatus(verification.removing?"Weapon removal was not confirmed. See OG-WEAPON in OutfitGallery.log.":"Weapon equip was not confirmed. See OG-WEAPON in OutfitGallery.log.");
    const bool reclaim=matched && !verification.voiceOnly;
    verification={};
    if(reclaim)try {ReclaimManagedItems(actor,false);}catch(const std::exception& e){SKSE::log::warn("OG-WEAPON reclaim deferred: {}",e.what());}
}
std::vector<Planned> Plan(RE::Actor* actor,const Preset& source,bool allowSoleOwned=false,const std::set<RE::FormID>& fresh={},bool automaticCombat=false,bool resolveBindings=false) {
    Target(actor,automaticCombat);
    if(!source.weapons || source.items.size()>4 || source.slotMask || source.accessories || source.exchangeSlots || source.bathingNude)
        throw std::runtime_error("Invalid weapon set");
    auto inventory=actor->GetInventory();
    std::map<RE::TESBoundObject*,int> needed;
    std::set<std::pair<std::uint64_t,unsigned>> selectedIDs;
    std::vector<Planned> result;std::vector<WeaponPolicy::Slot> slots;
    for(auto item:source.items) {
        if(item.kind=="spell") {
            auto* spell=CheckedSpell(actor,item);slots.push_back({item.hand,spell->IsTwoHanded(),false,false});
            result.push_back({std::move(item),spell});continue;
        }
        auto* f=ResolveItem(item);auto* object=f?f->As<RE::TESBoundObject>():nullptr;
        auto* weapon=object?object->As<RE::TESObjectWEAP>():nullptr;
        auto* armor=object?object->As<RE::TESObjectARMO>():nullptr;
        auto* ammo=object?object->As<RE::TESAmmo>():nullptr;
        if(!object || (item.kind=="weapon"?!weapon:item.kind=="ammo"?!ammo:!(armor && armor->IsShield())))
            throw std::runtime_error("Missing or changed weapon/shield: "+item.name);
        if(!ammo && !Hand(item.hand))throw std::runtime_error("Weapon hand unavailable");
        slots.push_back({item.hand,TwoHand(weapon),ammo!=nullptr,armor!=nullptr});
        const auto it=inventory.find(object);
        if(it==inventory.end() || it->second.first<++needed[object])throw std::runtime_error("Weapon is not owned: "+item.name);
        if(!ammo && (!fresh.contains(object->GetFormID()) || item.preferred.custom)) {
            if(!Hand(item.hand))throw std::runtime_error("Weapon hand unavailable");
            if(item.preferred.custom) {
                // Only saved-set selection resolves bindings. Live snapshots,
                // restoration and the final concrete plan never substitute IDs.
                if(const auto bound=instanceBindings.Find(object->GetFormID(),item.preferred,resolveBindings);
                   bound && PreferredScope(bound->id)==bound->scope) {
                    SKSE::log::info("OG-WEAPON binding resolve form={:08X} savedUID={} selectedUID={} selectedScope={}",object->GetFormID(),item.preferred.id,bound->id,bound->scope);
                    item.preferred=*bound; // Still requires one exact owned instance below.
                }
                unsigned found{};
                if(it->second.second && it->second.second->extraLists)for(auto* extra:*it->second.second->extraLists)if(extra && extra->GetCount()==1) {
                    const auto* id=extra->GetByType<RE::ExtraUniqueID>();
                    if(id && id->baseID==0x14 && id->uniqueID==item.preferred.id)++found;
                }
                const auto choice=WeaponPolicy::ChooseRegistered(item.preferred.id && item.preferred.scope && PreferredScope(item.preferred.id)==item.preferred.scope,
                    found,it->second.first,needed[object],selectedIDs.contains({item.preferred.scope,item.preferred.id}),allowSoleOwned);
                if(choice==WeaponPolicy::RegisteredChoice::Reject) {
                    SKSE::log::warn("OG-WEAPON identity refused plugin={} item={} savedUID={} savedScope={} currentScope={} exactMatches={} owned={} uses={} soleOwnedAllowed={}",
                        item.plugin,item.name,item.preferred.id,item.preferred.scope,PreferredScope(item.preferred.id),found,it->second.first,needed[object],allowSoleOwned);
                    throw std::runtime_error("Weapon instance is unavailable or ambiguous; equip the intended weapon and register its set again: "+item.name);
                }
                if(choice==WeaponPolicy::RegisteredChoice::SoleOwned) {
                    RE::ExtraDataList* only=nullptr;
                    if(it->second.second && it->second.second->extraLists)for(auto* extra:*it->second.second->extraLists)if(extra && extra->GetCount()>0) {
                        if(only || extra->GetCount()!=1)throw std::runtime_error("Ambiguous weapon stack; equip and register it first");
                        only=extra;
                    }
                    const auto saved=item.preferred;
                    item.preferred={};
                    if(only)Remember(item,actor,only);
                    SKSE::log::info("OG-WEAPON sole-owned selection plugin={} item={} savedUID={} savedScope={} selectedUID={} selectedScope={}; using existing item without recreation",
                        item.plugin,item.name,saved.id,saved.scope,item.preferred.id,item.preferred.scope);
                }
                if(item.preferred.custom && !selectedIDs.emplace(item.preferred.scope,item.preferred.id).second)
                    throw std::runtime_error("Registered weapon instance is missing or duplicated");
            }else if(it->second.second && it->second.second->extraLists) {
                RE::ExtraDataList* chosen=nullptr;
                for(auto* extra:*it->second.second->extraLists)if(extra && extra->GetCount()==1) {
                    const auto* id=extra->GetByType<RE::ExtraUniqueID>();
                    if(id && selectedIDs.contains({PreferredScope(id->uniqueID),id->uniqueID}))continue;
                    chosen=extra;break;
                }
                if(chosen) {Remember(item,actor,chosen);selectedIDs.emplace(item.preferred.scope,item.preferred.id);}
                else if(it->second.second->extraLists->size())throw std::runtime_error("Ambiguous weapon stack; equip and register it first");
            }
        }
        result.push_back({std::move(item),object});
    }
    WeaponPolicy::Validate(slots);return result;
}
struct Selection {MagicSkipReport skipped;Preset preset;std::vector<RE::TESBoundObject*> missing;std::vector<RE::TESAmmo*> ammunition;bool missingAmmo{};std::map<RE::TESBoundObject*,int> pairs;};
Selection AnalyzeSelection(RE::Actor* actor,const Preset& original,bool generate,bool automaticCombat=false,bool replenishAmmo=false) {
    Target(actor,automaticCombat);
    if(!original.weapons || (original.items.empty() && !original.shout) || original.items.size()>4 || original.slotMask || original.accessories || original.exchangeSlots || original.bathingNude)
        throw std::runtime_error("Invalid weapon set");
    auto available=FilterAvailableMagic(original,[&](const Item& item){return CheckedSpell(actor,item,false)!=nullptr;},[&](const Preset& preset){return CheckedVoice(actor,preset,false)!=nullptr;});
    const auto& source=available.preset;
    if(source.items.empty() && !source.shout){Selection result;result.preset=source;result.skipped=std::move(available.skipped);return result;}
    const auto* availableVoice=CheckedVoice(actor,source,false);
    const auto inventory=actor->GetInventory();
    std::vector<RE::TESBoundObject*> objects;std::vector<WeaponPolicy::Slot> slots;
    std::map<RE::TESBoundObject*,unsigned> needed;
    for(const auto& item:source.items) {
        if(item.kind=="spell") {
            auto* spell=CheckedSpell(actor,item);objects.push_back(spell);slots.push_back({item.hand,spell->IsTwoHanded(),false,false});continue;
        }
        auto* f=ResolveItem(item);auto* object=f?f->As<RE::TESBoundObject>():nullptr;
        auto* weapon=object?object->As<RE::TESObjectWEAP>():nullptr;
        auto* armor=object?object->As<RE::TESObjectARMO>():nullptr;
        auto* ammo=object?object->As<RE::TESAmmo>():nullptr;
        if(!object || (item.kind=="weapon"?!weapon:item.kind=="ammo"?!ammo:!(armor && armor->IsShield())))
            throw std::runtime_error("Missing or changed weapon/shield: "+item.name);
        if(!ammo && !Hand(item.hand))throw std::runtime_error("Weapon hand unavailable");
        objects.push_back(object);++needed[object];slots.push_back({item.hand,TwoHand(weapon),ammo!=nullptr,armor!=nullptr});
    }
    WeaponPolicy::Validate(slots);
    RE::TESObjectWEAP* ranged=nullptr;
    if(replenishAmmo)for(std::size_t n=0;n<source.items.size();++n)if(source.items[n].hand=="right")ranged=objects[n]->As<RE::TESObjectWEAP>();
    Selection result;result.skipped=std::move(available.skipped);result.preset=source;result.preset.items.clear();Preset owned=source;owned.items.clear();std::vector<std::size_t> ownedIndices;
    // A same-base one-handed pair is resolved as a unit. Never choose two
    // arbitrary owned copies when saved identities are missing.
    for(const auto& [object,uses]:needed)if(uses==2) {
        auto* weapon=object->As<RE::TESObjectWEAP>();
        if(!weapon || TwoHand(weapon))continue;
        const auto found=inventory.find(object);const int count=found==inventory.end()?0:found->second.first;
        bool exact=count>=2,registered=true;std::set<std::pair<std::uint64_t,unsigned>> ids,savedIDs;
        for(std::size_t n=0;n<source.items.size();++n)if(objects[n]==object) {
            const auto& item=source.items[n];auto preferred=item.preferred;
            registered&=WeaponInstanceBindings::Valid(preferred) && savedIDs.emplace(preferred.scope,preferred.id).second;
            if(const auto bound=instanceBindings.Find(object->GetFormID(),preferred);bound && PreferredScope(bound->id)==bound->scope)preferred=*bound;
            unsigned matches{};
            if(found!=inventory.end() && found->second.second && found->second.second->extraLists)
                for(auto* extra:*found->second.second->extraLists)if(extra && extra->GetCount()==1)
                    if(const auto* uid=extra->GetByType<RE::ExtraUniqueID>();uid && uid->baseID==0x14 && uid->uniqueID==preferred.id)++matches;
            exact&=WeaponInstanceBindings::Valid(preferred) && PreferredScope(preferred.id)==preferred.scope && matches==1 && ids.emplace(preferred.scope,preferred.id).second;
        }
        const bool ordinary=object->GetFormID()>>24!=0xFF && !object->IsDeleted() && !object->IsIgnored() && weapon->GetPlayable() && !weapon->IsBound();
        if(registered && WeaponPairPolicy::Decide(count,exact,generate,ordinary,blockedGeneration.contains(object->GetFormID()))==WeaponPairPolicy::Decision::CreatePair)
            result.pairs.emplace(object,count);
    }
    for(std::size_t n=0;n<source.items.size();++n) {
        auto item=source.items[n];auto* object=objects[n];
        if(item.kind=="spell") {ownedIndices.push_back(result.preset.items.size());owned.items.push_back(item);result.preset.items.push_back(std::move(item));continue;}
        if(result.pairs.contains(object)) {
            if(std::find(result.missing.begin(),result.missing.end(),object)==result.missing.end())result.missing.push_back(object);
            item.preferred={};result.preset.items.push_back(std::move(item));continue;
        }
        const auto found=inventory.find(object);
        const int count=found==inventory.end()?0:found->second.first;
        auto* weapon=object->As<RE::TESObjectWEAP>();
        auto* shield=object->As<RE::TESObjectARMO>();
        const bool ordinary=object->GetFormID()>>24!=0xFF && !object->IsDeleted() && !object->IsIgnored() &&
            ((weapon && weapon->GetPlayable() && !weapon->IsBound()) || (shield && shield->IsShield() && shield->GetPlayable()));
        auto* ammo=object->As<RE::TESAmmo>();
        const bool compatible=ammo && ranged && AmmunitionPolicy::Compatible(ranged->IsBow(),ranged->IsCrossbow(),ammo->IsBolt());
        const bool ordinaryAmmo=replenishAmmo && ammo && object->GetFormID()>>24!=0xFF && !object->IsDeleted() && !object->IsIgnored() && ammo->GetPlayable();
        if(AmmunitionPolicy::TopUp(replenishAmmo,compatible,ordinaryAmmo,count)>0) {
            result.ammunition.push_back(ammo);
            if(count==0){result.missingAmmo=true;item.preferred={};result.preset.items.push_back(std::move(item));continue;}
        }
        const auto decision=WeaponGenerationPolicy::Decide(count,needed[object],item.kind=="ammo",generate,blockedGeneration.contains(object->GetFormID()),ordinary);
        if(decision==WeaponGenerationPolicy::Decision::Refuse)
            throw std::runtime_error("Weapon is unavailable, ambiguous or generation is blocked: "+item.name);
        if(decision==WeaponGenerationPolicy::Decision::OmitAmmo) {
            SKSE::log::info("OG-WEAPON missing ammunition omitted: {}; no ammo generated",item.name);continue;
        }
        if(decision==WeaponGenerationPolicy::Decision::Create) {item.preferred={};result.missing.push_back(object);}
        else {ownedIndices.push_back(result.preset.items.size());owned.items.push_back(item);}
        result.preset.items.push_back(std::move(item));
    }
    if(result.preset.items.empty() && !availableVoice) {
        if(!result.skipped.names.empty())return result;
        throw std::runtime_error("No available weapon/shield or owned ammunition in this set");
    }
    const auto ownedPlan=Plan(actor,owned,true,{},automaticCombat,true);
    for(std::size_t n=0;n<ownedPlan.size();++n)result.preset.items[ownedIndices[n]]=ownedPlan[n].item;
    return result;
}
RE::ExtraDataList* ResolveExtra(RE::Actor* actor,const Planned& plan) {
    if(!plan.item.preferred.custom)return nullptr;
    auto inventory=actor->GetInventory([&](RE::TESBoundObject& o){return &o==plan.object;});
    const auto it=inventory.find(plan.object);
    if(it!=inventory.end() && it->second.second && it->second.second->extraLists)for(auto* extra:*it->second.second->extraLists)if(extra) {
        const auto* id=extra->GetByType<RE::ExtraUniqueID>();
        if(id && id->baseID==0x14 && id->uniqueID==plan.item.preferred.id && extra->GetCount()==1)return extra;
    }
    throw std::runtime_error("Weapon identity changed during equip");
}
bool AlreadyHeld(RE::Actor* actor,const Planned& p) {
    if(p.item.kind=="ammo")return actor->GetCurrentAmmo()==p.object;
    if(HeldObject(actor,p.item.hand=="left")!=p.object)return false;
    if(p.item.kind=="spell" || !p.item.preferred.custom)return true;
    auto* extra=WornExtra(actor,p.object,p.item.hand=="left");
    const auto* id=extra?extra->GetByType<RE::ExtraUniqueID>():nullptr;
    return id && id->baseID==0x14 && id->uniqueID==p.item.preferred.id;
}
void AttachSelectedQueuedModels(RE::Actor* actor,const std::vector<Planned>& plan) {
    auto* player=RE::PlayerCharacter::GetSingleton();
    auto* camera=RE::PlayerCamera::GetSingleton();
    if(actor!=player || !player || !player->Get3D() || !camera || !camera->IsInFreeCameraMode() ||
       player->IsDead() || player->IsInCombat() || BathingBlocksEquipment(player) || OStimBlocksAutomatic(player))return;
    // Measured native routine, not a camera transition or a hand-written drain.
    // ID 40439, its body and ABI were verified on 1.6.1170 only. Resolve nothing
    // on other runtimes, even when the Address Library contains the same ID.
    if(REL::Module::get().version()!=REL::Version(1,6,1170,0)) {
        SKSE::log::info("OG-WEAPON attachment skipped: native queue routine not validated on this runtime");return;
    }
    std::vector<WeaponAttachmentPolicy::Entry> entries;
    unsigned pending{};
    static_assert(offsetof(RE::PlayerCharacter::PLAYER_RUNTIME_DATA,queuedWeaponAttachs)==0x358);
    auto& queue=player->GetPlayerRuntimeData().queuedWeaponAttachs;
    static_assert(sizeof(queue)/sizeof(queue[0])==10);
    for(const auto& q:queue)for(bool left:{false,true}) {
        const auto* weapon=left?q.leftHandWeapon:q.rightHandWeapon;
        const bool selected=weapon && std::any_of(plan.begin(),plan.end(),[&](const auto& p){return p.item.kind=="weapon" && p.object==weapon;});
        entries.push_back({weapon!=nullptr,selected,weapon && player->GetEquippedObject(left)==weapon});
        pending+=weapon!=nullptr;
    }
    const auto decision=WeaponAttachmentPolicy::Decide(entries);
    SKSE::log::info("OG-WEAPON attachment pending={} decision={} (0=empty 1=flush 2=foreign 3=not-held)",pending,static_cast<unsigned>(decision));
    if(decision!=WeaponAttachmentPolicy::Decision::Flush)return;
    using Flush=void(*)(RE::PlayerCharacter*);
    static REL::Relocation<Flush> flush{REL::ID(40439)};
    DWORD64 image{};
    const auto* range=RtlLookupFunctionEntry(flush.address(),&image,nullptr);
    constexpr std::size_t measuredSize=0x128;
    if(!range || image!=REL::Module::get().base() || image+range->BeginAddress!=flush.address() || range->EndAddress-range->BeginAddress!=measuredSize ||
       WeaponAttachmentPolicy::BodyHash({reinterpret_cast<const std::uint8_t*>(flush.address()),measuredSize})!=0xEC70651749347764ull) {
        SKSE::log::warn("OG-WEAPON attachment skipped: native queue routine body differs from measured 1.6.1170; no call made");return;
    }
    // Called once from the existing game-thread equipment task. The engine owns
    // attachment, animation update and clearing its queue; do not write the queue.
    LogWeaponModels(actor,"before-queued-attach");
    flush(player);
    LogWeaponModels(actor,"after-queued-attach");
}
// Engine unequip-by-hand entry point, cross-checked against Wheeler Utils::Slot::UnEquipSpell.
// Actor::DeselectSpell does not provide a hand and is not this equipment operation.
void UnequipHandSpell(RE::Actor* actor,RE::SpellItem* spell,bool left) {
    auto* manager=RE::ActorEquipManager::GetSingleton();
    if(!actor || !manager || !spell || actor->GetEquippedObject(left)!=spell)return;
    using Fn=void (*)(RE::ActorEquipManager*,RE::Actor*,RE::SpellItem*,int);
    static REL::Relocation<Fn> unequip{RELOCATION_ID(37947,38903)};
    unequip(manager,actor,spell,left?0:1);
    GALLERY_DIAG("OG-MAGIC unequip hand={} spell={:08X}",left?"left":"right",spell->GetFormID());
}
void ApplyPlan(RE::Actor* actor,const std::vector<Planned>& plan,bool clearSpells=false) {
    auto* manager=RE::ActorEquipManager::GetSingleton();if(!manager)throw std::runtime_error("Equipment manager unavailable");
    LogWeaponModels(actor,"before-delta");
    unsigned removed{},equipped{},kept{};bool shieldChanged=false;
    const auto shieldInHand=[&]() -> RE::TESObjectARMO* {
        auto* form=HeldObject(actor,true);auto* armor=form?form->As<RE::TESObjectARMO>():nullptr;
        return armor && armor->IsShield()?armor:nullptr;
    };
    auto* oldShield=shieldInHand();
    const auto desired=[&](const std::string& hand)->const Planned* {
        for(const auto& p:plan)if(p.item.kind!="ammo" && p.item.hand==hand)return &p;
        return nullptr;
    };
    const auto* right=desired("right");
    std::set<RE::FormID> removedShields;
    const bool wantsShield=std::any_of(plan.begin(),plan.end(),[](const auto& p){return p.item.kind=="armor";});
    if(!wantsShield) {
        // A sheathed/back-mounted shield may remain worn without being exposed
        // by GetEquippedObject(left). Inspect armor state as well as hand state.
        std::vector<RE::TESObjectARMO*> worn;
        for(const auto& [object,data]:actor->GetInventory())
            if(object && data.first>0 && data.second && data.second->IsWorn())
                if(auto* armor=object->As<RE::TESObjectARMO>();armor && armor->IsShield())worn.push_back(armor);
        for(auto* shield:worn) {
            auto* extra=WornExtra(actor,shield,true); // reacquire each native mutation
            if(!extra)throw std::runtime_error("Worn shield instance could not be identified safely");
            manager->UnequipObject(actor,shield,extra,1,nullptr,false,false,false,true);
            removedShields.insert(shield->GetFormID());
            ++removed;shieldChanged=true;
            SKSE::log::info("OG-WEAPON no-shield set unequips worn shield form={:08X}",shield->GetFormID());
        }
    }
    // Only empty target hands require explicit removal. Native EquipObject owns
    // replacement of a different base weapon; do not first create an empty hand.
    for(bool left:{true,false}) {
        if(desired(left?"left":"right"))continue;
        auto* f=HeldObject(actor,left);auto* object=f?f->As<RE::TESBoundObject>():nullptr;
        if(object && removedShields.contains(object->GetFormID()))continue;
        const bool covered=left && right && right->item.kind=="spell" && right->object->As<RE::SpellItem>()->IsTwoHanded();
        if(object && object->As<RE::SpellItem>() && SpellHandPolicy::Clear(clearSpells,false,covered)) {
            UnequipHandSpell(actor,object->As<RE::SpellItem>(),left);++removed;continue;
        }
        // A two-handed weapon replaces ordinary left-hand equipment itself,
        // but its previously selected spell must be explicitly unequipped above.
        if(left && right && TwoHand(right->object->As<RE::TESObjectWEAP>()))continue;
        if(!object || (!object->As<RE::TESObjectWEAP>() && !(object->As<RE::TESObjectARMO>() && object->As<RE::TESObjectARMO>()->IsShield())))continue;
        if(left && TwoHand(object->As<RE::TESObjectWEAP>()))continue;
        shieldChanged|=object->As<RE::TESObjectARMO>() && object->As<RE::TESObjectARMO>()->IsShield();
        manager->UnequipObject(actor,object,WornExtra(actor,object,left),1,object->As<RE::TESObjectWEAP>()?Hand(left?"left":"right"):nullptr,false,false,false,true);++removed;
    }
    const bool wantsAmmo=std::any_of(plan.begin(),plan.end(),[](const auto& p){return p.item.kind=="ammo";});
    if(!wantsAmmo)if(auto* ammo=actor->GetCurrentAmmo()) {manager->UnequipObject(actor,ammo,nullptr,1,nullptr,false,false,false,true);++removed;}
    for(const auto& p:plan) {
        if(p.item.kind=="spell") {
            if(AlreadyHeld(actor,p)){++kept;continue;}
            manager->EquipSpell(actor,p.object->As<RE::SpellItem>(),Hand(p.item.hand));++equipped;continue;
        }
        const bool ammo=p.item.kind=="ammo";
        auto* current=ammo?static_cast<RE::TESForm*>(actor->GetCurrentAmmo()):HeldObject(actor,p.item.hand=="left");
        const auto change=WeaponPolicy::HeldTransition(current?current->GetFormID():0,p.object->GetFormID(),AlreadyHeld(actor,p));
        if(change==WeaponPolicy::HeldChange::Keep){++kept;continue;}
        shieldChanged|=p.item.kind=="armor";
        WeaponPolicy::ApplyHeldTransition(change,[&] {
            manager->UnequipObject(actor,p.object,WornExtra(actor,p.object,p.item.hand=="left"),1,p.item.kind=="weapon"?Hand(p.item.hand):nullptr,false,false,false,true);++removed;
        },[&] {
            auto* extra=ResolveExtra(actor,p); // reacquire after every native mutation
            manager->EquipObject(actor,p.object,extra,1,p.item.kind=="weapon"?Hand(p.item.hand):nullptr,false,false,false,true);++equipped;
        });
    }
    // A native weapon replacement/removal can restore a previously selected
    // spell. Finish with the empty-hand policy after the item transitions too.
    if(clearSpells)for(bool left:{true,false}) {
        const bool covered=left && right && right->item.kind=="spell" && right->object->As<RE::SpellItem>()->IsTwoHanded();
        if(!SpellHandPolicy::Clear(true,desired(left?"left":"right")!=nullptr,covered))continue;
        if(auto* current=actor->GetEquippedObject(left))if(auto* spell=current->As<RE::SpellItem>()) {
            UnequipHandSpell(actor,spell,left);++removed;
        }
    }
    SKSE::log::info("OG-WEAPON delta kept={} equipped={} removed={}",kept,equipped,removed);
    shieldChanged|=oldShield!=shieldInHand(); // native weapon replacement can remove a shield too
    auto* camera=RE::PlayerCamera::GetSingleton();
    if(shieldChanged && actor==RE::PlayerCharacter::GetSingleton() && actor->Get3D() &&
       !actor->IsInCombat() && camera && camera->IsInFreeCameraMode()) {
        SKSE::log::info("OG-WEAPON shield armor model refresh: existing armor update path, no camera transition");
        ModelRefreshBatch::Request(actor,[&]{actor->Update3DModel();});
    }
    // Also flush when the linked shield was already held, or the guard above
    // was false: the completed clothing change still requires its one refresh.
    ModelRefreshBatch::FlushFor(actor);
    AttachSelectedQueuedModels(actor,plan);
    LogWeaponModels(actor,"after-delta");
}
std::array<RE::FormID,2> Spells(RE::Actor* actor) {
    std::array<RE::FormID,2> spells{};
    for(unsigned n=0;n<2;++n)if(auto* f=actor->GetEquippedObject(n==1);f && f->As<RE::SpellItem>())spells[n]=f->GetFormID();
    return spells;
}
void Restore(RE::Actor* actor,const Preset& before,const std::array<RE::FormID,2>& spells,bool automaticCombat=false) {
    const auto plan=Plan(actor,before,false,{},automaticCombat); // all original instances must still exist
    ApplyPlan(actor,plan);
    // Clear only magic in originally empty hands. Keep matching originals;
    // Clear the specific hand before restoring its original counterpart.
    for(unsigned n=0;n<2;++n)if(!spells[n])if(auto* f=actor->GetEquippedObject(n==1))
        if(auto* spell=f->As<RE::SpellItem>())UnequipHandSpell(actor,spell,n==1);
    for(unsigned n=0;n<2;++n)if(spells[n])if(auto* spell=RE::TESForm::LookupByID<RE::SpellItem>(spells[n]);spell && actor->GetEquippedObject(n==1)!=spell)
        RE::ActorEquipManager::GetSingleton()->EquipSpell(actor,spell,Hand(n==1?"left":"right"));
    WeaponPolicy::HeldState wanted{spells[0],spells[1],0};
    const auto* rightSpell=spells[0]?RE::TESForm::LookupByID<RE::SpellItem>(spells[0]):nullptr;
    bool two=rightSpell && rightSpell->IsTwoHanded();
    for(const auto& p:plan) {
        if(!AlreadyHeld(actor,p))throw std::runtime_error("Original weapon instance restoration has not been confirmed");
        if(p.item.kind=="ammo")wanted.ammo=p.object->GetFormID();
        else if(p.item.hand=="left")wanted.left=p.object->GetFormID();
        else {wanted.right=p.object->GetFormID();two=TwoHand(p.object->As<RE::TESObjectWEAP>());}
    }
    const auto* right=HeldObject(actor,false);const auto* left=HeldObject(actor,true);const auto* ammo=actor->GetCurrentAmmo();
    if(!WeaponPolicy::RestorationMatches(wanted,{right?right->GetFormID():0,left?left->GetFormID():0,ammo?ammo->GetFormID():0},two))
        throw std::runtime_error("Original hands/ammunition restoration has not been confirmed");
}
}
void LogWeaponModels(RE::Actor* actor,const char* phase) {
    if(!DetailEnabled())return;
    if(!actor || actor->GetFormID()!=0x14 || !actor->Get3D())return;
    auto* camera=RE::PlayerCamera::GetSingleton();auto* ui=RE::UI::GetSingleton();
    const auto* biped=actor->GetBiped1(false).get();
    SKSE::log::info("OG-WEAPON models phase={} freeCamera={} menusVisible={} biped={}",phase,camera && camera->IsInFreeCameraMode(),ui && ui->IsShowingMenus(),biped!=nullptr);
    const auto* right=actor->GetEquippedObject(false);const auto* left=actor->GetEquippedObject(true);
    SKSE::log::info("OG-WEAPON held phase={} right={:08X} left={:08X} clothingTryOn={} weaponPreview={}",phase,right?right->GetFormID():0,left?left->GetFormID():0,TransmogTryOnActive(0x14),WeaponPreviewActive());
    if(!biped)return;
    unsigned entries{};
    for(unsigned slot=0;slot<42;++slot) {
        if(slot!=RE::BIPED_OBJECTS::kShield && slot<32)continue;
        const auto& o=biped->objects[slot];const auto& buffered=biped->bufferedObjects[slot];
        if(!o.item && !o.partClone && !buffered.item && !buffered.partClone)continue;
        ++entries;const auto* node=o.partClone.get();
        SKSE::log::info("OG-WEAPON model phase={} slot={} item={:08X} node={} parent={} hidden={} bufferedItem={:08X} bufferedNode={}",
            phase,slot,o.item?o.item->GetFormID():0,node!=nullptr,node && node->parent,node && node->GetAppCulled(),buffered.item?buffered.item->GetFormID():0,buffered.partClone!=nullptr);
    }
    if(!entries)SKSE::log::info("OG-WEAPON model phase={} no weapon/quiver model entries",phase);
}
Preset SnapshotWeapons(RE::Actor* actor,bool allowEmpty,bool automaticCombat,bool includeMagic,bool includeVoice,WeaponSnapshotPolicy::Purpose purpose) {
    Target(actor,automaticCombat);Preset p;p.name="Weapons";p.weapons=true;
    WeaponSnapshotPolicy::Filter snapshot{purpose};
    auto* right=actor->GetEquippedObject(false);
    auto* effectiveLeft=HeldObject(actor,true);LogShieldSnapshot(actor,effectiveLeft);
    for(bool left:{false,true})if(auto* f=left?effectiveLeft:right)if(auto* object=f->As<RE::TESBoundObject>()) {
        if(includeMagic)if(auto* spell=object->As<RE::SpellItem>()) {
            if(left && object==right && spell->IsTwoHanded())continue;
            p.items.push_back(EncodeMagic(spell,"spell",left?"left":"right"));continue;
        }
        auto* weapon=object->As<RE::TESObjectWEAP>();auto* shield=object->As<RE::TESObjectARMO>();
        if(!weapon && !(shield && shield->IsShield()))continue;
        if(weapon && !snapshot.IncludeWeapon(weapon->IsBound(),weapon->IsBow() || weapon->IsCrossbow())) {
            SKSE::log::info("OG-WEAPON switch rollback omits temporary bound weapon form={:08X} hand={}",weapon->GetFormID(),left?"left":"right");
            continue;
        }
        if(left && object==right && TwoHand(weapon))continue;
        auto item=EncodeWeapon(object,left?"left":"right");
        auto* extra=WornExtra(actor,object,left);Remember(item,actor,extra);
        const float health=ReadSmithingQuality(extra);
        if(ValidSmithing(health))item.smithing={health,item.preferred.scope,item.preferred.id};
        p.items.push_back(std::move(item));
    }
    if(auto* ammo=actor->GetCurrentAmmo();ammo && snapshot.IncludeAmmo()) {
        const auto inventory=actor->GetInventory([&](RE::TESBoundObject& o){return &o==ammo;});
        const auto it=inventory.find(ammo);
        if(it!=inventory.end() && it->second.first>0)p.items.push_back(EncodeWeapon(ammo,{}));
    }
    if(includeVoice)if(auto* voice=SelectedVoice(actor)) {
        if(voice->As<RE::TESShout>())p.shout=EncodeMagic(voice,"shout");
        else if(IsPower(voice->As<RE::SpellItem>()))p.shout=EncodeMagic(voice,"power");
        GALLERY_DIAG("OG-MAGIC capture voice={:08X} kind={} name={}",voice->GetFormID(),p.shout?p.shout->kind:"unsupported",voice->GetName()?voice->GetName():"");
    }
    if(p.items.empty() && !p.shout && !allowEmpty)throw std::runtime_error(includeVoice?"No equipped weapon, shield, spell or shout to register":"No equipped weapon, shield or spell to register");
    if(includeVoice)(void)CheckedVoice(actor,p);
    (void)Plan(actor,p,false,{},automaticCombat);return p;
}
void ValidateOwnedWeapons(RE::Actor* actor,const Preset& p) {(void)Plan(actor,p,true);}
void ValidateWeaponSelection(RE::Actor* actor,const Preset& p,bool generate,bool automaticCombat,bool replenishAmmo) {(void)AnalyzeSelection(actor,p,generate,automaticCombat,replenishAmmo);}
bool WeaponPreviewProtectsItem(std::uint32_t owner,std::uint32_t form,std::uint16_t id) {
    if(owner!=0x14)return false;
    if(outfitReturn.active)for(const auto& item:outfitReturn.original.weapons.items)
        if(item.preferred.custom && item.preferred.id==id && item.preferred.scope==PreferredScope(id))
            if(auto* object=ResolveItem(item);object && object->GetFormID()==form)return true;
    if(!preview.active)return false;
    for(const auto& item:preview.before.items)if(item.preferred.custom && item.preferred.id==id)
        if(auto* object=ResolveItem(item);object && object->GetFormID()==form)return true;
    return false;
}
void PreserveAutomaticHeldItems(Preset& p) {
    std::erase_if(p.items,[](const auto& item) {
        if(item.kind!="armor")return true;
        auto* form=ResolveItem(item);auto* armor=form?form->As<RE::TESObjectARMO>():nullptr;
        return armor && armor->IsShield();
    });
}
Preset PrepareLinkedWeapons(Preset& clothing,const Preset& weapons) {
    Preset result=weapons;
    bool occupied=false;
    for(const auto& item:weapons.items) {
        auto* form=ResolveItem(item);auto* w=form?form->As<RE::TESObjectWEAP>():nullptr;
        auto* spell=form?form->As<RE::SpellItem>():nullptr;
        occupied|=item.hand=="left" || TwoHand(w) || (spell && spell->IsTwoHanded());
    }
    // The weapon set owns the final shield choice. Transfer a clothing shield
    // only into a free compatible left hand; generate it through one lane only.
    std::erase_if(clothing.items,[&](const Item& item) {
        auto* form=ResolveItem(item);auto* a=form?form->As<RE::TESObjectARMO>():nullptr;
        if(!a || !a->IsShield())return false;
        if(!occupied) {auto shield=item;shield.hand="left";result.items.push_back(std::move(shield));occupied=true;}
        return true;
    });
    return result;
}
void ApplyWeaponSet(RE::Actor* actor,const Preset& p,bool generate,bool automaticCombat,bool* manualRemoval,bool manualOutfitCombat,bool replenishAmmo) {
    if(manualRemoval)*manualRemoval=false;
    if(p.items.empty() && !p.shout)throw std::runtime_error("Empty weapon sets are not applied");
    const bool combatTarget=WeaponPolicy::UseCombatTargetChecks(automaticCombat,manualRemoval!=nullptr || manualOutfitCombat,actor && actor->IsInCombat());
    LogWeaponModels(actor,"before-plan");
    SKSE::log::info("OG-WEAPON request set={} items={}",p.name,p.items.size());
    for(const auto& item:p.items)GALLERY_DIAG("OG-WEAPON registered item kind={} hand={} name={}",item.kind,item.hand,item.name);
    auto selection=AnalyzeSelection(actor,p,generate,combatTarget,replenishAmmo);
    if(!selection.missing.empty())GALLERY_DIAG("OG-WEAPON-IDENTITY generation-context set={} actor={:08X} combat={} frozen={} automatic={} manual={} replenishAmmo={}",p.name,actor->GetFormID(),actor->IsInCombat(),RE::Main::GetSingleton() && RE::Main::GetSingleton()->GetRuntimeData().freezeTime,automaticCombat,manualRemoval!=nullptr || manualOutfitCombat,replenishAmmo);
    auto* voice=CheckedVoice(actor,selection.preset,false);
    const auto skipped=selection.skipped.Message();
    if(selection.preset.items.empty() && !voice){NotifySkippedMagic(skipped);return;}

    if(selection.preset.items.empty() && voice) {
        // A voice-only set never clears hands, ammunition or shields.
        ApplyVoice(actor,voice);
        verification={{},GetTickCount64()+750,0,false,voice,false,true};
        NotifySkippedMagic(skipped);return;
    }
    const bool magicHands=MagicHands(selection.preset);
    const bool clearSpells=clearUnspecifiedSpells.load() && !automaticCombat;
    LogWeaponModels(actor,"after-plan");
    const auto before=SnapshotWeapons(actor,true,combatTarget,false,false,WeaponSnapshotPolicy::Purpose::SwitchRollback);const auto spells=Spells(actor);
    LogWeaponModels(actor,"after-snapshot");
    std::set<RE::FormID> fresh;
    bool handChangeStarted=false;
    try {
        if(manualRemoval && AllowMagicSelectionToggle(selection.skipped) && !automaticCombat && selection.missing.empty() && !selection.missingAmmo) {
            const auto currentPlan=Plan(actor,selection.preset,true,{},combatTarget);
            bool sameInstances=true,twoHanded=false;WeaponPolicy::HeldState wanted;
            for(const auto& item:currentPlan) {
                sameInstances&=AlreadyHeld(actor,item);
                if(item.item.kind=="ammo")wanted.ammo=item.object->GetFormID();
                else if(item.item.hand=="left")wanted.left=item.object->GetFormID();
                else {wanted.right=item.object->GetFormID();twoHanded=TwoHand(item.object->As<RE::TESObjectWEAP>()) || (item.item.kind=="spell" && item.object->As<RE::SpellItem>()->IsTwoHanded());}
            }
            if(WeaponPolicy::CanToggleOff(true,automaticCombat,!selection.missing.empty(),currentPlan.size(),sameInstances && (!voice || SelectedVoice(actor)==voice),wanted,HeldEquipmentState(actor,magicHands || clearSpells),twoHanded)) {
                handChangeStarted=true;
                ApplyPlan(actor,{},magicHands || clearSpells); // explicit toggle always removes the registered magic too
                verification={{},GetTickCount64()+750,0,true,nullptr,magicHands || clearSpells};
                *manualRemoval=true;
                SKSE::log::info("OG-WEAPON manual toggle removed set={} items={}",p.name,currentPlan.size());
                return;
            }
        }
        if(!selection.missing.empty())BeginManagedAddition(actor);
        for(auto* object:selection.missing) {
            if(const auto pair=selection.pairs.find(object);pair!=selection.pairs.end()) {
                Target(actor,combatTarget);
                if(blockedGeneration.size()>=1024)throw std::runtime_error("Weapon generation safety ledger is full");
                blockedGeneration.insert(object->GetFormID());fresh.insert(object->GetFormID());
                unsigned created{};std::set<unsigned> newIDs;
                for(auto& item:selection.preset.items) {
                    auto* form=ResolveItem(item);if(form!=object || item.kind!="weapon")continue;
                    const float health=WeaponSmithingPolicy::GenerationHealth(item.smithing.health,RestoreSavedUpgrades());
                    const auto id=PrepareWeaponPairInstance(actor,object,health,pair->second+static_cast<int>(created));
                    if(!newIDs.insert(id).second)throw std::runtime_error("Generated weapon pair identity is duplicated");
                    auto inventory=actor->GetInventory([&](RE::TESBoundObject& candidate){return &candidate==object;});
                    const auto found=inventory.find(object);RE::ExtraDataList* exact{};
                    if(found!=inventory.end() && found->second.second && found->second.second->extraLists)
                        for(auto* extra:*found->second.second->extraLists)if(extra && extra->GetCount()==1)
                            if(const auto* uid=extra->GetByType<RE::ExtraUniqueID>();uid && uid->baseID==0x14 && uid->uniqueID==id) {
                                if(exact)throw std::runtime_error("Generated weapon pair identity is ambiguous");exact=extra;
                            }
                    Remember(item,actor,exact);++created;
                    SKSE::log::info("OG-WEAPON pair generated form={:08X} hand={} uid={} priorOwned={} health={}",object->GetFormID(),item.hand,id,pair->second,health);
                }
                if(created!=2)throw std::runtime_error("Weapon pair generation is incomplete");
                continue;
            }
            const auto inventory=actor->GetInventory([&](RE::TESBoundObject& o){return &o==object;});
            const auto it=inventory.find(object);
            if(it!=inventory.end() && it->second.first!=0)throw std::runtime_error("Inventory changed before weapon generation");
            if(blockedGeneration.size()>=1024)throw std::runtime_error("Weapon generation safety ledger is full");
            blockedGeneration.insert(object->GetFormID());fresh.insert(object->GetFormID());
            const auto identity=EncodeWeapon(object,{});
            const auto saved=std::find_if(selection.preset.items.begin(),selection.preset.items.end(),[&](const auto& item) {
                return item.plugin==identity.plugin && item.localID==identity.localID;
            });
            if(saved==selection.preset.items.end())throw std::runtime_error("Missing weapon generation recipe");
            const float health=WeaponSmithingPolicy::GenerationHealth(saved->smithing.health,RestoreSavedUpgrades());
            SKSE::log::info("OG-WEAPON generate form={:08X} count=1 previouslyOwned=0 smithingHealth={}",object->GetFormID(),health);
            // Allocate a fresh identity before creation for base weapons too.
            // Engine-assigned IDs can reuse saved reservations after reclaim.
            // The existing creation transaction repairs only its proven new
            // singleton and broadcasts/rechecks any engine ID reassignment.
            const auto id=PrepareWeaponSmithingInstance(actor,object,health);
            GALLERY_DIAG("OG-WEAPON identified generation form={:08X} uid={} health={}",object->GetFormID(),id,health);
        }
        if(!fresh.empty())ObserveGeneratedItems(actor);
        for(auto* ammo:selection.ammunition) {
            Target(actor,combatTarget);
            const auto countOwned=[&] {
                const auto inventory=actor->GetInventory([&](RE::TESBoundObject& object){return &object==ammo;});
                const auto found=inventory.find(ammo);return found==inventory.end()?0:found->second.first;
            };
            const int beforeCount=countOwned();
            RE::TESObjectWEAP* primary=nullptr;
            for(const auto& item:selection.preset.items)if(item.kind=="weapon" && item.hand=="right") {
                auto* form=ResolveItem(item);primary=form?form->As<RE::TESObjectWEAP>():nullptr;
            }
            const bool compatibleNow=primary && AmmunitionPolicy::Compatible(primary->IsBow(),primary->IsCrossbow(),ammo->IsBolt());
            const bool ordinaryNow=ammo->GetFormID()>>24!=0xFF && !ammo->IsDeleted() && !ammo->IsIgnored() && ammo->GetPlayable();
            const int amount=AmmunitionPolicy::TopUp(true,compatibleNow,ordinaryNow,beforeCount);
            if(amount) {
                // Consumable stock may merge with owned arrows. Never mark or
                // reclaim the combined stack as generated singleton equipment.
                AddManagedItems(actor,ammo,amount,false);
                const int afterCount=countOwned();
                SKSE::log::info("OG-AMMO top-up form={:08X} before={} added={} after={} target=20",ammo->GetFormID(),beforeCount,amount,afterCount);
                if(afterCount<=0)throw std::runtime_error("Ammunition replenishment could not be confirmed.");
            }
        }
        auto plan=Plan(actor,selection.preset,true,fresh,combatTarget);
        handChangeStarted=true;
        ApplyPlan(actor,plan,clearSpells);
        if(!fresh.empty()) {
            TrackNewManagedItems(actor,cleanupCompatibility.load(),true);
            for(auto* object:selection.missing) {
                bool claimed=HasManagedItemClaim(actor,object);
                if(selection.pairs.contains(object)) {
                    unsigned copies{};std::set<unsigned> ids;claimed=true;
                    for(const auto& item:selection.preset.items)if(ResolveItem(item)==object && item.kind=="weapon") {
                        claimed&=WeaponInstanceBindings::Valid(item.preferred) && ids.insert(item.preferred.id).second && HasManagedInstanceClaim(actor,object,item.preferred.id);
                        ++copies;
                    }
                    claimed&=copies==2;
                }
                if(!claimed)throw std::runtime_error("Generated weapon identity was not confirmed; further generation stopped");
                blockedGeneration.erase(object->GetFormID());
            }
            plan=Plan(actor,selection.preset,true,{},combatTarget);
        }
        verification={plan,GetTickCount64()+750,0,false,voice,clearSpells};
        // The source file may refer to an older, absent individual. Remember
        // only the concrete singleton already selected by the successful plan.
        // No guessing by quality/name, no inventory edits, no global preset edits.
        for(const auto& actual:plan)if(actual.item.kind!="ammo" && WeaponInstanceBindings::Valid(actual.item.preferred)) {
            const auto source=std::find_if(p.items.begin(),p.items.end(),[&](const auto& item) {
                return item.plugin==actual.item.plugin && item.localID==actual.item.localID && item.kind==actual.item.kind && item.hand==actual.item.hand;
            });
            if(source==p.items.end() || !WeaponInstanceBindings::Valid(source->preferred) ||
               (source->preferred.id==actual.item.preferred.id && source->preferred.scope==actual.item.preferred.scope) ||
               PreferredScope(actual.item.preferred.id)!=actual.item.preferred.scope)continue;
            try {
                if(instanceBindings.Remember(actual.object->GetFormID(),source->preferred,actual.item.preferred))
                    SKSE::log::info("OG-WEAPON binding learned form={:08X} savedUID={} savedScope={} selectedUID={} selectedScope={}",
                        actual.object->GetFormID(),source->preferred.id,source->preferred.scope,actual.item.preferred.id,actual.item.preferred.scope);
                else SKSE::log::warn("OG-WEAPON binding not stored: capacity or identity guard");
            }catch(const std::exception& e){SKSE::log::warn("OG-WEAPON binding not stored: {}",e.what());}
        }
        // Voice selection is the final native mutation, after all hand/generation
        // work that can fail. Unregistered voice is untouched, including toggle.
        ApplyVoice(actor,voice);
        SKSE::log::info("OG-WEAPON apply items={} actor={:08X} generated={}",plan.size(),actor->GetFormID(),fresh.size());
        NotifySkippedMagic(skipped);
    }catch(...) {
        if(!fresh.empty())try {
            TrackNewManagedItems(actor,cleanupCompatibility.load(),true);
            for(auto* object:selection.missing)if(!selection.pairs.contains(object) && HasManagedItemClaim(actor,object))blockedGeneration.erase(object->GetFormID());
        }catch(...) {}
        // Planning/generation failures must not dismiss a still-held summon.
        // Once native hand changes start, restore only persistent equipment;
        // never generate, equip or recast a temporary bound object.
        for(const auto& [object,_]:selection.pairs)blockedGeneration.insert(object->GetFormID());
        if(handChangeStarted)try {Restore(actor,before,spells,combatTarget);}catch(...) {
            if(!preview.active){preview.before=before;preview.spells=spells;preview.active=true;}
            preview.recover=true;preview.due=GetTickCount64()+500;
        }
        throw;
    }
}
void CancelOutfitWeaponReturn() {
    if(outfitReturn.active)SKSE::log::info("OG-WEAPON outfit return cancelled; current manual choice retained");
    outfitReturn.Cancel();
}
void BeginOutfitWeaponReturn(RE::Actor* actor,bool linked,bool enabled,bool combatTarget) {
    if(!enabled){CancelOutfitWeaponReturn();return;}
    if(!linked && !outfitReturn.active)return;
    const auto current=OutfitWeaponReturn::Hands{SnapshotWeapons(actor,true,combatTarget),Spells(actor)};
    const bool displaced=outfitReturn.active && !OutfitWeaponReturn::SameHands(current,outfitReturn.expected);
    outfitReturn.Begin(current,linked,enabled);
    if(displaced)SKSE::log::info("OG-WEAPON outfit return cancelled/rebased after external hand change");
    if(outfitReturn.active)SKSE::log::info("OG-WEAPON outfit return original retained items={} linked={}",outfitReturn.original.weapons.items.size(),linked);
}
void FinishOutfitWeaponReturn(RE::Actor* actor,bool combatTarget) {
    if(!outfitReturn.active)return;
    try {outfitReturn.Applied({SnapshotWeapons(actor,true,combatTarget),Spells(actor)});}
    catch(const std::exception& e) {SKSE::log::warn("OG-WEAPON outfit return identity capture stopped: {}",e.what());outfitReturn.Cancel();}
}
std::string RestoreOutfitWeaponReturn(RE::Actor* actor,bool combatTarget) {
    if(!outfitReturn.active)return {};
    Target(actor,combatTarget);
    auto original=outfitReturn.original.weapons;
    // Exhausted/sold arrows are omitted; original weapons are never regenerated.
    const auto inventory=actor->GetInventory();
    std::erase_if(original.items,[&](const auto& item) {
        if(item.kind!="ammo")return false;
        auto* form=ResolveItem(item);auto* object=form?form->As<RE::TESBoundObject>():nullptr;
        const auto found=inventory.find(object);return !object || found==inventory.end() || found->second.first<=0;
    });
    try {(void)Plan(actor,original,false,{},combatTarget);}catch(const std::exception& e) {
        SKSE::log::warn("OG-WEAPON outfit original unavailable; no generation attempted: {}",e.what());
        return "Original weapons unavailable; current weapons retained.";
    }
    const auto current=SnapshotWeapons(actor,true,combatTarget);const auto spells=Spells(actor);
    try {
        Restore(actor,original,outfitReturn.original.spells,combatTarget);
        verification={};outfitReturn.Cancel();
        SKSE::log::info("OG-WEAPON outfit original restored; exact owned instances, no generation");
        try {ReclaimManagedItems(actor,false);}catch(const std::exception& e){SKSE::log::warn("OG-WEAPON outfit reclaim deferred: {}",e.what());}
        return "Original weapons restored.";
    } catch(const std::exception& e) {
        SKSE::log::warn("OG-WEAPON outfit restoration failed; restoring current hands: {}",e.what());
        try {Restore(actor,current,spells,combatTarget);FinishOutfitWeaponReturn(actor,combatTarget);}catch(const std::exception& rollback) {
            SKSE::log::warn("OG-WEAPON outfit rollback failed: {}",rollback.what());CancelOutfitWeaponReturn();
            if(!preview.active){preview.before=current;preview.spells=spells;preview.active=true;}
            preview.recover=true;preview.due=GetTickCount64()+500;
        }
        return "Original weapon restoration could not be confirmed. Current hands were retained where possible.";
    }
}
void ClearHeldWeapons(RE::Actor* actor) {
    Target(actor);
    const auto held=HeldEquipmentState(actor);
    if(!held.right && !held.left && !held.ammo && !WornShield(actor)) {verification={};return;}
    const auto before=SnapshotWeapons(actor,true);const auto spells=Spells(actor);
    try {
        ApplyPlan(actor,{});
        verification={{},GetTickCount64()+750,0,true};
        SKSE::log::info("OG-WEAPON cleared for manual unlinked full outfit");
    }catch(...) {
        try {Restore(actor,before,spells);}catch(...) {
            if(!preview.active){preview.before=before;preview.spells=spells;preview.active=true;}
            preview.recover=true;preview.due=GetTickCount64()+500;
        }
        throw;
    }
}
std::optional<Preset> DrawTryOnWeapons(RE::Actor* actor,const std::string& owner,const std::string& winner) {
    Target(actor);auto* data=RE::TESDataHandler::GetSingleton();
    std::vector<RE::TESObjectWEAP*> candidates;std::vector<RE::TESObjectARMO*> shields;
    auto inventory=actor->GetInventory();
    const auto eligible=[&](RE::TESBoundObject* object) {
        if(!object || object->IsDeleted() || object->IsIgnored() || object->GetFormID()>>24==0xFF)return false;
        auto* file=data?FormOwner(data,object->GetFormID()):nullptr;
        if(!file)return false;
        const auto name=file->GetFilename();
        // An unrelated weapon merely overridden by the same shared patch does
        // not belong to this outfit. Original owners still work with UBE winners.
        if(!WeaponPolicy::DrawOwnerMatches(name,owner,winner))return false;
        const auto it=inventory.find(object);
        return !blockedGeneration.contains(object->GetFormID()) || (it!=inventory.end() && it->second.first>0);
    };
    if(data) {
        for(auto* w:data->GetFormArray<RE::TESObjectWEAP>())if(eligible(w) && w->GetPlayable() && !w->IsBound())candidates.push_back(w);
        for(auto* a:data->GetFormArray<RE::TESObjectARMO>())if(eligible(a) && a->IsShield() && a->GetPlayable()) {
            shields.push_back(a);
        }
    }
    SKSE::log::info("OG-WEAPON draw originalPlugin={} winningPlugin={} availableWeapons={} availableShields={}; missing standard items allowed",owner,winner,candidates.size(),shields.size());
    if(candidates.empty())return {};
    static std::mt19937 rng(std::random_device{}());
    auto* selected=candidates[std::uniform_int_distribution<std::size_t>(0,candidates.size()-1)(rng)];
    Preset p;p.weapons=true;p.name=selected->GetName();p.items.push_back(EncodeWeapon(selected,"right"));
    if(!TwoHand(selected) && !shields.empty())p.items.push_back(EncodeWeapon(shields[std::uniform_int_distribution<std::size_t>(0,shields.size()-1)(rng)],"left"));
    if(selected->IsBow() || selected->IsCrossbow())for(const auto& [object,entry]:inventory)if(object && entry.first>0)if(auto* ammo=object->As<RE::TESAmmo>();ammo && ammo->IsBolt()==selected->IsCrossbow()) {p.items.push_back(EncodeWeapon(ammo,{}));break;}
    // Retain the chosen owned individuals, rather than resolving an unqualified
    // base-form selection again after the clothing rebuild.
    p=AnalyzeSelection(actor,p,true).preset;
    SKSE::log::info("OG-WEAPON selected plugin={} weapon={} form={:08X}",p.items.front().plugin,p.name,selected->GetFormID());return p;
}
void PrepareWeaponPreview(RE::Actor* actor) {
    Target(actor);
    if(preview.recover)throw std::runtime_error("Original weapon restoration is pending. End try-on before drawing again.");
    if(preview.active) {(void)Plan(actor,preview.before);return;}
    auto before=SnapshotWeapons(actor,true);const auto spells=Spells(actor);
    preview.before=std::move(before);preview.spells=spells;preview.active=true;
    SKSE::log::info("OG-WEAPON preview original captured items={} rightSpell={:08X} leftSpell={:08X}",preview.before.items.size(),spells[0],spells[1]);
}
void BeginWeaponPreview(RE::Actor* actor,const Preset& p) {
    ValidateWeaponSelection(actor,p,true);
    PrepareWeaponPreview(actor);
    try {ApplyWeaponSet(actor,p,true);}catch(...) {RestoreWeaponPreview(actor);throw;}
}
void UpdateWeaponPreviewModels(RE::Actor* actor) {
    if(!preview.active || preview.recover)return;
    const auto current=SnapshotWeapons(actor,true);
    const auto plan=Plan(actor,current);
    AttachSelectedQueuedModels(actor,plan);
    LogWeaponModels(actor,"trial-after-clothing-refresh");
}
void RestoreWeaponPreview(RE::Actor* actor) {
    if(!preview.active || !actor || actor->GetFormID()!=0x14)return;
    verification={};
    try {Restore(actor,preview.before,preview.spells);LogWeaponModels(actor,"preview-restored");preview={};SKSE::log::info("OG-WEAPON preview restored; original hands, ammo and owned instances confirmed");
        try {ReclaimManagedItems(actor);}catch(const std::exception& e){SKSE::log::warn("OG-WEAPON reclaim deferred: {}",e.what());}}
    catch(const std::exception& e) {SKSE::log::warn("OG-WEAPON preview restore retained for retry: {}",e.what());SetStatus(std::string("Weapon preview restore pending: ")+e.what());preview.recover=true;preview.due=GetTickCount64()+500;}
}
void CommitWeaponPreview(){preview={};}
bool WeaponPreviewActive(){return preview.active;}
void ResetWeaponPreview(){preview={};verification={};blockedGeneration.clear();instanceBindings={};bindingsRecordSeen=false;outfitReturn.Cancel();outfitReturnSeen=false;}
bool WeaponRecoveryDue(){return (preview.recover && GetTickCount64()>=preview.due) || (verification.due && GetTickCount64()>=verification.due);}
void TickWeaponRecovery() {
    try {ObserveWeapons();}
    catch(const std::exception& e) {
        verification={};
        SKSE::log::warn("OG-WEAPON verification stopped: {}",e.what());
        SetStatus("Weapon equip was not confirmed. See OG-WEAPON in OutfitGallery.log.");
    }
    if(!preview.recover || GetTickCount64()<preview.due)return;
    auto* actor=RE::PlayerCharacter::GetSingleton();preview.due=GetTickCount64()+500;
    if(!actor || !actor->Get3D() || actor->IsDead() || actor->IsDisabled() || actor->IsInCombat() || BathingBlocksEquipment(actor) || OStimBlocksAutomatic(actor))return;
    if(++preview.attempts>30){preview.recover=false;SKSE::log::warn("OG-WEAPON original instances unavailable; automatic restore stopped, original record retained");return;}
    RestoreWeaponPreview(actor);
}
void SaveWeaponPreview(SKSE::SerializationInterface* s) {
    if(!instanceBindings.Empty())try {
        const auto bytes=instanceBindings.Encode();
        if(!s->OpenRecord(bindingsRecord,1) || !s->WriteRecordData(bytes.data(),static_cast<std::uint32_t>(bytes.size())))
            SKSE::log::error("OG-WEAPON binding save failed");
    }catch(const std::exception& e){SKSE::log::error("OG-WEAPON binding save failed: {}",e.what());}
    if(!blockedGeneration.empty()) {
        const auto count=static_cast<std::uint32_t>(blockedGeneration.size());
        if(s->OpenRecord(blockedGenerationRecord,1) && s->WriteRecordData(count))
            for(auto id:blockedGeneration)if(!s->WriteRecordData(id))break;
    }
    if(outfitReturn.active)try {
        const auto bytes=OutfitWeaponReturn::Encode(outfitReturn);
        if(!s->OpenRecord(outfitReturnRecord,1) || !s->WriteRecordData(bytes.data(),static_cast<std::uint32_t>(bytes.size())))SKSE::log::error("OG-WEAPON outfit return save failed");
    }catch(const std::exception& e){SKSE::log::error("OG-WEAPON outfit return save failed: {}",e.what());}
    if(!preview.active)return;
    try {
    Json items=Json::array();for(const auto& i:preview.before.items)items.push_back({{"plugin",i.plugin},{"id",i.localID},{"name",i.name},{"kind",i.kind},{"hand",i.hand},{"scope",i.preferred.scope},{"uid",i.preferred.id},{"custom",i.preferred.custom}});
    const auto bytes=Json{{"items",items},{"spells",preview.spells}}.dump();
    if(!s->OpenRecord(record,1) || !s->WriteRecordData(bytes.data(),static_cast<std::uint32_t>(bytes.size())))SKSE::log::error("OG-WEAPON preview save failed");
    }catch(const std::exception& e){SKSE::log::error("OG-WEAPON preview save failed: {}",e.what());}
}
bool LoadWeaponPreview(SKSE::SerializationInterface* s,std::uint32_t type,std::uint32_t version,std::uint32_t length) {
    if(type==outfitReturnRecord) {
        try {
            if(outfitReturnSeen)throw std::runtime_error("Duplicate outfit return record");outfitReturnSeen=true;
            if(version!=1 || length<2 || length>OutfitWeaponReturn::maxBytes)throw std::runtime_error("Invalid outfit return record");
            std::string bytes(length,'\0');if(s->ReadRecordData(bytes.data(),length)!=length)throw std::runtime_error("Truncated outfit return record");
            outfitReturn=OutfitWeaponReturn::Decode(bytes,[&](std::uint32_t old)->std::optional<std::uint32_t> {
                RE::FormID current{};if(s->ResolveFormID(old,current) && current)return current;return {};
            });
            SKSE::log::info("OG-WEAPON outfit return loaded; waiting for explicit manual outfit change");
        }catch(const std::exception& e){outfitReturn.Cancel();SKSE::log::warn("OG-WEAPON outfit return rejected: {}",e.what());}
        return true;
    }
    if(type==bindingsRecord) {
        try {
            if(bindingsRecordSeen)throw std::runtime_error("Duplicate weapon binding record");
            bindingsRecordSeen=true;
            if(version!=1 || length<2 || length>WeaponInstanceBindings::maxBytes)throw std::runtime_error("Invalid weapon binding record");
            std::string bytes(length,'\0');if(s->ReadRecordData(bytes.data(),length)!=length)throw std::runtime_error("Truncated weapon binding record");
            instanceBindings=WeaponInstanceBindings::Decode(bytes,[&](std::uint32_t old)->std::optional<std::uint32_t> {
                RE::FormID current{};if(s->ResolveFormID(old,current) && current)return current;return {};
            });
            SKSE::log::info("OG-WEAPON bindings loaded={}",instanceBindings.Size());
        }catch(const std::exception& e){instanceBindings={};SKSE::log::warn("OG-WEAPON bindings rejected: {}",e.what());}
        return true;
    }
    if(type==blockedGenerationRecord) {
        std::uint32_t count{};
        if(version!=1 || length<4 || s->ReadRecordData(count)!=4 || count>1024 || length!=4+count*4)return true;
        for(std::uint32_t n=0;n<count;++n){RE::FormID old{},current{};if(s->ReadRecordData(old)!=4)break;if(s->ResolveFormID(old,current) && current && blockedGeneration.size()<1024)blockedGeneration.insert(current);}
        return true;
    }
    if(type!=record)return false;
    try {
        if(preview.active)throw std::runtime_error("Duplicate weapon preview record");
        if(version!=1 || !length || length>16384)throw std::runtime_error("Invalid weapon preview record");
        std::string bytes(length,'\0');if(s->ReadRecordData(bytes.data(),length)!=length)throw std::runtime_error("Truncated weapon preview record");
        const auto j=Json::parse(bytes);Preview next;next.before.weapons=true;next.before.name="Preview original";
        if(!j.at("items").is_array() || j.at("items").size()>4)throw std::runtime_error("Invalid preview item count");
        for(const auto& v:j.at("items")) {
            Item item{v.at("plugin"),v.at("id"),v.at("name"),v.at("kind"),v.at("hand")};
            item.preferred={v.at("custom"),v.at("scope"),v.at("uid"),{}};next.before.items.push_back(std::move(item));
        }
        if(!next.before.items.empty()){auto valid=next.before;valid.photo="preview.png";Validate(valid);}
        next.spells=j.at("spells").get<std::array<RE::FormID,2>>();
        for(auto& spell:next.spells)if(spell){RE::FormID resolved{};spell=s->ResolveFormID(spell,resolved)?resolved:0;}
        next.active=true;next.recover=true;preview=std::move(next);
    }catch(const std::exception& e){SKSE::log::warn("OG-WEAPON preview load skipped: {}",e.what());}
    return true;
}
}
