#pragma once
#include "WorldModelProjection.h"
#include "WorldModelPixels.h"
#include <d3d11.h>
#include <wrl/client.h>
#include <functional>
#include <array>
namespace Gallery {
struct WorldModelSurfaceProbe {bool supported{},targetChanged{};WorldModelPixels pixels;};
// Render-thread only. Own references; never adopts a swap-chain device.
class WorldModelSurface {
    template<class T>using Ptr=Microsoft::WRL::ComPtr<T>;
    Ptr<ID3D11Texture2D> saved,image;
    Ptr<ID3D11ShaderResourceView> view;
    Ptr<ID3D11Device> owner;
public:
    void Reset(){view.Reset();image.Reset();saved.Reset();owner.Reset();}
    void* View()const{return view.Get();}
    bool Capture(ID3D11Device* device,ID3D11DeviceContext* context,ID3D11RenderTargetView* target,
        ModelCrop crop,const std::function<void()>& draw,WorldModelSurfaceProbe* probe=nullptr) {
        if(!device || !context || !target || !crop.width || !crop.height)return false;
        Ptr<ID3D11Resource> resource;target->GetResource(&resource);
        Ptr<ID3D11Texture2D> frame;if(FAILED(resource.As(&frame)))return false;
        D3D11_TEXTURE2D_DESC desc{};frame->GetDesc(&desc);
        if(desc.SampleDesc.Count!=1 || desc.ArraySize!=1 || crop.x>=desc.Width || crop.y>=desc.Height ||
           crop.width>desc.Width-crop.x || crop.height>desc.Height-crop.y)return false;
        if(owner.Get()!=device){view.Reset();image.Reset();saved.Reset();owner=device;}
        D3D11_TEXTURE2D_DESC sd{};if(saved)saved->GetDesc(&sd);
        if(!saved || sd.Width!=desc.Width || sd.Height!=desc.Height || sd.Format!=desc.Format) {
            saved.Reset();auto d=desc;d.BindFlags=0;d.MiscFlags=0;d.Usage=D3D11_USAGE_DEFAULT;d.CPUAccessFlags=0;
            if(FAILED(device->CreateTexture2D(&d,nullptr,&saved)))return false;
        }
        D3D11_TEXTURE2D_DESC id{};if(image)image->GetDesc(&id);
        if(!image || id.Width!=crop.width || id.Height!=crop.height || id.Format!=desc.Format) {
            view.Reset();image.Reset();auto d=desc;d.Width=crop.width;d.Height=crop.height;d.MipLevels=1;
            d.BindFlags=D3D11_BIND_SHADER_RESOURCE;d.MiscFlags=0;d.Usage=D3D11_USAGE_DEFAULT;d.CPUAccessFlags=0;
            if(FAILED(device->CreateTexture2D(&d,nullptr,&image)) || FAILED(device->CreateShaderResourceView(image.Get(),nullptr,&view)))return false;
        }
        struct Restore {
            ID3D11DeviceContext* ctx;ID3D11Texture2D* destination;ID3D11Texture2D* saved;
            std::array<Ptr<ID3D11RenderTargetView>,D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT> targets;
            Ptr<ID3D11DepthStencilView> depth;
            D3D11_VIEWPORT ports[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE]{};
            D3D11_RECT rects[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE]{};
            UINT portCount=D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
            UINT rectCount=D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
            Restore(ID3D11DeviceContext* c,ID3D11Texture2D* d,ID3D11Texture2D* s):ctx(c),destination(d),saved(s) {
                ID3D11RenderTargetView* raw[D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT]{};
                ctx->OMGetRenderTargets(D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT,raw,&depth);
                for(unsigned n=0;n<targets.size();++n)targets[n].Attach(raw[n]);
                ctx->RSGetViewports(&portCount,ports);ctx->RSGetScissorRects(&rectCount,rects);
                ctx->CopyResource(saved,destination);
            }
            ~Restore(){
                ID3D11RenderTargetView* raw[D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT]{};
                for(unsigned n=0;n<targets.size();++n)raw[n]=targets[n].Get();
                ctx->OMSetRenderTargets(D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT,raw,depth.Get());
                ctx->CopyResource(destination,saved);ctx->RSSetViewports(portCount,ports);ctx->RSSetScissorRects(rectCount,rects);
            }
        } restore(context,frame.Get(),saved.Get());
        constexpr float background[4]{.025f,.025f,.025f,1.f};
        auto* captureTarget=target;context->OMSetRenderTargets(1,&captureTarget,restore.depth.Get());
        context->ClearRenderTargetView(target,background);
        draw();
        if(probe) {
            *probe={};Ptr<ID3D11RenderTargetView> bound;context->OMGetRenderTargets(1,&bound,nullptr);
            probe->targetChanged=bound.Get()!=target;
            if(desc.Format==DXGI_FORMAT_R8G8B8A8_UNORM || desc.Format==DXGI_FORMAT_B8G8R8A8_UNORM) {
                auto d=desc;d.BindFlags=0;d.MiscFlags=0;d.Usage=D3D11_USAGE_STAGING;d.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
                Ptr<ID3D11Texture2D> staging;
                if(SUCCEEDED(device->CreateTexture2D(&d,nullptr,&staging))) {
                    context->CopyResource(staging.Get(),frame.Get());D3D11_MAPPED_SUBRESOURCE mapped{};
                    if(SUCCEEDED(context->Map(staging.Get(),0,D3D11_MAP_READ,0,&mapped))) {
                        probe->supported=true;
                        probe->pixels=FindWorldModelPixels(static_cast<unsigned char*>(mapped.pData),desc.Width,desc.Height,mapped.RowPitch);
                        context->Unmap(staging.Get(),0);
                    }
                }
            }
        }
        D3D11_BOX box{crop.x,crop.y,0,crop.x+crop.width,crop.y+crop.height,1};
        context->CopySubresourceRegion(image.Get(),0,0,0,0,frame.Get(),0,&box);
        return true;
    }
};
}
