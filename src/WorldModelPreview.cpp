#include "WorldModelPreview.h"
#include "WorldModelProjection.h"
#include "WorldModelSurface.h"
#include "WorldModelRenderPolicy.h"
#include "WorldModelMenu.h"
#include "WorldModelReusePolicy.h"
#include "ItemIdentity.h"
#include "ModelThumbnailImage.h"
#include "ModelThumbnailPolicy.h"
#include <d3d11.h>
#include <wrl/client.h>

namespace Gallery::WorldModel {
namespace {
using Microsoft::WRL::ComPtr;
std::mutex mutex;
Item wanted,loadedItem;
unsigned wantedSession{};
ULONGLONG touched{},changed{},lastDiagnostic{},lastProbe{};
std::string message;
ModelThumbnailOutcome thumbnailOutcome{ModelThumbnailOutcome::Pending};
ULONGLONG invalidCropSince{};unsigned invalidCropTicks{};
RE::TESObjectARMO* current{};
bool owned{},failed{},captureLogged{};
unsigned settled{},sceneSession{};
bool renderedReady{},pipelineVerified{},editorWasActive{};
struct CachedModel {Item item;RE::TESObjectARMO* form;};
std::vector<CachedModel> cache;
struct WarmModel {Item item;RE::TESObjectARMO* form;unsigned session;ULONGLONG after;};
std::optional<WarmModel> warm;
RE::NiPoint3 savedPos{},savedPosCopy{};
float savedScale{},savedScaleCopy{};
RE::INTERFACE_LIGHT_SCHEME savedScheme{};
bool savedInput{};
std::optional<ModelCrop> crop,measuredCrop;
bool pixelsVisible{true};
WorldModelSurface surface;
std::atomic<bool> hasImage{};
unsigned imageWidth{},imageHeight{};

bool ForeignMenu() {
    auto* ui=RE::UI::GetSingleton();
    if(!ui)return true;
    for(const char* name:{"InventoryMenu","MagicMenu","ContainerMenu","BarterMenu","Crafting Menu","GiftMenu","RaceSex Menu","Main Menu","Loading Menu"})
        if(ui->IsMenuOpen(name))return true;
    return false;
}
bool Idle(RE::Inventory3DManager* manager) {return !manager->GetRuntimeData().loadTask;}
bool Complete(RE::Inventory3DManager* manager) {
    auto& rt=manager->GetRuntimeData();
    if(rt.loadTask)return false;
    for(auto& entry:rt.loadedModels)
        if(!entry.itemBase || !entry.modelObj || !entry.spModel || entry.spModel->worldBound.radius<=0)return false;
    return true;
}
bool Ours(RE::Inventory3DManager* manager) {
    for(auto& entry:manager->GetRuntimeData().loadedModels)
        if(std::none_of(cache.begin(),cache.end(),[&](const auto& item){return entry.itemBase==item.form || entry.modelObj==item.form;}))return false;
    return true;
}
void Finish(RE::Inventory3DManager* manager) {
    // End3D owns unloading. UnloadInventoryItem before End3D can leave entries
    // whose node has already been removed. Never tear down an asynchronous load.
    manager->End3D();
    manager->itemPos=savedPos;manager->itemPosCopy=savedPosCopy;
    manager->itemScale=savedScale;manager->itemScaleCopy=savedScaleCopy;
    manager->currentLightScheme=savedScheme;
    manager->GetRuntimeData().enableUserInput=savedInput;
    owned=false;current=nullptr;settled=0;sceneSession=0;cache.clear();renderedReady=false;crop.reset();hasImage=false;
    SKSE::log::info("OG-WORLD-MODEL scene closed");
}
bool SameItem(const Item& a,const Item& b) {return a.plugin==b.plugin && a.localID==b.localID;}
}
void Request(const Item& item,unsigned session) {
    std::scoped_lock lock(mutex);
    const auto now=GetTickCount64();
    if(session!=wantedSession || !SameItem(item,wanted)) {
        if(session!=wantedSession)failed=false;
        wanted=item;wantedSession=session;changed=now;hasImage=false;captureLogged=false;thumbnailOutcome=ModelThumbnailOutcome::Pending;
        message=failed?"Preview unavailable. Reopen the gallery to retry.":"Loading model...";
    }
    touched=now;
}
bool Due() {std::scoped_lock lock(mutex);return owned || touched!=0 || WorldModelMenu::Requested();}
void Prime(const std::vector<Item>& items,unsigned session) {
    // Metadata for at most eight rows; at most one actual model is warmed later.
    // This runs on the same game-thread command path as catalog confirmation.
    std::scoped_lock lock(mutex);warm.reset();
    if(REL::Module::IsVR())return;
    std::size_t inspected=0;
    for(const auto& item:items) {
        if(inspected++==8)break;
        auto* form=ResolveItem(item);auto* armor=form?form->As<RE::TESObjectARMO>():nullptr;
        if(!armor)continue;
        const auto* male=armor->worldModels[0].GetModel();const auto* female=armor->worldModels[1].GetModel();
        if((male && *male) || (female && *female)) {warm=WarmModel{item,armor,session,GetTickCount64()+80};break;}
    }
}
void ClearRequest() {
    std::scoped_lock lock(mutex);touched=0;hasImage=false;
}
void Tick(bool editorActive,unsigned session,bool hostVisible) {
    bool sceneNeeded;{std::scoped_lock lock(mutex);sceneNeeded=(editorActive && hostVisible) || owned;}
    WorldModelMenu::Update(sceneNeeded);
    std::scoped_lock lock(mutex);
    if(editorActive && !editorWasActive)pipelineVerified=false;
    editorWasActive=editorActive;
    if(REL::Module::IsVR()){message="Model preview is unavailable on VR.";return;}
    auto* manager=RE::Inventory3DManager::GetSingleton();if(!manager)return;
    const auto now=GetTickCount64();
    if(!hostVisible){hasImage=false;if(editorActive)message="Preview unavailable while game menus are hidden.";}
    const bool foreign=ForeignMenu();
    if(owned && Idle(manager))settled=std::min(settled+1,4u);else settled=0;
    if(owned && (!Ours(manager) || foreign)) {
        if(Ours(manager) && (Complete(manager) || (Idle(manager) && settled>=2)))Finish(manager);
        else {
            SKSE::log::warn("OG-WORLD-MODEL ownership changed; no teardown of foreign/incomplete scene");
            owned=false;current=nullptr;cache.clear();warm.reset();crop.reset();hasImage=false;failed=true;
        }
    }
    const bool keep=editorActive && hostVisible && !foreign && !failed && (!owned || sceneSession==session);
    if(!keep) {
        warm.reset();hasImage=false;
        if(owned && Idle(manager) && settled>=2)Finish(manager);
        return;
    }
    const bool hover=wantedSession==session && touched && now-touched<350;
    Item target;RE::TESObjectARMO* next=nullptr;bool cached=false,warming=false;
    if(hover) {
        target=wanted;
        const auto it=std::find_if(cache.begin(),cache.end(),[&](const auto& entry){return SameItem(entry.item,target);});
        cached=it!=cache.end();
        if(!cached && now-changed<12)return;
        if(cached)next=it->form;
        else {auto* form=ResolveItem(target);next=form?form->As<RE::TESObjectARMO>():nullptr;}
        if(!next){message="Model unavailable.";thumbnailOutcome=ModelThumbnailOutcome::Unavailable;return;}
        const auto* male=next->worldModels[0].GetModel();const auto* female=next->worldModels[1].GetModel();
        if((!male || !*male) && (!female || !*female)){message="No world model.";thumbnailOutcome=ModelThumbnailOutcome::NoModel;return;}
    } else if(warm && warm->session==session && now>=warm->after) {
        target=warm->item;next=warm->form;warming=true;
        if(std::any_of(cache.begin(),cache.end(),[&](const auto& entry){return entry.form==next;}) || cache.size()>=WorldModelCacheLimit){warm.reset();return;}
    } else return; // retain the bounded scene cache while the editor is open

    auto& rt=manager->GetRuntimeData();
    if(!owned || next!=current) {
        const bool recover=RecoverIdleWorldModel(owned,bool(rt.loadTask),Complete(manager),settled);
        const auto action=recover?WorldModelLoadAction::restart:PlanWorldModelLoad(owned,Complete(manager),settled,cached,cache.size());
        if(recover)SKSE::log::warn("OG-WORLD-MODEL recovering idle scene with unusable display bounds old={:08X} next={:08X} idleTicks={}",current?current->GetFormID():0,next->GetFormID(),settled);
        if(action==WorldModelLoadAction::wait)return;
        if(action==WorldModelLoadAction::restart)Finish(manager);
        if(!owned) {
            if(rt.loadTask || !rt.loadedModels.empty()){message="Inventory model preview is busy.";return;}
            savedPos=manager->itemPos;savedPosCopy=manager->itemPosCopy;
            savedScale=manager->itemScale;savedScaleCopy=manager->itemScaleCopy;
            savedScheme=manager->currentLightScheme;savedInput=rt.enableUserInput;
            manager->Begin3D(RE::INTERFACE_LIGHT_SCHEME::kInventory);
            owned=true;sceneSession=session;
        }
        if(std::none_of(cache.begin(),cache.end(),[&](const auto& entry){return entry.form==next;}))cache.push_back({target,next});
        current=next;loadedItem=target;settled=0;renderedReady=false;
        crop.reset();measuredCrop.reset();hasImage=false;captureLogged=false;lastDiagnostic=0;lastProbe=0;pixelsVisible=true;invalidCropSince=0;invalidCropTicks=0;thumbnailOutcome=ModelThumbnailOutcome::Pending;
        // Vanilla's loader selects/reorders cached models itself. No unload or
        // manual edits to its model array; only a bounded scene restart evicts.
        manager->LoadInventoryItem(next,nullptr);
        if(warming)warm.reset();
        SKSE::log::info("OG-WORLD-MODEL load {:08X} {} cached={} warm={} tracked={}",next->GetFormID(),target.name,cached,warming,cache.size());
        return;
    }
    if(owned && next==current && !SameItem(loadedItem,target))loadedItem=target;
    if(warming){warm.reset();return;}
    if(!Complete(manager) || rt.loadedModels.empty() || !renderedReady)return;
    auto* scene=RE::UI3DSceneManager::GetSingleton();const auto screen=RE::BSGraphics::Renderer::GetScreenSize();
    auto* node=rt.loadedModels.back().spModel.get();if(!scene || !node)return;
    auto& frustum=scene->viewFrustum;
    crop=ProjectWorldModel(frustum.fLeft,frustum.fRight,frustum.fBottom,frustum.fTop,
        node->local.translate.y,node->worldBound.center.x,node->worldBound.center.z,
        node->worldBound.radius,screen.width,screen.height);
    if(!crop) {
        message="Model is outside the preview area.";
        if(!invalidCropTicks)invalidCropSince=now;
        ++invalidCropTicks;
        // Wait for two updates and a brief settling interval; do not mistake
        // the first post-load projection for a persistent off-screen model.
        if(ModelThumbnailOutsideReady(invalidCropTicks,now,invalidCropSince))
            thumbnailOutcome=ModelThumbnailOutcome::Outside;
    } else {invalidCropSince=0;invalidCropTicks=0;thumbnailOutcome=ModelThumbnailOutcome::Pending;}
}

void BeforeRender() {
    std::scoped_lock lock(mutex);
    hasImage=false;
    if(!owned && !touched)surface.Reset();
    if(!owned)return;
    auto* manager=RE::Inventory3DManager::GetSingleton();
    if(!manager)return;
    if(Complete(manager) && renderedReady && (!touched || GetTickCount64()-touched>=350 || !SameItem(wanted,loadedItem)))return;
    const auto now=GetTickCount64();
    const auto plan=PlanWorldModelRender(owned,Ours(manager),ForeignMenu(),SameItem(wanted,loadedItem),
        touched && now-touched<350,Complete(manager),crop.has_value());
    if(!plan.pump)return;
    // The previous trial waited for Complete/crop before the first Render.
    // Keep the standard render/update running even while waiting for its model.
    // Never show the tiny pump capture as an equipment preview.
    const auto report=[&] {
        if(lastDiagnostic && now-lastDiagnostic<2000)return;
        lastDiagnostic=now;
        const auto& rt=manager->GetRuntimeData();
        const auto* node=rt.loadedModels.empty()?nullptr:rt.loadedModels.back().spModel.get();
        auto* ui=RE::UI::GetSingleton();
        SKSE::log::info("OG-WORLD-MODEL pump form={:08X} task={} models={} node={} radius={} complete={} projected={} requested={} pauseGuard={}",
            current->GetFormID(),bool(rt.loadTask),rt.loadedModels.size(),node!=nullptr,
            node?node->worldBound.radius:0.f,Complete(manager),crop.has_value(),bool(touched && now-touched<350),ui && ui->IsPauseMenuDisabled());
    };
    // Use the renderer's device. Swap-chain GetDevice is unsafe with the
    // Community Shaders D3D12 proxy (borrowed D3D11 device ownership).
    ComPtr<ID3D11Device> device=reinterpret_cast<ID3D11Device*>(RE::BSGraphics::Renderer::GetDevice());
    if(!device)return;
    ComPtr<ID3D11DeviceContext> context;device->GetImmediateContext(&context);
    ComPtr<ID3D11RenderTargetView> target;
    ComPtr<ID3D11DepthStencilView> depth;
    context->OMGetRenderTargets(1,&target,&depth);
    if(!target) {
        // Some before-render callbacks run with no output bound yet. Borrow the
        // engine's current window view; Surface owns only its added reference.
        if(auto* data=RE::BSGraphics::Renderer::GetRendererDataSingleton())
            target=reinterpret_cast<ID3D11RenderTargetView*>(data->renderWindows[0].renderView);
    }
    if(!target){message="No render target.";report();return;}
    ComPtr<ID3D11Resource> resource;target->GetResource(&resource);
    ComPtr<ID3D11Texture2D> frame;
    if(FAILED(resource.As(&frame)))return;
    D3D11_TEXTURE2D_DESC desc{};frame->GetDesc(&desc);
    if(desc.SampleDesc.Count!=1 || desc.ArraySize!=1){message="This render target is not supported.";return;}
    // Projection and drawing must refer to the same physical surface. Refuse
    // dynamic-resolution mismatches instead of showing misleading/cropped gear.
    auto c=plan.publish?measuredCrop.value_or(*crop):ModelCrop{0,0,1,1};
    const auto screen=RE::BSGraphics::Renderer::GetScreenSize();
    if(desc.Width!=screen.width || desc.Height!=screen.height || c.x+c.width>desc.Width || c.y+c.height>desc.Height){message="Render resolution does not match the preview.";return;}
    if(!lastDiagnostic)report();
    const bool inspect=plan.publish && !pipelineVerified && !measuredCrop && (!lastProbe || now-lastProbe>=2000);
    WorldModelSurfaceProbe probe;
    try {
        if(!surface.Capture(device.Get(),context.Get(),target.Get(),c,[manager]{manager->Render();},inspect?&probe:nullptr)) {
            message="Could not capture this model.";return;
        }
    } catch(const std::exception& e) {
        message="Model capture failed.";failed=true;thumbnailOutcome=ModelThumbnailOutcome::Unavailable;
        SKSE::log::warn("OG-WORLD-MODEL capture failed: {}",e.what());return;
    }
    if(Complete(manager))renderedReady=true;
    if(inspect) {
        lastProbe=now;pixelsVisible=!probe.supported || probe.pixels.changed>0;
        const auto b=probe.pixels.bounds.value_or(ModelCrop{});
        SKSE::log::info("OG-WORLD-MODEL pixels form={:08X} supported={} changed={} bounds={},{},{},{} targetChanged={} input={}",
            current->GetFormID(),probe.supported,probe.pixels.changed,b.x,b.y,b.width,b.height,probe.targetChanged,manager->GetRuntimeData().enableUserInput);
        if(probe.supported && probe.pixels.bounds) {
            pipelineVerified=true;
            // Use the actual drawn pixels if the engine's projection differs.
            const unsigned pad=std::max(4u,std::max(b.width,b.height)/16);
            const unsigned left=b.x>pad?b.x-pad:0,top=b.y>pad?b.y-pad:0;
            const unsigned right=std::min(desc.Width,b.x+b.width+pad),bottom=std::min(desc.Height,b.y+b.height+pad);
            measuredCrop=ModelCrop{left,top,right-left,bottom-top};
        }
    }
    report();
    if(plan.publish && !pixelsVisible) {message="Model pixels are not visible yet.";return;}
    if(!plan.publish) {message="Waiting for model update...";return;}
    if(!captureLogged) {
        SKSE::log::info("OG-WORLD-MODEL capture {:08X} crop={},{},{},{} surface={}x{} format={} hoverMs={}",
            current->GetFormID(),c.x,c.y,c.width,c.height,desc.Width,desc.Height,static_cast<unsigned>(desc.Format),GetTickCount64()-changed);
        captureLogged=true;
    }
    imageWidth=c.width;imageHeight=c.height;hasImage=true;thumbnailOutcome=ModelThumbnailOutcome::Ready;message.clear();
}
void BeforeLoad() {
    WorldModelMenu::Update(false);
    std::scoped_lock lock(mutex);
    auto* manager=RE::Inventory3DManager::GetSingleton();
    if(owned && manager && Ours(manager) && Complete(manager))Finish(manager);
    else if(owned)SKSE::log::warn("OG-WORLD-MODEL load boundary during incomplete scene; references dropped");
    owned=false;current=nullptr;cache.clear();warm.reset();crop.reset();hasImage=false;touched=0;failed=true;renderedReady=false;pipelineVerified=false;editorWasActive=false;
}
void* View(){return hasImage?surface.View():nullptr;}
ModelThumbnailOutcome ReadThumbnail(const Item& item,unsigned session,ModelThumbnailImage& out) {
    // Result and image are inspected under one lock: no stale message or
    // Ready/image race may classify a different request as unavailable.
    std::scoped_lock lock(mutex);
    if(wantedSession!=session || !SameItem(item,wanted))return ModelThumbnailOutcome::Pending;
    if(failed)return ModelThumbnailOutcome::Unavailable;
    if(hasImage && sceneSession==session && SameItem(item,loadedItem))
        return CopyModelThumbnail(static_cast<ID3D11ShaderResourceView*>(surface.View()),ModelThumbnailSingleBytes,out)?
            ModelThumbnailOutcome::Ready:ModelThumbnailOutcome::Unavailable;
    // ClearRequest invalidates the previous image even if its status was Ready.
    return thumbnailOutcome==ModelThumbnailOutcome::Ready?ModelThumbnailOutcome::Pending:thumbnailOutcome;
}

float Aspect(){return imageHeight?float(imageWidth)/imageHeight:1.f;}
std::string Message(){std::scoped_lock lock(mutex);return message;}
}
