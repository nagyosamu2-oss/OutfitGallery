// SPDX-License-Identifier: GPL-3.0
// Original collision-free plane. Only paths to game-provided textures are used.
#include <NifFile.hpp>
#include <Shaders.hpp>
#include <cmath>
#include <filesystem>
#include <iostream>
using namespace nifly;
int main(int argc,char** argv){try{
 if(argc!=2)return 2;
 constexpr float U=128.f/1.8288f;
 NiVersion version;version.SetFile(V20_2_0_7);version.SetUser(12);version.SetStream(100);
 NifFile nif;nif.Create(version);nif.GetRootNode()->name.get()="OG_StoneFloor";
 // Same frame as the studio floor, extending behind the irregular wall base.
 std::vector<Vector3> verts{{-5*U,-4*U,0},{5*U,-4*U,0},{5*U,2.6f*U,0},{-5*U,2.6f*U,0}};
 std::vector<Vector3> normals(4,Vector3(0,0,1));
 std::vector<Vector2> uv{{0,0},{5,0},{5,3.3f},{0,3.3f}};
 std::vector<Triangle> tris{{0,1,2},{0,2,3}};
 auto* shape=nif.CreateShapeFromData("OG_Backdrop_Floor",&verts,&tris,&uv,&normals);
 if(!shape)throw std::runtime_error("Missing shape");
 nif.CalcTangentsForShape(shape);
 auto* shader=dynamic_cast<BSLightingShaderProperty*>(nif.GetShader(shape));
 if(!shader)throw std::runtime_error("Missing shader");
 shader->shaderFlags1=0x80000100;shader->shaderFlags2=0x11;
 shader->specularStrength=0;shader->glossiness=1;shader->emissiveColor=Vector3(0,0,0);
 shader->emissiveMultiple=0;shader->softlighting=0;shader->rimlightPower=0;
 shader->textureClampMode=3; // wrap U and V for the two-metre cobblestone tile
 std::string diffuse="textures\\architecture\\whiterun\\wrstonefloor01.dds";
 std::string normal="textures\\architecture\\whiterun\\wrstonefloor01_n.dds";
 nif.SetTextureSlot(shape,diffuse,0);nif.SetTextureSlot(shape,normal,1);
 std::filesystem::path out=argv[1];std::filesystem::create_directories(out.parent_path());
 if(nif.Save(out))throw std::runtime_error("Save failed");
 NifFile check;if(check.Load(out)||check.GetShapes().size()!=1)throw std::runtime_error("Read-back failed");
 auto* read=check.GetShapes()[0];auto* v=check.GetVertsForShape(read);
 if(read->IsSkinned()||!v||v->size()!=4)throw std::runtime_error("Invalid geometry");
 for(const auto& p:*v)if(!std::isfinite(p.x)||!std::isfinite(p.y)||p.z!=0)throw std::runtime_error("Invalid floor plane");
 std::string path;check.GetTextureSlot(read,path,0);if(path!=diffuse)throw std::runtime_error("Diffuse mismatch");
 check.GetTextureSlot(read,path,1);if(path!=normal)throw std::runtime_error("Normal mismatch");
 std::cout<<"Original stone floor: 4 vertices, 2 triangles, game texture references, no collision.\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
