#include <cstdint>
#include <string>
#include <vector>
#include <stdexcept>
#include <iostream>
namespace RE {struct Actor {std::uint32_t GetFormID(){return 0x14;}};}
namespace Gallery {
bool verificationRemoving{},autoVerifying{};
unsigned verificationTicks{};
std::vector<std::uint32_t> verificationRemovalIDs;
struct {std::string name="Saved outfit";} verificationTarget;
std::string weaponReturnNotice,status;
bool removed{},done{},result{};
unsigned cleanupCalls{},targetChecks{},idChecks{},refreshes{};
std::vector<std::string> order;
bool AccessoriesRemoved(RE::Actor*,const auto&){++targetChecks;return removed;}
bool EquipmentIDsRemoved(RE::Actor*,const auto&){++idChecks;return removed;}
void ReclaimManagedItems(RE::Actor*){++cleanupCalls;order.push_back("cleanup");}
void RefreshFollowerAfterAccessoryRemoval(RE::Actor*){++refreshes;order.push_back("refresh");}
void SetStatus(std::string text){status=text;order.push_back("status");}
void AutoVerificationDone(bool ok){done=true;result=ok;order.push_back("done");}
#define GALLERY_DIAG(...) ((void)0)
#include "EquipmentRemovalVerification.inc"
void check(bool b){if(!b)throw std::runtime_error("Verified removal cleanup regression");}
void reset(){verificationRemoving=true;verificationTicks=1;verificationRemovalIDs.clear();autoVerifying=false;weaponReturnNotice=" Weapon return: restored";removed=done=result=false;cleanupCalls=targetChecks=idChecks=refreshes=0;status.clear();order.clear();}
}
int main(){using namespace Gallery;RE::Actor actor;
    reset();removed=true;check(VerifyEquipmentRemoval(&actor,false));
    check(cleanupCalls==1 && targetChecks==1 && !idChecks && done && result && !verificationTicks && !verificationRemoving);
    check(order==std::vector<std::string>{"cleanup","refresh","status","done"});
    check(status=="Equipment set removed. Weapon return: restored");
    check(!VerifyEquipmentRemoval(&actor,true) && cleanupCalls==1); // No double cleanup.
    reset();check(VerifyEquipmentRemoval(&actor,false));check(verificationTicks==1 && verificationRemoving && !cleanupCalls && !done);
    removed=true;check(VerifyEquipmentRemoval(&actor,true));check(cleanupCalls==1 && result); // Deferred success.
    reset();check(VerifyEquipmentRemoval(&actor,true));check(!cleanupCalls && !refreshes && done && !result && !verificationTicks);
    reset();verificationRemovalIDs={100,200};removed=true;check(VerifyEquipmentRemoval(&actor,true));check(idChecks==1 && !targetChecks && cleanupCalls==1);
    reset();autoVerifying=true;removed=true;VerifyEquipmentRemoval(&actor,false);check(status=="Equipment set removed.");
    std::cout<<"PASS: actual removal-verification path cleans once only after success; wait/failure/explicit IDs/status preserved\n";
}
