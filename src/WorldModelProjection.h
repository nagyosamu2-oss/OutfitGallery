#pragma once
#include <algorithm>
#include <cmath>
#include <optional>
namespace Gallery {
struct ModelCrop {unsigned x{},y{},width{},height{};};
// Projection uses the inventory scene's frustum and bound, not screen offsets.
inline std::optional<ModelCrop> ProjectWorldModel(float left,float right,float bottom,float top,
    float depth,float x,float z,float radius,unsigned width,unsigned height) {
    if(!width || !height)return {};
    const float rx=(left-right)*depth/width, ry=(bottom-top)*depth/height;
    if(!width || !height || !std::isfinite(rx) || !std::isfinite(ry) ||
       std::abs(rx)<1e-6f || std::abs(ry)<1e-6f || !std::isfinite(radius) || radius<=0)return {};
    const float cx=-(x-left*depth)/rx, cy=-(z-bottom*depth)/ry;
    const float size=std::max(2.f*radius/std::abs(rx),2.f*radius/std::abs(ry))*1.15f;
    if(!std::isfinite(cx) || !std::isfinite(cy) || !std::isfinite(size))return {};
    const float x0=std::clamp(cx-size*.5f,0.f,float(width)), y0=std::clamp(cy-size*.5f,0.f,float(height));
    const float x1=std::clamp(cx+size*.5f,0.f,float(width)), y1=std::clamp(cy+size*.5f,0.f,float(height));
    if(x1-x0<4 || y1-y0<4)return {};
    return ModelCrop{unsigned(x0),unsigned(y0),unsigned(x1)-unsigned(x0),unsigned(y1)-unsigned(y0)};
}
}
