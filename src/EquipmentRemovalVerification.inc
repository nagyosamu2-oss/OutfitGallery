bool VerifyEquipmentRemoval(RE::Actor* actor,bool due) {
        if(verificationRemoving) {
            if(verificationRemovalIDs.empty()?AccessoriesRemoved(actor,verificationTarget):EquipmentIDsRemoved(actor,verificationRemovalIDs)) {
                verificationTicks=0;verificationRemoving=false;
                GALLERY_DIAG("OG-DIAG removal verified preset={} actor={:08X}; cleanup allowed",verificationTarget.name,actor->GetFormID());
                ReclaimManagedItems(actor);
                RefreshFollowerAfterAccessoryRemoval(actor);
                SetStatus(std::string("Equipment set removed.")+(!autoVerifying?weaponReturnNotice:std::string{}));
                AutoVerificationDone(true);
            } else if(due) {
                verificationTicks=0;verificationRemoving=false;
                SetStatus(std::string("Some equipment could not be removed.")+(!autoVerifying?weaponReturnNotice:std::string{}));
                AutoVerificationDone(false);
            }
            return true;
        }
    return false;
}
