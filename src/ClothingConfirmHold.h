#pragma once
#include <cstdint>
#include <cstddef>
namespace Gallery {
enum class ClothingConfirmAction {None,Tap,Lock};
struct ClothingConfirmHold {
    static constexpr std::uint64_t DurationMs=600;
    bool active{},fired{};std::size_t row{};std::uint64_t started{};
    void Reset(){*this={};}
    ClothingConfirmAction Update(bool allowed,bool pressed,bool held,std::size_t target,std::uint64_t now) {
        if(!allowed || (active && target!=row)){Reset();return ClothingConfirmAction::None;}
        if(pressed && !active) {
            if(!held)return ClothingConfirmAction::Tap;
            active=true;row=target;started=now;fired=false;
        }
        if(!active)return ClothingConfirmAction::None;
        if(!held){const bool tap=!fired;Reset();return tap?ClothingConfirmAction::Tap:ClothingConfirmAction::None;}
        if(!fired && now>=started && now-started>=DurationMs){fired=true;return ClothingConfirmAction::Lock;}
        return ClothingConfirmAction::None;
    }
};
}
