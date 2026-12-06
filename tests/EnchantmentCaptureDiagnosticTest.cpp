#include <cstdint>
#include <type_traits>
#include <string>
#include <vector>
#include <limits>
#include <stdexcept>
#include <iostream>
namespace RE {
struct TESFile {std::string name="Test.esp";bool light=false;const char* GetFilename(){return name.c_str();}bool IsLight(){return light;}};
struct TESForm {TESFile* file{};std::uint32_t id=0x1000123;TESFile* GetFile(int){return file;}std::uint32_t GetFormID(){return id;}};
struct Effect {TESForm* baseEffect{};struct {void* head{};}conditions;struct {float magnitude=20;std::uint32_t area{},duration{};}effectItem;float cost=10;};
struct Flags {std::uint32_t underlying()const{return 0;}};
struct EnchantmentItem {std::vector<Effect*> effects;struct {int costOverride{},castingType{},chargeOverride{},delivery{},spellType=6;Flags flags;float chargeTime{};TESForm* baseEnchantment{};TESForm* wornRestrictions{};}data;};
struct ExtraEnchantment {EnchantmentItem* enchantment{};std::uint16_t charge{};bool removeOnUnequip{};};
struct ExtraHealth {float health=1;};
struct ExtraDataList {ExtraEnchantment* enchant{};ExtraHealth* health{};template<class T>T* GetByType(){if constexpr(std::is_same_v<T,ExtraEnchantment>)return enchant;else return health;}};
}
#include "EnchantmentSignature.h"
#include "fixtures/EnchantmentSignature-before-diag.h"
void check(bool ok){if(!ok)throw std::runtime_error("Enchantment capture diagnostic regression");}
int main(){
 RE::TESFile file;RE::TESForm form{&file};RE::Effect effect{&form};RE::EnchantmentItem ench;ench.effects={&effect};RE::ExtraEnchantment extra{&ench};RE::ExtraHealth health;RE::ExtraDataList list{&extra,&health};
 nlohmann::json diagnostic;
 auto run=[&]{auto current=Gallery::EnchantmentSignature(&list,&diagnostic);check(current==Gallery::OriginalEnchantmentSignature(&list));check(current==Gallery::EnchantmentSignature(&list));return current;};
 check(!run().empty() && diagnostic["reason"]=="ok");
 ench.effects.assign(13,&effect);check(!run().empty());
 ench.effects.assign(33,&effect);check(run().empty() && diagnostic["reason"]=="effect-count-outside-1-to-32");
 ench.effects={&effect};effect.conditions.head=&effect;check(run().empty() && diagnostic["reason"]=="conditional-effect" && diagnostic["effectIndex"]==1);
 effect.conditions.head=nullptr;effect.effectItem.magnitude=std::numeric_limits<float>::infinity();check(run().empty() && diagnostic["reason"]=="non-finite-magnitude");
 effect.effectItem.magnitude=20;effect.cost=std::numeric_limits<float>::quiet_NaN();check(run().empty() && diagnostic["reason"]=="non-finite-effect-cost");effect.cost=10;
 form.id=0xFF001234;check(run().empty() && diagnostic["reason"]=="Unstable effect reference");form.id=0x1000123;
 form.file=nullptr;check(run().empty());form.file=&file;
 ench.effects={nullptr};check(run().empty() && diagnostic["reason"]=="null-effect");ench.effects={&effect};
 effect.baseEffect=nullptr;check(run().empty() && diagnostic["reason"]=="missing-base-effect");effect.baseEffect=&form;
 ench.data.chargeTime=std::numeric_limits<float>::infinity();check(run().empty() && diagnostic["reason"]=="non-finite-charge-time");ench.data.chargeTime=0;
 health.health=std::numeric_limits<float>::quiet_NaN();check(run().empty() && diagnostic["reason"]=="non-finite-tempering");health.health=1;
 file.name=std::string(17000,'a')+".esp";check(run().empty() && diagnostic["reason"]=="signature-over-16384-bytes");file.name="Test.esp";
 ench.effects={&effect,&effect};effect.conditions.head=&effect;check(run().empty() && diagnostic["effectIndex"]==1);effect.conditions.head=nullptr;
 ench.effects.clear();check(run().empty());ench.effects={&effect};
 list.enchant=nullptr;check(run().empty() && diagnostic["reason"]=="missing-enchantment");
 check(Gallery::EnchantmentSignature(nullptr,&diagnostic).empty() && diagnostic["reason"]=="missing-extra-list");
 std::cout<<"PASS: baseline byte identity and failure reasons; 13 effects accepted, count/conditions/references/numeric/size failures identified\n";
}
