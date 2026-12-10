// SPDX-License-Identifier: GPL-3.0
#include "PhotoBackdrop.h"
#include <RE/Skyrim.h>
#include <SKSE/SKSE.h>
namespace Gallery::PhotoBackdrop {
namespace {
struct OwnedScene {
    RE::NiPointer<RE::NiNode> root,scene,worldScene;
    RE::FormID playerCell{},subjectCell{},subject{};
    Settings traced;
    Colour colour{Colour::Grey};
    unsigned traceSamples{3};
    unsigned updates{},traceDue{};
} owned;
bool Load(Colour colour) {
    RE::NiPointer<RE::NiNode> cached;
    RE::BSModelDB::DBTraits::ArgsType args;
    const auto result=RE::BSModelDB::Demand(ModelPath(colour),cached,args);
    if(!cached){SKSE::log::warn("OG-BACKDROP model load failed code={}",static_cast<int>(result));return false;}
    // Clone before moving/culling. Demand returns a shared model-cache object.
    RE::NiPointer<RE::NiObject> copy(cached->Clone());
    if(!copy || copy.get()==cached.get() || !copy->AsNode())return false;
    owned.root.reset(copy->AsNode());
    owned.root->name=RE::BSFixedString("OutfitGallery:TemporaryBackdrop");
    // Demand's cached geometry has already been processed; its independent clone
    // needs its own shader/geometry bindings before it enters the live scene.
    RE::BSVisit::TraverseScenegraphGeometries(owned.root.get(),[](RE::BSGeometry* geometry){
        auto& data=geometry->GetGeometryRuntimeData();
        if(data.shaderProperty && data.shaderProperty->material) {
            const bool setup=data.shaderProperty->SetupGeometry(geometry);
            SKSE::log::info("OG-BACKDROP-RENDER2 setup name={} success={} renderer={} material={}",geometry->name.c_str(),setup,data.rendererData!=nullptr,data.shaderProperty->material!=nullptr);
        }
        return RE::BSVisit::BSVisitControl::kContinue;
    });
    return true;
}
}
void Stop() {
    if(owned.root){
        owned.root->SetAppCulled(true);
        if(owned.scene && owned.root->parent==owned.scene.get()){
            owned.scene->DetachChild(owned.root.get());owned.scene->UpdateWorldBound();
        }
        SKSE::log::info("OG-BACKDROP removed owned scene");
    }
    owned={};
}
Status Update(RE::Actor* subject,const Settings& settings) {
    if(!settings.enabled){Stop();return Status::Off;}
    auto* ui=RE::UI::GetSingleton();auto* player=RE::PlayerCharacter::GetSingleton();auto* camera=RE::PlayerCamera::GetSingleton();
    if(!ui||!player||!subject||!camera||!camera->cameraRoot||subject->IsDeleted()||subject->IsDisabled()||!subject->Get3D(false)||
        ui->IsMenuOpen(RE::MainMenu::MENU_NAME)||ui->IsMenuOpen(RE::LoadingMenu::MENU_NAME)){Stop();return Status::TargetUnavailable;}
    auto* pc=player->GetParentCell();auto* sc=subject->GetParentCell();
    if(!pc||!sc||!pc->IsAttached()||!sc->IsAttached()||
        (pc!=sc&&(!pc->IsExteriorCell()||!sc->IsExteriorCell()||player->GetWorldspace()!=subject->GetWorldspace()))){Stop();return Status::TargetUnavailable;}
    auto* worldScene=RE::BSShaderManager::State::GetSingleton().shadowSceneNode[0];
    // The actor's existing 3D root is already registered with the live world
    // drawing/culling path. Attach only our clone there, like a temporary prop.
    // Do not attach to a skeleton bone or change any actor transforms/equipment.
    auto* scene=subject->Get3D(false)->AsNode();
    if(!scene || !worldScene){Stop();return Status::TargetUnavailable;}
    if(owned.scene && (scene!=owned.scene.get()||worldScene!=owned.worldScene.get()||pc->GetFormID()!=owned.playerCell||sc->GetFormID()!=owned.subjectCell||subject->GetFormID()!=owned.subject)){
        Stop();return Status::SceneChanged;
    }
    const auto pos=subject->GetPosition(),cam=camera->cameraRoot->world.translate;
    const auto plan=Plan({pos.x,pos.y,pos.z},{cam.x,cam.y,cam.z},settings);
    if(!plan){Stop();return Status::TargetUnavailable;}
    if(owned.root && owned.colour!=settings.colour)Stop();
    if(!owned.root){
        if(!Load(settings.colour)){Stop();return Status::ModelUnavailable;}
        owned.colour=settings.colour;
        owned.scene.reset(scene);owned.worldScene.reset(worldScene);owned.playerCell=pc->GetFormID();owned.subjectCell=sc->GetFormID();owned.subject=subject->GetFormID();
        // Translation below is expressed in world coordinates; account for the
        // scene parent's transform instead of assuming that it is identity.
        owned.scene->AttachChild(owned.root.get(),true);
        SKSE::log::info("OG-BACKDROP attached actor={:08X} route=subject-3D parent={} scale={:.3f}",owned.subject,scene->name.c_str(),scene->world.scale);
    }
    if(owned.root->parent!=owned.scene.get()){Stop();return Status::SceneChanged;}
    const auto& parent=owned.scene->world;
    if(!std::isfinite(parent.scale)||parent.scale<=.0001f){Stop();return Status::SceneChanged;}
    Matrix matrix;for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c)matrix[r][c]=parent.rotate.entry[r][c];
    const auto inverseData=Inverse(matrix);if(!inverseData){Stop();return Status::SceneChanged;}
    RE::NiMatrix3 inverse;for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c)inverse.entry[r][c]=(*inverseData)[r][c];
    RE::NiMatrix3 rotation;
    rotation.entry[0][0]=plan->right.x;rotation.entry[1][0]=plan->right.y;rotation.entry[2][0]=0;
    rotation.entry[0][1]=plan->away.x;rotation.entry[1][1]=plan->away.y;rotation.entry[2][1]=0;
    rotation.entry[0][2]=0;rotation.entry[1][2]=0;rotation.entry[2][2]=1;
    owned.root->local.rotate=inverse*rotation;
    owned.root->local.scale=plan->scale/parent.scale;
    const RE::NiPoint3 target{plan->position.x,plan->position.y,plan->position.z};
    owned.root->local.translate=(inverse*(target-parent.translate))/parent.scale;
    if(auto* floor=owned.root->GetObjectByName(RE::BSFixedString("OG_Backdrop_Floor")))floor->SetAppCulled(!settings.floor);
    owned.root->SetAppCulled(false);
    // A menu can freeze ordinary world updates. Explicitly dirty this owned
    // scene so its transforms and culling bounds cannot remain at cached origin.
    RE::NiUpdateData update{};update.flags.set(RE::NiUpdateData::Flag::kDirty);
    owned.root->Update(update);
    owned.root->UpdateWorldBound();
    owned.scene->UpdateWorldBound();
    if(!(owned.traced==settings)){owned.traced=settings;owned.traceSamples=3;}
    ++owned.updates;
    if(owned.traceSamples && owned.updates>=owned.traceDue){
        owned.traceDue=owned.updates+30;
        --owned.traceSamples;
        const auto& actual=owned.root->world.translate;
        SKSE::log::info("OG-BACKDROP-RENDER2 subject=({:.2f},{:.2f},{:.2f}) camera=({:.2f},{:.2f},{:.2f}) desired=({:.2f},{:.2f},{:.2f}) actual=({:.2f},{:.2f},{:.2f}) scale={:.3f} bound=({:.2f},{:.2f},{:.2f};{:.2f}) parent={} flags={:X}",
            pos.x,pos.y,pos.z,cam.x,cam.y,cam.z,target.x,target.y,target.z,actual.x,actual.y,actual.z,owned.root->world.scale,
            owned.root->worldBound.center.x,owned.root->worldBound.center.y,owned.root->worldBound.center.z,owned.root->worldBound.radius,
            owned.scene->name.c_str(),owned.root->GetFlags().underlying());
        RE::BSVisit::TraverseScenegraphGeometries(owned.root.get(),[](RE::BSGeometry* geometry){
            const auto& data=geometry->GetGeometryRuntimeData();
            const auto* tri=geometry->AsTriShape();
            SKSE::log::info("OG-BACKDROP-RENDER2 shape={} pos=({:.2f},{:.2f},{:.2f}) radius={:.2f} flags={:X} renderer={} shader={} material={}",
                geometry->name.c_str(),geometry->world.translate.x,geometry->world.translate.y,geometry->world.translate.z,geometry->worldBound.radius,
                geometry->GetFlags().underlying(),data.rendererData!=nullptr,data.shaderProperty!=nullptr,data.shaderProperty && data.shaderProperty->material!=nullptr);
            SKSE::log::info("OG-BACKDROP-RENDER3 detail shape={} vertices={} triangles={} shaderFlags={:X} alpha={:.3f}",
                geometry->name.c_str(),tri?tri->GetTrishapeRuntimeData().vertexCount:0,tri?tri->GetTrishapeRuntimeData().triangleCount:0,
                data.shaderProperty?data.shaderProperty->flags.underlying():0,data.shaderProperty && data.shaderProperty->material?data.shaderProperty->QMaterialAlpha():-1.f);
            return RE::BSVisit::BSVisitControl::kContinue;
        });
    }
    return Status::Updated;
}
}
