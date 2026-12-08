#pragma once
#include "WorldModelThumbnailTypes.h"
#include <d3d11.h>
#include <wrl/client.h>
namespace Gallery {
// Copy an already-rendered crop on the render thread. No CPU readback or pipeline-state changes.
inline bool CopyModelThumbnail(ID3D11ShaderResourceView* source,std::size_t limit,ModelThumbnailImage& out) {
    using Microsoft::WRL::ComPtr;
    if(!source)return false;
    ComPtr<ID3D11Resource> resource;source->GetResource(&resource);
    ComPtr<ID3D11Texture2D> image;if(FAILED(resource.As(&image)))return false;
    D3D11_TEXTURE2D_DESC desc{};image->GetDesc(&desc);
    if(!desc.Width || !desc.Height || desc.SampleDesc.Count!=1 || desc.ArraySize!=1 || desc.MipLevels!=1)return false;
    std::size_t bpp=16;
    switch(desc.Format) {
    case DXGI_FORMAT_R8G8B8A8_UNORM:case DXGI_FORMAT_R8G8B8A8_UNORM_SRGB:case DXGI_FORMAT_R8G8B8A8_TYPELESS:
    case DXGI_FORMAT_B8G8R8A8_UNORM:case DXGI_FORMAT_B8G8R8A8_UNORM_SRGB:case DXGI_FORMAT_B8G8R8A8_TYPELESS:
    case DXGI_FORMAT_R10G10B10A2_UNORM:case DXGI_FORMAT_R10G10B10A2_TYPELESS:bpp=4;break;
    case DXGI_FORMAT_R16G16B16A16_FLOAT:case DXGI_FORMAT_R16G16B16A16_UNORM:case DXGI_FORMAT_R16G16B16A16_TYPELESS:bpp=8;break;
    default:break; // conservative for unfamiliar render formats
    }
    const auto bytes=std::size_t(desc.Width)*desc.Height*bpp;if(bytes>limit)return false;
    ComPtr<ID3D11Device> device;image->GetDevice(&device);
    ComPtr<ID3D11DeviceContext> context;device->GetImmediateContext(&context);
    desc.BindFlags=D3D11_BIND_SHADER_RESOURCE;desc.Usage=D3D11_USAGE_DEFAULT;desc.CPUAccessFlags=0;desc.MiscFlags=0;
    ComPtr<ID3D11Texture2D> copy;if(FAILED(device->CreateTexture2D(&desc,nullptr,&copy)))return false;
    context->CopyResource(copy.Get(),image.Get());
    D3D11_SHADER_RESOURCE_VIEW_DESC viewDesc{};source->GetDesc(&viewDesc);
    viewDesc.ViewDimension=D3D11_SRV_DIMENSION_TEXTURE2D;viewDesc.Texture2D.MostDetailedMip=0;viewDesc.Texture2D.MipLevels=1;
    ComPtr<ID3D11ShaderResourceView> view;if(FAILED(device->CreateShaderResourceView(copy.Get(),&viewDesc,&view)))return false;
    out={std::shared_ptr<void>(view.Detach(),[](void* p){static_cast<ID3D11ShaderResourceView*>(p)->Release();}),desc.Width,desc.Height,bytes};
    return true;
}
}
