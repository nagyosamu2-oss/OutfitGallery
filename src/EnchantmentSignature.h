#pragma once
#include <bit>
#include <cmath>
#include <nlohmann/json.hpp>

namespace Gallery {
// Compare data, never reconstruct or modify effects. Dynamic enchantment FormIDs
// are not stable across sessions; base effects use plugin + local ID instead.
inline std::string EnchantmentSignature(RE::ExtraDataList* extra,nlohmann::json* diagnostic=nullptr) {
    if(diagnostic) *diagnostic={{"stage","extra"}};
    auto fail=[diagnostic](const char* reason) {if(diagnostic)(*diagnostic)["reason"]=reason;return std::string{};};
    if(!extra) return fail("missing-extra-list");
    const auto* e=extra->GetByType<RE::ExtraEnchantment>();
    if(!e || !e->enchantment) return fail("missing-enchantment");
    const auto* enchant=e->enchantment;
    if(diagnostic) {(*diagnostic)["effectCount"]=enchant->effects.size();(*diagnostic)["stage"]="effect-count";}
    if(enchant->effects.empty() || enchant->effects.size()>32) return fail("effect-count-outside-1-to-32");
    auto key=[diagnostic](RE::TESForm* form)->nlohmann::json {
        if(!form) return nullptr;
        auto* file=form->GetFile(0);
        if(diagnostic) {(*diagnostic)["referenceForm"]=form->GetFormID();(*diagnostic)["referencePlugin"]=file?file->GetFilename():"";}
        if(!file || (form->GetFormID()>>24)==0xFF) throw std::runtime_error("Unstable effect reference");
        return {std::string(file->GetFilename()),form->GetFormID() & (file->IsLight()?0xFFFu:0xFFFFFFu)};
    };
    try {
        nlohmann::json effects=nlohmann::json::array();
        std::size_t effectIndex=0;
        for(const auto* effect:enchant->effects) {
            if(diagnostic) {(*diagnostic)["stage"]="effect";(*diagnostic)["effectIndex"]=++effectIndex;}
            if(!effect) return fail("null-effect");
            if(!effect->baseEffect) return fail("missing-base-effect");
            if(diagnostic) {(*diagnostic)["effectForm"]=effect->baseEffect->GetFormID();(*diagnostic)["hasConditions"]=effect->conditions.head!=nullptr;}
            if(effect->conditions.head) return fail("conditional-effect");
            if(!std::isfinite(effect->effectItem.magnitude)) return fail("non-finite-magnitude");
            if(!std::isfinite(effect->cost)) return fail("non-finite-effect-cost");
            if(diagnostic)(*diagnostic)["stage"]="effect-reference";
            effects.push_back({key(effect->baseEffect),std::bit_cast<std::uint32_t>(effect->effectItem.magnitude),
                effect->effectItem.area,effect->effectItem.duration,std::bit_cast<std::uint32_t>(effect->cost)});
        }
        const auto& d=enchant->data;
        if(diagnostic)(*diagnostic)["stage"]="enchantment-metadata";
        if(!std::isfinite(d.chargeTime)) return fail("non-finite-charge-time");
        nlohmann::json result={1,effects,d.costOverride,d.flags.underlying(),static_cast<int>(d.castingType),
            d.chargeOverride,static_cast<int>(d.delivery),static_cast<int>(d.spellType),
            std::bit_cast<std::uint32_t>(d.chargeTime),key(d.baseEnchantment),key(d.wornRestrictions),
            e->charge,e->removeOnUnequip};
        // Distinguish tempering when the same armor has several enchanted copies.
        const auto* health=extra->GetByType<RE::ExtraHealth>();
        const float value=health?health->health:1.f;
        if(diagnostic)(*diagnostic)["stage"]="tempering";
        if(!std::isfinite(value)) return fail("non-finite-tempering");
        result.push_back(std::bit_cast<std::uint32_t>(value));
        auto signature=result.dump();
        if(diagnostic) {(*diagnostic)["stage"]="serialized";(*diagnostic)["bytes"]=signature.size();}
        if(signature.size()>16384) return fail("signature-over-16384-bytes");
        if(diagnostic)(*diagnostic)["reason"]="ok";
        return signature;
    } catch(const std::exception& error) { return fail(error.what()); }
}
}
