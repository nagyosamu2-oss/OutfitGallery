#define _CRT_SECURE_NO_WARNINGS
#define NANOSVG_IMPLEMENTATION
#define NANOSVGRAST_IMPLEMENTATION
#include "nanosvg/nanosvg.h"
#include "nanosvg/nanosvgrast.h"
#include "SvgIconRaster.h"
#include <algorithm>
#include <cmath>
#include <memory>
#include <stdexcept>
#include <string>
namespace Gallery {
SvgIconBitmap RasterizeSvgIcon(std::span<const char> bytes,unsigned size) {
    if(bytes.empty() || bytes.size()>1024*1024 || size<16 || size>256 ||
       std::find(bytes.begin(),bytes.end(),'\0')!=bytes.end())throw std::runtime_error("Invalid SVG icon input");
    std::string text(bytes.begin(),bytes.end());
    // NanoSVG parses paths/paint only; it never executes scripts or resolves
    // external assets. The source is a user-installed standard icon file.
    std::unique_ptr<NSVGimage,decltype(&nsvgDelete)> image(nsvgParse(text.data(),"px",96),nsvgDelete);
    if(!image || !image->shapes || !std::isfinite(image->width) || !std::isfinite(image->height) ||
       image->width<=0 || image->height<=0 || image->width>100000 || image->height>100000)
        throw std::runtime_error("SVG icon has no usable dimensions or shapes");
    unsigned shapes=0,paths=0,points=0;
    for(auto* shape=image->shapes;shape;shape=shape->next) {
        if(++shapes>4096)throw std::runtime_error("SVG icon is too complex");
        for(auto* path=shape->paths;path;path=path->next) {
            if(++paths>8192 || path->npts<0 || path->npts>100000 || (points+=path->npts)>200000)
                throw std::runtime_error("SVG icon is too complex");
            for(int i=0;i<path->npts*2;++i)if(!std::isfinite(path->pts[i]) || std::abs(path->pts[i])>1000000)
                throw std::runtime_error("Invalid SVG icon coordinates");
        }
    }
    std::unique_ptr<NSVGrasterizer,decltype(&nsvgDeleteRasterizer)> raster(nsvgCreateRasterizer(),nsvgDeleteRasterizer);
    if(!raster)throw std::runtime_error("SVG rasterizer unavailable");
    SvgIconBitmap result{size,std::vector<std::uint8_t>(size*size*4,0)};
    const float extent=float(size)-4.f;
    const float scale=extent/std::max(image->width,image->height);
    const float x=(size-image->width*scale)*.5f,y=(size-image->height*scale)*.5f;
    nsvgRasterize(raster.get(),image.get(),x,y,scale,result.rgba.data(),size,size,size*4);
    return result;
}
}
