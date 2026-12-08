#include "ClothingConfirmHold.h"
#define NOMINMAX
#include "ModelThumbnailImage.h"
#include "ModelThumbnailPolicy.h"
#include "ClothingPanelAccess.h"
#include "ClothingModelNavigation.h"
#include <cassert>
#include <array>
using Microsoft::WRL::ComPtr;
using namespace Gallery;
int main() {
    assert(!ModelThumbnailExpired(1999,0) && ModelThumbnailExpired(2000,0));
    assert(!ModelThumbnailExpired(5,10));
    using O=ModelThumbnailOutcome;using W=ModelThumbnailWait;using P=ModelThumbnailPhase;
    assert(ModelThumbnailNext(false,249,0,O::Pending)==W::Wait);
    assert(ModelThumbnailNext(false,250,0,O::Pending)==W::Defer);
    assert(ModelThumbnailNext(true,1999,0,O::Pending)==W::Wait);
    assert(ModelThumbnailNext(true,2000,0,O::Pending)==W::Skip);
    assert(ModelThumbnailNext(false,5,10,O::Pending)==W::Wait);
    for(auto outcome:{O::NoModel,O::Outside,O::Unavailable,O::Ready})
        assert(ModelThumbnailNext(false,1,0,outcome)==W::Skip);
    assert(!ModelThumbnailOutsideReady(1,100,0));
    assert(!ModelThumbnailOutsideReady(2,99,0));
    assert(!ModelThumbnailOutsideReady(2,1,2));
    assert(ModelThumbnailOutsideReady(2,100,0));
    // A slow first row yields to fresh rows, then receives its longer retry.
    std::array<P,4> phases{P::Retry,P::Fresh,P::Fresh,P::Done};
    assert(NextModelThumbnail(phases)==1);
    phases[1]=P::Done;assert(NextModelThumbnail(phases)==2);
    phases[2]=P::Done;assert(NextModelThumbnail(phases)==0);
    // A newly visible item outranks a slow retry without making it permanent.
    phases[3]=P::Fresh;assert(NextModelThumbnail(phases)==3);
    phases[3]=P::Done;phases[0]=P::Done;assert(!NextModelThumbnail(phases));

    assert(ModelThumbnailBudget(0,ModelThumbnailSingleBytes) && !ModelThumbnailBudget(ModelThumbnailBytes,1));
    assert(!ClothingPanelHoverZone(false,false,50,50,0,0,100,100,12));
    assert(ClothingPanelHoverZone(false,false,95,50,0,0,100,100,12));
    assert(ClothingPanelHoverZone(false,true,50,50,0,0,100,100,12));
    assert(ClothingPanelHoverZone(true,false,50,50,0,0,100,100,12));
    for(int columns=3;columns<=8;++columns) {
        const auto width=static_cast<std::size_t>(columns);
        assert(MoveClothingModelCursor(0,20,columns,-1,0)==0);
        assert(MoveClothingModelCursor(0,20,columns,1,0)==1);
        assert(MoveClothingModelCursor(width-1,20,columns,1,0)==width-1);
        assert(MoveClothingModelCursor(width,20,columns,-1,0)==width);
        assert(MoveClothingModelCursor(0,20,columns,0,1)==width);
        assert(MoveClothingModelCursor(width,20,columns,0,-1)==0);
        assert(MoveClothingModelCursor(width-1,20,columns,0,-1)==width-1);
        assert(MoveClothingModelCursor(19,20,columns,0,1)==19);
        assert(MoveClothingModelCursor(width-1,width+1,columns,0,1)==width);
    }
    assert(!MoveClothingModelCursor(0,0,4,1,0));
    assert(ModelThumbnailNearRows(100,20,35,4)==std::vector<std::size_t>({36,37,38,39,16,17,18,19,40,41,42,43,12,13,14,15}));
    assert(ModelThumbnailNearRows(5,0,3,4)==std::vector<std::size_t>({4}));
    assert(ModelThumbnailNearRows(0,0,0,4).empty());
    assert(ModelThumbnailNearRows(20,20,20,4).empty());
    for(int width=3;width<=8;++width) {
        const auto neighbor=ModelThumbnailNearRows(200,width*4,width*6-1,width);
        assert(neighbor.size()==static_cast<std::size_t>(4*width) && neighbor.size()<=ModelThumbnailPrefetchLimit);
        for(auto n:neighbor)assert(n<200 && (n<static_cast<unsigned>(width*4) || n>=static_cast<unsigned>(width*6)));
    }
    ClothingConfirmHold hold;using A=ClothingConfirmAction;
    assert(hold.Update(true,true,true,2,100)==A::None);
    assert(hold.Update(true,false,true,2,699)==A::None);
    assert(hold.Update(true,false,true,2,700)==A::Lock);
    assert(hold.Update(true,false,true,2,6000)==A::None);
    assert(hold.Update(true,false,false,2,6001)==A::None);
    assert(hold.Update(true,true,true,2,7000)==A::None);
    assert(hold.Update(true,false,false,2,7100)==A::Tap);
    hold.Update(true,true,true,2,8000);assert(hold.Update(false,false,true,2,10000)==A::None);
    assert(hold.Update(true,false,false,2,10001)==A::None);
    hold.Update(true,true,true,2,11000);assert(hold.Update(true,false,true,3,13000)==A::None);
    assert(hold.Update(true,false,false,3,13001)==A::None);
    assert(hold.Update(true,true,false,2,14000)==A::Tap);
    ClothingPanelAccess access;
    assert(!access.Update(false,true,false,true,.1f));
    assert(access.Update(false,true,false,true,.1f));
    assert(access.Update(false,false,false,true,.1f));
    assert(access.Update(false,false,true,true,.1f));
    for(int n=0;n<6;++n)access.Update(false,false,false,true,.1f);
    assert(!access.open);
    assert(access.Update(true,false,false,true,.1f));
    assert(!access.Update(true,false,false,false,.1f));
    ComPtr<ID3D11Device> device;ComPtr<ID3D11DeviceContext> context;
    assert(SUCCEEDED(D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_WARP,nullptr,0,nullptr,0,D3D11_SDK_VERSION,&device,nullptr,&context)));
    D3D11_TEXTURE2D_DESC desc{};desc.Width=2;desc.Height=2;desc.MipLevels=1;desc.ArraySize=1;desc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;desc.SampleDesc.Count=1;desc.Usage=D3D11_USAGE_DEFAULT;desc.BindFlags=D3D11_BIND_SHADER_RESOURCE;
    std::array<unsigned,4> pixels{0xFF00FF00,0xFFFFFFFF,0xFF0000FF,0xFFFF0000};
    D3D11_SUBRESOURCE_DATA initial{pixels.data(),8,0};ComPtr<ID3D11Texture2D> texture;
    assert(SUCCEEDED(device->CreateTexture2D(&desc,&initial,&texture)));ComPtr<ID3D11ShaderResourceView> view;
    assert(SUCCEEDED(device->CreateShaderResourceView(texture.Get(),nullptr,&view)));
    ModelThumbnailImage snapshot;assert(!CopyModelThumbnail(view.Get(),15,snapshot));assert(!snapshot.texture);
    assert(CopyModelThumbnail(view.Get(),16,snapshot));assert(snapshot.texture.get()!=view.Get() && snapshot.width==2 && snapshot.bytes==16);
    view.Reset();texture.Reset(); // independent texture and view survive source release
    ComPtr<ID3D11Resource> resource;static_cast<ID3D11ShaderResourceView*>(snapshot.texture.get())->GetResource(&resource);
    ComPtr<ID3D11Texture2D> copied;assert(SUCCEEDED(resource.As(&copied)));
    desc.BindFlags=0;desc.Usage=D3D11_USAGE_STAGING;desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
    ComPtr<ID3D11Texture2D> staging;assert(SUCCEEDED(device->CreateTexture2D(&desc,nullptr,&staging)));
    context->CopyResource(staging.Get(),copied.Get());D3D11_MAPPED_SUBRESOURCE map{};
    assert(SUCCEEDED(context->Map(staging.Get(),0,D3D11_MAP_READ,0,&map)));
    for(unsigned y=0;y<2;++y)for(unsigned x=0;x<2;++x)assert(reinterpret_cast<const unsigned*>(static_cast<const char*>(map.pData)+y*map.RowPitch)[x]==pixels[y*2+x]);
    context->Unmap(staging.Get(),0);
}
