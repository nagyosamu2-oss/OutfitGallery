// Render thread only. Pose thumbnails use the existing pre-render crop, but a
// separate folder/metadata transaction; no outfit or retake preset is written.
const std::filesystem::path posePhotoFolder="Data/SKSE/Plugins/OutfitGallery/Captures/Poses";
std::optional<PosePresets::Entry> posePhotoTarget;
unsigned posePhotoDelay{},posePhotoSerial{};
std::string PosePhotoPath(const std::string& name) {
    return PosePresets::ValidPhoto(name)?(posePhotoFolder/name).generic_string():std::string{};
}
void ProcessPosePhotoCapture(bool settled,bool effectsUnavailable) {
    for(const auto& name:PosePresets::TakeRetiredPhotos()) {
        const auto path=PosePhotoPath(name);if(path.empty())continue;
        DisposePortraitView(path);std::error_code ignored;std::filesystem::remove(std::filesystem::path(path),ignored);
    }
    auto snapshot=PosePresets::Read();
    if(!posePhotoTarget && snapshot.photo && active) {
        posePhotoTarget=snapshot.photo;posePhotoDelay=3;posePhotoSerial=studioOpenSerial.load();saveBusy=true;
    }
    if(!posePhotoTarget)return;
    if(!active || posePhotoSerial!=studioOpenSerial.load() || !snapshot.photo || !PosePresets::SamePose(*posePhotoTarget,*snapshot.photo) || effectsUnavailable) {
        PosePresets::CancelPhoto(effectsUnavailable?"Pose photo cancelled because the effect is not ready.":std::string{});posePhotoTarget.reset();posePhotoDelay=0;saveBusy=false;
        if(effectsUnavailable)SetStatus(Tr("Pose photo cancelled because the effect is not ready."));
        return;
    }
    if(!settled || !posePhotoDelay || --posePhotoDelay)return;
    std::filesystem::path file;bool committed=false;
    try {
        file=CapturePosePortrait(detachedPreview.load());
        if(file.parent_path().lexically_normal()!=posePhotoFolder.lexically_normal() || !PosePresets::ValidPhoto(file.filename().string()))throw std::runtime_error("Unexpected pose photo destination");
        PosePresets::CommitPhoto(*posePhotoTarget,file.filename().string());committed=true;
        const auto result=PosePresets::Read();SetStatus(Tr(result.message.c_str()));
        ShowCapturedPhotoFeedback(file,studioOpenSerial.load());
    }catch(const std::exception& e) {
        PosePresets::CancelPhoto(e.what());SetStatus(e.what());
        if(!committed && file.parent_path().lexically_normal()==posePhotoFolder.lexically_normal() && PosePresets::ValidPhoto(file.filename().string())) {
            std::error_code ignored;std::filesystem::remove(file,ignored);
        }
    }
    posePhotoTarget.reset();posePhotoDelay=0;saveBusy=false;
}
