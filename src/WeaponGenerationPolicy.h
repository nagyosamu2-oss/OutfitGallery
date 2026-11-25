#pragma once
namespace Gallery::WeaponGenerationPolicy {
enum class Decision {Reuse,Create,OmitAmmo,Refuse};
constexpr Decision Decide(int owned,unsigned needed,bool ammo,bool allowed,bool blocked,bool ordinary) {
    if(owned<0 || needed==0)return Decision::Refuse;
    if(static_cast<unsigned>(owned)>=needed)return Decision::Reuse;
    if(!allowed)return Decision::Refuse;
    if(ammo)return Decision::OmitAmmo;
    // Fresh singleton proof only. Never add into an existing same-base stack.
    return owned==0 && needed==1 && !blocked && ordinary?Decision::Create:Decision::Refuse;
}
}
