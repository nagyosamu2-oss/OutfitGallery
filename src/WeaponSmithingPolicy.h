#pragma once
#include "Smithing.h"
namespace Gallery::WeaponSmithingPolicy {
// Only missing standard items reach generation. This value never changes an
// owned individual; owned selection remains entirely in the identity path.
inline float GenerationHealth(float saved,bool reproduce) {
    return reproduce && ValidSmithing(saved)?saved:1.f;
}
inline bool FreshRequest(bool player,bool ordinary,bool weaponOrShield,int owned,float health,bool allowBase=false) {
    return player && ordinary && weaponOrShield && owned==0 && (ValidSmithing(health) || (allowBase && health==1.f));
}
inline bool SavedHealthAllowed(bool weaponSet,bool armor,bool weapon,float health) {
    return health==1.f || ((armor || (weaponSet && weapon)) && ValidSmithing(health));
}
}
