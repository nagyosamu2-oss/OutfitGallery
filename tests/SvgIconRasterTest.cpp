#include "SvgIconRaster.h"
#include "LauncherSpellIcon.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
using namespace Gallery;
void check(bool b,const char* message){if(!b)throw std::runtime_error(message);}
SvgIconBitmap render(const std::string& text){return RasterizeSvgIcon(std::span<const char>(text.data(),text.size()));}
int main(int argc,char** argv){try {
    using I=LauncherSpellIcon;
    unsigned probes=0;
    check(PNGIIStandardIconPath(I::None,[&](const auto&){++probes;return true;}).empty() && probes==0,"no icon does not probe disk");
    check(PNGIIStandardIconPath(I::Fire,[](const auto&){return true;})=="Data/Interface/PNGIconInjector/base/magic_fire.svg","installed SVG preferred");
    check(PNGIIStandardIconPath(I::Fire,[](const std::string& p){return p.ends_with(".png");})=="Data/Interface/PNGIconInjector/base/magic_fire.png","older PNG pack supported");
    check(PNGIIStandardIconPath(I::Fire,[](const auto&){return false;}).empty(),"uninstalled optional pack has no fallback to old local SkyUI exports");
    const auto rect=render(R"(<svg width="100" height="50" viewBox="0 0 100 50"><path d="M0 0H100V50H0Z" fill="#ffffff"/></svg>)");
    check(rect.size==128 && rect.rgba.size()==128*128*4,"fixed bounded square RGBA output");
    auto alpha=[&](unsigned x,unsigned y){return rect.rgba[(y*128+x)*4+3];};
    check(alpha(64,64)==255 && alpha(64,15)==0 && alpha(64,112)==0 && alpha(0,64)==0,"non-square SVG fits centered with transparent margins");
    check(alpha(2,64)>200 && alpha(125,64)>200,"wide icon keeps aspect without stretching");
    const auto percent=render(R"SVG(<svg width="100%" height="100%" viewBox="0 0 100 50"><g transform="translate(10 0)"><rect width="80" height="50" fill="white"/></g></svg>)SVG");
    check(percent.rgba[(64*128+64)*4+3]>0,"percent size and nested transforms supported");
    for(const auto& bad:{std::string{},std::string("not SVG"),std::string("<svg/>"),std::string("<svg width='999999' height='2'><rect width='2' height='2'/></svg>"),std::string(1024*1024+1,'x'),std::string("<svg>\0</svg>",12)}) {
        bool rejected=false;try{render(bad);}catch(const std::exception&){rejected=true;}check(rejected,"bad or oversized SVG fails without changing equipment or crashing");
    }
    if(argc>=2) {
        const auto source=std::filesystem::u8path(argv[1]);
        const auto output=argc>=3?std::filesystem::u8path(argv[2]):std::filesystem::path{};
        if(!output.empty())std::filesystem::create_directories(output);
        for(unsigned n=1;n<=10;++n) {
            auto name=std::string(LauncherSpellIconFile(static_cast<I>(n)));name.replace(name.size()-4,4,".svg");
            std::ifstream in(source/name,std::ios::binary);check(bool(in),"installed standard SVG exists");
            const std::string bytes((std::istreambuf_iterator<char>(in)),{});const auto bitmap=render(bytes);
            unsigned visible=0;for(std::size_t i=3;i<bitmap.rgba.size();i+=4)if(bitmap.rgba[i])++visible;
            check(visible>80 && visible<128*128-100,"installed SVG renders visible icon with transparent background");
            if(!output.empty()) {auto target=output/name;target.replace_extension(".rgba");std::ofstream out(target,std::ios::binary);out.write(reinterpret_cast<const char*>(bitmap.rgba.data()),bitmap.rgba.size());}
            std::cout<<name<<" visible="<<visible<<'\n';
        }
    }
    std::cout<<"PASS: optional pack resolution, SVG fitting, bounds and transparency\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
