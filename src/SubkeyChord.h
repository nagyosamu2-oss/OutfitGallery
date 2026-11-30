#pragma once
#include <array>
#include <cstdint>
namespace Gallery {
constexpr unsigned SubkeyPadBit(unsigned code){return code==9?0x10000u:code==10?0x20000u:code;}
constexpr bool SinglePadShortcut(unsigned code,unsigned primary,unsigned sub){return code && code==primary && !sub;}
struct SubkeyState {
    std::array<bool,256> keys{},pending{},blockedKeys{};
    std::array<unsigned,256> mods{};
    unsigned pads{},blockedPads{},navPending{};
    bool backPending{};
    void Observe(bool keyboard,unsigned code,bool down,bool pressed,unsigned modifiers=0) {
        if(keyboard && code<256){keys[code]=pressed;if(down){pending[code]=true;mods[code]=modifiers;}}
        if(!keyboard){const auto bit=SubkeyPadBit(code);if(pressed)pads|=bit;else pads&=~bit;}
    }
    bool Held(bool keyboard,unsigned sub)const{return !sub || (keyboard?(sub<256 && keys[sub]):(pads&SubkeyPadBit(sub))!=0);}
    bool Blocked(bool keyboard,unsigned code)const{return keyboard?(code<256 && blockedKeys[code]):(blockedPads&SubkeyPadBit(code))!=0;}
    void Use(bool keyboard,unsigned primary,unsigned sub){
        if(keyboard){if(primary<256)blockedKeys[primary]=true;if(sub<256)blockedKeys[sub]=true;}
        else blockedPads|=SubkeyPadBit(primary)|SubkeyPadBit(sub);
    }
    bool MatchPad(unsigned code,unsigned sub)const{return Held(false,sub) && (sub || !Blocked(false,code));}
    bool KeyPress(unsigned code,unsigned sub,bool down,bool pressed,bool shared)const {
        if(sub)return down && Held(true,sub);
        return !Blocked(true,code) && (shared?(!pressed && code<256 && pending[code]):down);
    }
    void Finish(bool keyboard,unsigned code,bool pressed){
        if(pressed)return;
        if(keyboard && code<256){pending[code]=false;blockedKeys[code]=false;}
        else if(!keyboard){blockedPads&=~SubkeyPadBit(code);navPending&=~SubkeyPadBit(code);}
    }
};
}
