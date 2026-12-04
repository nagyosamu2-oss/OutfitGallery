#define NOMINMAX
#include "WorldModelSurface.h"
#include "WorldModelRenderPolicy.h"
#include <vector>
#include <stdexcept>
#include <iostream>
#include <limits>
using Microsoft::WRL::ComPtr;
using namespace Gallery;
void Check(bool ok,const char* text){if(!ok)throw std::runtime_error(text);}
void HR(HRESULT hr){Check(SUCCEEDED(hr),"D3D operation failed");}
std::vector<unsigned char> Read(ID3D11Device* dev,ID3D11DeviceContext* ctx,ID3D11Texture2D* tex) {
    D3D11_TEXTURE2D_DESC d{};tex->GetDesc(&d);const unsigned w=d.Width,h=d.Height;
    d.BindFlags=0;d.MiscFlags=0;d.Usage=D3D11_USAGE_STAGING;d.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
    ComPtr<ID3D11Texture2D> staging;HR(dev->CreateTexture2D(&d,nullptr,&staging));ctx->CopyResource(staging.Get(),tex);
    D3D11_MAPPED_SUBRESOURCE map{};HR(ctx->Map(staging.Get(),0,D3D11_MAP_READ,0,&map));
    std::vector<unsigned char> pixels(w*h*4);
    for(unsigned y=0;y<h;++y)std::copy_n(static_cast<unsigned char*>(map.pData)+y*map.RowPitch,w*4,pixels.data()+y*w*4);
    ctx->Unmap(staging.Get(),0);return pixels;
}
int main(){try {
    std::vector<unsigned char> padded(3*32,6);
    auto emptyPixels=FindWorldModelPixels(padded.data(),4,3,32);
    Check(!emptyPixels.changed && !emptyPixels.bounds,"Plain background must not count as model pixels");
    padded[32+4]=200;padded[64+8+2]=255;
    auto detected=FindWorldModelPixels(padded.data(),4,3,32);
    Check(detected.changed==2 && detected.bounds && detected.bounds->x==1 && detected.bounds->y==1 && detected.bounds->width==2 && detected.bounds->height==2,"Model pixel bounds honor row pitch and RGB");
    auto waiting=PlanWorldModelRender(true,true,false,true,true,false,false);
    Check(waiting.pump && !waiting.publish,"Incomplete models must be pumped before a crop exists");
    auto cancelling=PlanWorldModelRender(true,true,false,false,false,false,false);
    Check(cancelling.pump && !cancelling.publish,"Closing/retargeting keeps pending updates alive without publishing stale images");
    auto foreign=PlanWorldModelRender(true,false,false,true,true,true,true);
    Check(!foreign.pump && !foreign.publish,"Foreign ownership must not be rendered");
    Check(!PlanWorldModelRender(true,true,true,true,true,true,true).pump,"Vanilla menus block the preview pump");
    Check(PlanWorldModelRender(true,true,false,true,true,true,true).publish,"Ready matching model can be published");
    auto crop=ProjectWorldModel(-1,1,-1,1,-100,0,0,20,200,100);
    Check(crop && crop->x==77 && crop->y==27 && crop->width==46 && crop->height==46,"Model projection must center and pad the bound");
    Check(!ProjectWorldModel(-1,1,-1,1,-100,0,0,0,200,100),"Empty geometry rejected");
    Check(!ProjectWorldModel(-1,1,-1,1,-100,0,0,20,0,100),"Zero surface rejected");
    Check(!ProjectWorldModel(-1,1,-1,1,0,0,0,20,200,100),"Zero depth rejected");
    Check(!ProjectWorldModel(-1,1,-1,1,-100,10000,0,20,200,100),"Offscreen bound rejected");
    Check(!ProjectWorldModel(-1,1,-1,1,-100,0,0,std::numeric_limits<float>::infinity(),200,100),"Invalid radius rejected");
    auto edge=ProjectWorldModel(-1,1,-1,1,-100,90,0,40,200,100);
    Check(edge && edge->x==0 && edge->x+edge->width<=200,"Projection is clipped to the source surface");
    ComPtr<ID3D11Device> dev;ComPtr<ID3D11DeviceContext> ctx;
    HR(D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_WARP,nullptr,0,nullptr,0,D3D11_SDK_VERSION,&dev,nullptr,&ctx));
    D3D11_TEXTURE2D_DESC d{};d.Width=64;d.Height=48;d.MipLevels=d.ArraySize=1;d.Format=DXGI_FORMAT_R8G8B8A8_UNORM;d.SampleDesc.Count=1;d.BindFlags=D3D11_BIND_RENDER_TARGET;
    ComPtr<ID3D11Texture2D> target,other;HR(dev->CreateTexture2D(&d,nullptr,&target));HR(dev->CreateTexture2D(&d,nullptr,&other));
    ComPtr<ID3D11RenderTargetView> rtv,otherRtv;HR(dev->CreateRenderTargetView(target.Get(),nullptr,&rtv));HR(dev->CreateRenderTargetView(other.Get(),nullptr,&otherRtv));
    auto* raw=rtv.Get();ctx->OMSetRenderTargets(1,&raw,nullptr);
    D3D11_VIEWPORT original{2,3,50,40,0,1};ctx->RSSetViewports(1,&original);D3D11_RECT rect{2,3,30,40};ctx->RSSetScissorRects(1,&rect);
    constexpr float bg[4]{.2f,.4f,.6f,1};ctx->ClearRenderTargetView(rtv.Get(),bg);
    const auto pixels=Read(dev.Get(),ctx.Get(),target.Get());WorldModelSurface surface;bool called=false;
    WorldModelSurfaceProbe probe;
    Check(surface.Capture(dev.Get(),ctx.Get(),rtv.Get(),{5,6,20,15},[&] {
        called=true;constexpr float model[4]{1,0,0,1};ctx->ClearRenderTargetView(rtv.Get(),model);
        auto* changed=otherRtv.Get();ctx->OMSetRenderTargets(1,&changed,nullptr);
        D3D11_VIEWPORT tinyViewport{0,0,4,4,0,1};ctx->RSSetViewports(1,&tinyViewport);
        D3D11_RECT smallRect{0,0,4,4};ctx->RSSetScissorRects(1,&smallRect);
    },&probe),"Capture succeeds");
    Check(probe.supported && probe.pixels.changed==64*48 && probe.targetChanged,"GPU probe distinguishes actual model pixels and target changes");
    Check(called && pixels==Read(dev.Get(),ctx.Get(),target.Get()),"All game-frame pixels restored after model render");
    ComPtr<ID3D11RenderTargetView> rebound;ctx->OMGetRenderTargets(1,&rebound,nullptr);Check(rebound.Get()==rtv.Get(),"Original output target restored");
    UINT n=1;D3D11_VIEWPORT port{};ctx->RSGetViewports(&n,&port);Check(port.TopLeftX==2 && port.Height==40,"Viewport restored");
    n=1;D3D11_RECT result{};ctx->RSGetScissorRects(&n,&result);Check(result.left==2 && result.bottom==40,"Scissor restored");
    ComPtr<ID3D11Resource> res;static_cast<ID3D11ShaderResourceView*>(surface.View())->GetResource(&res);ComPtr<ID3D11Texture2D> model;HR(res.As(&model));
    auto image=Read(dev.Get(),ctx.Get(),model.Get());Check(image.size()==20*15*4 && image[0]==255 && image[1]==0 && image[3]==255,"Preview receives rendered crop");
    ctx->OMSetRenderTargets(0,nullptr,nullptr);
    Check(surface.Capture(dev.Get(),ctx.Get(),rtv.Get(),{0,0,1,1},[&] {
        ComPtr<ID3D11RenderTargetView> bound;ctx->OMGetRenderTargets(1,&bound,nullptr);
        Check(bound.Get()==rtv.Get(),"Pump explicitly binds the provided target when no output was bound");
    }),"A pending-model update may render before projection is ready");
    rebound.Reset();ctx->OMGetRenderTargets(1,&rebound,nullptr);
    Check(!rebound && pixels==Read(dev.Get(),ctx.Get(),target.Get()),"Unbound output and frame restored after a model-update pump");
    ctx->OMSetRenderTargets(1,&raw,nullptr);
    bool threw=false;try {surface.Capture(dev.Get(),ctx.Get(),rtv.Get(),{5,6,20,15},[]{throw std::runtime_error("draw failed");});}catch(...){threw=true;}
    Check(threw && pixels==Read(dev.Get(),ctx.Get(),target.Get()),"Frame restored even if the render callback throws");
    Check(!surface.Capture(dev.Get(),ctx.Get(),rtv.Get(),{60,0,20,15},[]{}),"Out-of-bounds GPU copy rejected");
    std::cout<<"World model projection and WARP frame isolation passed\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}

