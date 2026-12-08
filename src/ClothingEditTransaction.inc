// Game-thread transaction; shared with the actor-isolation regression test.
void ApplyClothingEdit(const Preset& preset,RE::Actor* actor) {
    const auto state=actor?FindActorLook(actor->GetFormID()):nullptr;
    if(!ClothingEditActive() || !state || clothingEditActor!=actor->GetFormID() || state->look.load()!=clothingEditLast)
        throw std::runtime_error("Appearance changed outside the editor. Cancel and reopen it.");
    ApplyTransmog(preset,actor,true);
    clothingEditLast=state->look.load();
}
void CancelClothingEdit(RE::Actor* actor) {
    if(!ClothingEditActive() || (actor && clothingEditActor!=actor->GetFormID()))return;
    const auto state=FindActorLook(clothingEditActor);
    const auto held=state?state->actor.get():RE::NiPointer<RE::Actor>{};
    if(!actor)actor=held.get();
    if(state && state->look.load()==clothingEditLast) {
        if(actor)state->pauseReasons=UpdatedAppearancePauseMask(actor,clothingEditOriginal && clothingEditOriginal->tryOn,state->pauseReasons.load());
        RestoreHiddenNodes(*state);state->look.store(clothingEditOriginal);
        state->firstPersonTraces=2;state->firstPersonStyled=false;renderCoverage=0;if(actor)Refresh(actor);
    }
    clothingEditOriginal.reset();clothingEditLast.reset();clothingEditActor=0;clothingEditActive=false;
}
void CommitClothingEdit(RE::Actor* actor,bool appearanceOnly) {
    if(!ClothingEditActive() || !actor || clothingEditActor!=actor->GetFormID())
        throw std::runtime_error("Clothing edit session changed.");
    const auto state=FindActorLook(clothingEditActor);
    const auto current=state?state->look.load():nullptr;
    if(!current || !current->tryOn || current!=clothingEditLast)throw std::runtime_error("Clothing edit session changed.");
    if(appearanceOnly) {
        auto next=std::make_shared<Look>(*current);
        next->tryOn=false;next->beforeTryOn.reset();next->editedClothing=true;
        state->look.store(next);SetTransmogAutoOwned(actor,false);
        SetActorAppearancePauseMask(actor,UpdatedAppearancePauseMask(actor,false,state->pauseReasons.load()));
    } else {
        // Caller has applied and verified actual clothes. Discard the trial,
        // not restore its opening look over those newly equipped clothes.
        ClearActorTransmog(actor);
    }
    clothingEditOriginal.reset();clothingEditLast.reset();clothingEditActor=0;clothingEditActive=false;
}
