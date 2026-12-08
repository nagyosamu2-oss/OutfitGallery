#include "WornShieldPolicy.h"
#include "WeaponPolicy.h"
#include <cassert>
#include <array>
using namespace Gallery;
int main() {
    using C=WornShieldPolicy::Candidate;
    // This represents any stable native shield with slot39 + ArmorShield,
    // missing equip type, and one exact worn instance. No allowlist is supplied.
    const std::array<C,1> worn{{{true,true,true,true,true}}};
    assert(WornShieldPolicy::Eligible(worn[0]));
    assert(WornShieldPolicy::CanSupplement(false,false,worn));
    // Preserve every native left-hand result, even one we do not recognize.
    assert(!WornShieldPolicy::CanSupplement(true,false,worn));
    // Two-handed weapons/spells or an incompatible right-hand result block it.
    assert(!WornShieldPolicy::CanSupplement(false,true,worn));
    assert(!WornShieldPolicy::CanSupplement(false,false,{}));
    // A second worn native shield is ambiguous even when only one is eligible.
    const std::array<C,2> two{{worn[0],{false,true,true,true,true}}};
    assert(!WornShieldPolicy::CanSupplement(false,false,two));
    const std::array<C,2> twoEligible{{worn[0],worn[0]}};
    assert(!WornShieldPolicy::CanSupplement(false,false,twoEligible));
    for(unsigned field=0;field<5;++field) {
        auto denied=worn;
        switch(field){case 0:denied[0].missingEquipType=false;break;case 1:denied[0].shieldOnlySlot=false;break;
        case 2:denied[0].shieldKeyword=false;break;case 3:denied[0].stableForm=false;break;
        case 4:denied[0].exactWornInstance=false;break;}
        assert(!WornShieldPolicy::CanSupplement(false,false,denied));
        if(field<4)assert(!WornShieldPolicy::Eligible(denied[0]));
        else assert(WornShieldPolicy::Eligible(denied[0]));
    }
    // Native shield presence is still checked against the expected original;
    // the fallback does not bypass the weapon instance/toggle/restore rules.
    const WeaponPolicy::HeldState wanted{0x1234,0xFE00180D,0};
    assert(WeaponPolicy::RestorationMatches(wanted,wanted,false));
    assert(!WeaponPolicy::RestorationMatches(wanted,{0x1234,0,0},false));
    assert(WeaponPolicy::HeldTransition(wanted.left,wanted.left,true)==WeaponPolicy::HeldChange::Keep);
    assert(WeaponPolicy::HeldTransition(wanted.left,wanted.left,false)==WeaponPolicy::HeldChange::ReplaceInstance);
}
