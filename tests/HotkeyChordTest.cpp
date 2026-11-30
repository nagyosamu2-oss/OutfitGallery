#include "HotkeyChord.h"
#include "SubkeyChord.h"
#include "HoldButton.h"
#include <stdexcept>
#include <iostream>
using namespace Gallery::HotkeyChord;
int main(){try{
 for(unsigned expected=0;expected<8;++expected) for(unsigned held=0;held<8;++held)
    if(Matches(expected,held)!=(expected==held)) throw std::runtime_error("chord exact match");
 for(unsigned mode=1;mode<=8;++mode) for(unsigned mods=0;mods<8;++mods) {
    auto value=Pack(mode,33,mods);
    if(Mode(value)!=mode || Modifiers(value)!=mods || (value&0xFFFF)!=33) throw std::runtime_error("binding roundtrip");
 }
 if(ModifierForKey(0x1D)!=Ctrl || ModifierForKey(0x9D)!=Ctrl || ModifierForKey(0x2A)!=Shift || ModifierForKey(0x36)!=Shift || ModifierForKey(0x38)!=Alt || ModifierForKey(0xB8)!=Alt || ModifierForKey(33)!=0 || Matches(8,8)) throw std::runtime_error("modifier identification");
 {
    using Gallery::SubkeyState;
    const auto require=[](bool ok){if(!ok)throw std::runtime_error("subkey regression");};
    SubkeyState state;HoldButton menu;
    state.Observe(false,8192,true,true);require(!menu.Update(true,true,0,.8f));
    state.Observe(false,16384,true,true);require(state.MatchPad(16384,8192));
    state.Use(false,16384,8192);menu={};
    require(!state.MatchPad(8192,0));require(state.MatchPad(16384,8192));
    require(!menu.Update(false,true,1.f,.8f)); // B cannot fire after B+X
    state.Finish(false,16384,false);require(!state.MatchPad(8192,0)); // remains suppressed after X released
    state.Observe(false,32768,true,true);require(state.MatchPad(32768,8192)); // same B prefix serves another action
    state.Observe(false,8192,false,false);state.Finish(false,8192,false);
    require(!state.MatchPad(16384,8192));state.Observe(false,8192,true,true);
    require(state.MatchPad(8192,0));require(!menu.Update(true,true,0,.8f));require(menu.Update(false,true,.8f,.8f));
    state={};state.Observe(true,33,true,true,0);require(!state.KeyPress(33,0,true,true,true));
    state.Observe(true,33,false,false);require(state.KeyPress(33,0,false,false,true));state.Finish(true,33,false);
    require(!state.KeyPress(33,0,false,false,true));
    state.Observe(true,33,true,true);state.Observe(true,34,true,true);require(state.KeyPress(34,33,true,true,false));
    state.Use(true,34,33);state.Observe(true,33,false,false);require(!state.KeyPress(33,0,false,false,true));
    state.Finish(true,33,false);require(state.KeyPress(35,0,true,true,false)); // ordinary keys remain immediate
    require(!state.KeyPress(34,33,true,true,false));
    require(Gallery::SubkeyPadBit(9)!=Gallery::SubkeyPadBit(1) && Gallery::SubkeyPadBit(10)!=Gallery::SubkeyPadBit(2));
    require(SameBinding(33,0,29,33,Ctrl,0));require(!SameBinding(33,0,34,33,0,0));
    require(!SameBinding(0,0,0,0,0,0));
    require(Gallery::SinglePadShortcut(16,16,0));
    require(!Gallery::SinglePadShortcut(16,16,8192)); // modified Start does not own plain Start
    require(!Gallery::SinglePadShortcut(32,32,8192));
    require(!Gallery::SinglePadShortcut(128,128,8192));
    require(!Gallery::SinglePadShortcut(0,0,0));
 }
 std::cout<<"PASS modifier combinations, registration encoding and left/right keys";return 0;
}catch(const std::exception& e){std::cerr<<e.what();return 1;}}
