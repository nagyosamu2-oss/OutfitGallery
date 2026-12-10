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
enum class Colour : std::uint8_t {Grey,Black,Pink,White};
inline constexpr const char* ModelPath(Colour colour) {
    switch(colour){
    case Colour::Black:return "OutfitGallery\\StudioBackdropBlack.nif";
    case Colour::White:return "OutfitGallery\\StudioBackdropWhite.nif";
    case Colour::Pink:return "OutfitGallery\\StudioBackdropPink.nif";
    default:return "OutfitGallery\\StudioBackdrop.nif";
    }
}
struct Settings {
    Colour colour{Colour::Grey};
    bool enabled{},floor{true};
    float size{1.f},depth{1.5f},horizontal{},height{.01f};
    bool operator==(const Settings&) const=default;
};
enum class Status {Off,Updated,TargetUnavailable,SceneChanged,ModelUnavailable};
struct Placement {Vector position,right,away;float scale;};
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
// UI publishes values only. No engine objects leave the game-thread owner.
class Session {
public:
    struct Snapshot {Settings settings;std::uint64_t revision{},applied{};Status status{Status::Off};};
    Snapshot Read() const {std::scoped_lock lock(mutex);return state;}
    void Begin(){std::scoped_lock lock(mutex);accepting=true;state.settings.enabled=false;++state.revision;}
    bool Publish(std::uint64_t revision,Settings settings){std::scoped_lock lock(mutex);if(!accepting||revision!=state.revision)return false;state.settings=settings;state.status=Status::Off;++state.revision;return true;}
    void Reset(){std::scoped_lock lock(mutex);accepting=false;state.settings.enabled=false;state.status=Status::Off;++state.revision;}
    template<class Update>void Apply(Update update){std::scoped_lock lock(mutex);const auto result=update(state.settings);if(result!=Status::Off||state.status==Status::Updated)state.status=result;if(result!=Status::Off&&result!=Status::Updated){state.settings.enabled=false;++state.revision;}state.applied=state.revision;}
private:
    mutable std::mutex mutex;bool accepting{};Snapshot state;
};
Status Update(RE::Actor*,const Settings&);
void Stop(); // Game thread only. Detaches this module's clone, never a cached model.
}
