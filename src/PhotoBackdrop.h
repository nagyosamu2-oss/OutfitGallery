// SPDX-License-Identifier: GPL-3.0
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <mutex>
#include <optional>
namespace RE {class Actor;}
namespace Gallery::PhotoBackdrop {
inline constexpr float UnitsPerMetre=128.f/1.8288f;
struct Vector {float x{},y{},z{};};
enum class Colour : std::uint8_t {Grey,Black,Pink,White,StoneWall,Custom};
inline constexpr const char* StoneFloorModelPath="OutfitGallery\\StudioStoneFloor.nif";
inline constexpr const char* ModelPath(Colour colour) {
    switch(colour){
    case Colour::Custom:return "OutfitGallery\\StudioBackdropCustom.nif";
    case Colour::StoneWall:return "Architecture\\Whiterun\\WRCityWalls\\WRWallStrRubbled02Free.nif";
    case Colour::Black:return "OutfitGallery\\StudioBackdropBlack.nif";
    case Colour::White:return "OutfitGallery\\StudioBackdropWhite.nif";
    case Colour::Pink:return "OutfitGallery\\StudioBackdropPink.nif";
    default:return "OutfitGallery\\StudioBackdrop.nif";
    }
}
inline constexpr float MaxLightStrength=6.f;
enum class LightColour : std::uint8_t {White,Warm,Blue,Custom};
struct LightSettings {
    bool enabled{};
    float strength{.6f},range{1.2f},horizontal{},height{1.2f};
    LightColour colour{LightColour::White};
    std::array<float,3> customTint{1.f,1.f,1.f};
    bool operator==(const LightSettings&) const=default;
};
inline void ResetLight(LightSettings& light){const bool enabled=light.enabled;light={};light.enabled=enabled;}
inline void ApplyLightPreset(LightSettings& light,unsigned index){
    if(index==1){light.strength=2.3f;light.range=2.7f;light.horizontal=0;light.height=.5f;}
    if(index==2){light.strength=2.4f;light.range=1.8f;light.horizontal=0;light.height=1.2f;}
}
inline bool MatchesLightPreset(const LightSettings& light,unsigned index){
    if(index<1||index>2)return false;
    auto expected=light;ApplyLightPreset(expected,index);
    return std::abs(light.strength-expected.strength)<.005f&&std::abs(light.range-expected.range)<.005f&&
        std::abs(light.horizontal-expected.horizontal)<.005f&&std::abs(light.height-expected.height)<.005f;
}
struct Settings {
    Colour colour{Colour::Grey};
    bool enabled{},floor{true};
    float size{1.f},depth{1.5f},horizontal{},height{.01f};
    std::array<float,3> customColour{.8f,.8f,.8f};
    LightSettings light;
    bool operator==(const Settings&) const=default;
};
enum class Status {Off,Updated,TargetUnavailable,SceneChanged,ModelUnavailable,LightUnavailable};
struct Placement {Vector position,right,away;float scale;};
// Vanilla wall coordinates: long axis Y, front +X, bottom Z=-457.683.
// Keep the same canonical backdrop frame (wall front Y=2m, floor Z=0).
// 0.4 native scale yields roughly 9.8m width and 6m height at UI size 1.
inline constexpr float StoneScale=.4f;
inline constexpr Vector StoneOffset{.0835f*StoneScale,2.f*UnitsPerMetre+54.2013f*StoneScale,457.683f*StoneScale};
using Matrix=std::array<std::array<float,3>,3>;
inline std::optional<Matrix> Inverse(const Matrix& m) {
    for(const auto& row:m)for(auto v:row)if(!std::isfinite(v))return {};
    const double a=m[0][0],b=m[0][1],c=m[0][2],d=m[1][0],e=m[1][1],f=m[1][2],g=m[2][0],h=m[2][1],i=m[2][2];
    const double determinant=a*(e*i-f*h)-b*(d*i-f*g)+c*(d*h-e*g);
    if(!std::isfinite(determinant)||std::abs(determinant)<1e-8)return {};
    Matrix result{{{{float((e*i-f*h)/determinant),float((c*h-b*i)/determinant),float((b*f-c*e)/determinant)}},
        {{float((f*g-d*i)/determinant),float((a*i-c*g)/determinant),float((c*d-a*f)/determinant)}},
        {{float((d*h-e*g)/determinant),float((b*g-a*h)/determinant),float((a*e-b*d)/determinant)}}}};
    for(const auto& row:result)for(auto v:row)if(!std::isfinite(v))return {};
    return result;
}
inline bool Finite(Vector p){return std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z);}
inline float Bounded(float v,float lo,float hi,float fallback){return std::isfinite(v)?std::clamp(v,lo,hi):fallback;}
inline std::array<float,3> LightTint(const LightSettings& light){
    switch(light.colour){
    case LightColour::Warm:return {1.f,.72f,.45f};
    case LightColour::Blue:return {.4f,.65f,1.f};
    case LightColour::Custom:return {Bounded(light.customTint[0],0,1,1),Bounded(light.customTint[1],0,1,1),Bounded(light.customTint[2],0,1,1)};
    default:return {1.f,1.f,1.f};
    }
}
inline void SelectLightColour(LightSettings& light,LightColour colour){
    if(colour==LightColour::Custom&&light.colour!=LightColour::Custom)light.customTint=LightTint(light);
    light.colour=colour;
}
inline bool NeedsUpdate(const Settings& settings){return settings.enabled||settings.light.enabled;}
// One immutable RGB666 atlas, one mip, sampled at a texel centre with zero UV
// scale. 64^3 colours without file writes, GPU resource mutation or emissive tint.
// Maximum quantisation error is 1/126 per channel (about 2 of 255).
struct ColourSample {float u,v;};
inline ColourSample CustomSample(const std::array<float,3>& rgb) {
    const auto channel=[](float value){return static_cast<unsigned>(std::lround(Bounded(value,0.f,1.f,.8f)*63.f));};
    const unsigned index=(channel(rgb[0])<<12)|(channel(rgb[1])<<6)|channel(rgb[2]);
    return {(float(index%512)+.5f)/512.f,(float(index/512)+.5f)/512.f};
}
inline void ResetPlacement(Settings& settings) {
    const auto previous=settings;
    settings={};settings.enabled=previous.enabled;settings.colour=previous.colour;
    settings.customColour=previous.customColour;
    settings.light=previous.light;
}
inline std::optional<Placement> Plan(Vector subject,Vector camera,Settings s) {
    if(!Finite(subject)||!Finite(camera))return {};
    const float dx=subject.x-camera.x,dy=subject.y-camera.y,length=std::hypot(dx,dy);
    if(!std::isfinite(length)||length<1.f)return {};
    Placement p;p.away={dx/length,dy/length,0};p.right={p.away.y,-p.away.x,0};
    p.scale=Bounded(s.size,.5f,2.f,1.f);
    const float back=(Bounded(s.depth,.5f,4.f,1.5f)-2.f*p.scale)*UnitsPerMetre;
    const float side=Bounded(s.horizontal,-2.f,2.f,0.f)*UnitsPerMetre;
    p.position={subject.x+p.away.x*back+p.right.x*side,subject.y+p.away.y*back+p.right.y*side,
        subject.z+Bounded(s.height,-1.f,1.f,.01f)*UnitsPerMetre};
    return Finite(p.position)?std::optional{p}:std::nullopt;
}
struct LightPlacement {Vector position;float range,strength;};
inline LightPlacement PlanLight(const Placement& backdrop,const LightSettings& light){
    // Work in the backdrop frame: 0.30m towards the camera from the wall face.
    // Offsets/radius are metres, independent of model size and actor scale.
    const float back=2.f*backdrop.scale*UnitsPerMetre-.30f*UnitsPerMetre;
    const float side=Bounded(light.horizontal,-2.f,2.f,0.f)*UnitsPerMetre;
    return {{backdrop.position.x+backdrop.away.x*back+backdrop.right.x*side,
             backdrop.position.y+backdrop.away.y*back+backdrop.right.y*side,
             backdrop.position.z+Bounded(light.height,0.f,3.f,1.2f)*UnitsPerMetre},
            Bounded(light.range,.45f,3.f,1.2f),Bounded(light.strength,0.f,MaxLightStrength,.6f)};
}
// UI publishes values only. No engine objects leave the game-thread owner.
class Session {
public:
    struct Snapshot {Settings settings;std::uint64_t revision{},applied{};Status status{Status::Off};};
    Snapshot Read() const {std::scoped_lock lock(mutex);return state;}
    void Begin(){std::scoped_lock lock(mutex);accepting=true;state.settings.enabled=false;state.settings.light.enabled=false;++state.revision;}
    bool Publish(std::uint64_t revision,Settings settings){std::scoped_lock lock(mutex);if(!accepting||revision!=state.revision)return false;state.settings=settings;state.status=Status::Off;++state.revision;return true;}
    void Reset(){std::scoped_lock lock(mutex);accepting=false;state.settings.enabled=false;state.settings.light.enabled=false;state.status=Status::Off;++state.revision;}
    template<class Update>void Apply(Update update){std::scoped_lock lock(mutex);const auto result=update(state.settings);if(result!=Status::Off||state.status==Status::Updated)state.status=result;if(result!=Status::Off&&result!=Status::Updated){state.settings.enabled=false;state.settings.light.enabled=false;++state.revision;}state.applied=state.revision;}
private:
    mutable std::mutex mutex;bool accepting{};Snapshot state;
};
Status Update(RE::Actor*,const Settings&);
void Stop(); // Game thread only. Detaches this module's clone, never a cached model.
}
