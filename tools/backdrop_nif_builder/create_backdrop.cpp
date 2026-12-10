// SPDX-License-Identifier: GPL-3.0
// Original geometry; no mesh/texture from Lotus Poser or another mod is used.
#include <NifFile.hpp>
#include <Shaders.hpp>
#include <cmath>
#include <filesystem>
#include <iostream>
using namespace nifly;
std::string backdropTexture="textures\\OutfitGallery\\Backdrop\\Grey.dds";
constexpr float U=128.f/1.8288f;
void Add(NifFile& nif,const std::string& name,const std::vector<Vector3>& v,const std::vector<Vector3>& n,const std::vector<Vector2>& uv,const std::vector<Triangle>& t){
    auto* shape=nif.CreateShapeFromData(name,&v,&t,&uv,&n);if(!shape)throw std::runtime_error("Cannot create shape");
    auto* shader=dynamic_cast<BSLightingShaderProperty*>(nif.GetShader(shape));if(!shader)throw std::runtime_error("Missing shader");
    shader->shaderFlags1=0x80000100; // depth test, receive shadows; no cast shadows or self-illumination
    shader->shaderFlags2=0x11; // depth write + double-sided
    shader->specularStrength=0;shader->glossiness=1;shader->emissiveColor=Vector3(0,0,0);shader->emissiveMultiple=0;shader->softlighting=0;shader->rimlightPower=0;
    std::string diffuse=backdropTexture,normal="textures\\OutfitGallery\\Backdrop\\Flat_n.dds";
    nif.SetTextureSlot(shape,diffuse,0);nif.SetTextureSlot(shape,normal,1);
}
int main(int argc,char** argv){try{
    if(argc<2||argc>3)return 2;if(argc==3)backdropTexture="textures\\OutfitGallery\\Backdrop\\"+std::string(argv[2])+".dds";NiVersion version;version.SetFile(V20_2_0_7);version.SetUser(12);version.SetStream(100);NifFile nif;nif.Create(version);
    nif.GetRootNode()->name.get()="OG_StudioBackdrop";
    std::vector<Vector3> v{{-4*U,-4*U,0},{4*U,-4*U,0},{4*U,1.4f*U,0},{-4*U,1.4f*U,0}};
    std::vector<Vector3> n(4,Vector3(0,0,1));std::vector<Vector2> uv{{0,0},{1,0},{1,1},{0,1}};std::vector<Triangle> t{{0,1,2},{0,2,3}};
    Add(nif,"OG_Backdrop_Floor",v,n,uv,t);v.clear();n.clear();uv.clear();t.clear();
    // Quarter-circle sweep joins the floor to the wall; 16 segments avoid a hard seam.
    for(unsigned i=0;i<=17;++i){
        float y,z,ny,nz;
        if(i<=16){const float a=(-90.f+90.f*i/16.f)*3.14159265358979323846f/180.f;y=1.4f+.6f*std::cos(a);z=.6f+.6f*std::sin(a);ny=-std::cos(a);nz=-std::sin(a);}
        else{y=2;z=4;ny=-1;nz=0;}
        v.push_back(Vector3(-4*U,y*U,z*U));v.push_back(Vector3(4*U,y*U,z*U));n.push_back(Vector3(0,ny,nz));n.push_back(Vector3(0,ny,nz));uv.push_back(Vector2(0,z/4));uv.push_back(Vector2(1,z/4));
        if(i){const auto a=static_cast<std::uint16_t>(2*(i-1));t.push_back(Triangle(a,a+1,a+3));t.push_back(Triangle(a,a+3,a+2));}
    }
    Add(nif,"OG_Backdrop_Wall",v,n,uv,t);const std::filesystem::path output=argv[1];std::filesystem::create_directories(output.parent_path());
    if(nif.Save(output)!=0)throw std::runtime_error("Save failed");NifFile check;if(check.Load(output)!=0||check.GetShapes().size()!=2)throw std::runtime_error("Read-back failed");
    unsigned vertices{};
    for(auto* shape:check.GetShapes()){
        const auto* positions=check.GetVertsForShape(shape);const auto* normals=check.GetNormalsForShape(shape);
        if(!positions||!normals||positions->size()!=normals->size())throw std::runtime_error("Missing vertex data");
        vertices+=static_cast<unsigned>(positions->size());
        for(const auto& p:*positions)if(!std::isfinite(p.x)||!std::isfinite(p.y)||!std::isfinite(p.z))throw std::runtime_error("Non-finite vertex");
        if(shape->IsSkinned())throw std::runtime_error("Unexpected skin");
        std::string texture;check.GetTextureSlot(shape,texture,0);if(texture!=backdropTexture)throw std::runtime_error("Unexpected texture path");
    }
    if(vertices!=40)throw std::runtime_error("Vertex count mismatch");
    std::cout<<"Created original SSE backdrop: 2 shapes, 40 vertices, 36 triangles; no skin, alpha blending, animation or collision.\n";
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
