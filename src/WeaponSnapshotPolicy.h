#pragma once
#include <stdexcept>
namespace Gallery::WeaponSnapshotPolicy {
enum class Purpose { RecoverableOriginal, SwitchRollback };
// Temporary summoned objects cannot be registered or reconstructed. A committed
// equipment change may discard them, while try-on still needs a full original.
struct Filter {
    Purpose purpose{Purpose::RecoverableOriginal};
    bool boundRanged{};
    bool IncludeWeapon(bool bound,bool ranged) {
        if(!bound)return true;
        if(purpose==Purpose::RecoverableOriginal)
            throw std::runtime_error("Register bound weapon spells before casting them.");
        boundRanged|=ranged;
        return false;
    }
    bool IncludeAmmo() const {return !boundRanged;}
};
}
