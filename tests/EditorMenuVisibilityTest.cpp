#include "EditorMenuVisibility.h"
#include <stdexcept>
#include <iostream>
void Check(bool v,const char* text){if(!v)throw std::runtime_error(text);}
struct Host {
    bool menus{},hud{true},canHide{true},previousHud{};unsigned writes{},hides{},restores{};
    Gallery::EditorMenuVisibility scope;
    bool Update(bool wanted) {return scope.Update(wanted,[&]{return menus;},[&](bool v){menus=v;++writes;},[&]{++hides;if(!canHide)return false;previousHud=hud;hud=false;return true;},[&]{hud=previousHud;++restores;});}
};
int main(){try {
    Host off;Check(off.Update(true) && off.menus && !off.hud,"Editor borrows native interface rendering while hiding HUD");
    off.Update(true);Check(off.writes==1 && off.hides==1,"Repeated ticks do not replace the original snapshot");
    off.Update(false);Check(!off.menus && off.hud && off.restores==1 && !off.scope.Active(),"Leaving editor restores original hidden-menu mode and HUD");
    off.Update(false);Check(off.writes==2 && off.restores==1,"Close/reset is idempotent");
    off.Update(true);off.Update(false);Check(!off.menus && off.hud && off.restores==2,"Opening another editing session acquires a fresh snapshot");
    Host on;on.menus=true;on.hud=false;on.Update(true);on.Update(false);
    Check(on.menus && !on.hud && !on.writes && !on.hides && !on.restores,"Existing compatibility mode keeps ownership of its own HUD state");
    Host missing;missing.canHide=false;Check(!missing.Update(true) && !missing.menus && missing.hud && !missing.scope.Active(),"Failed HUD capture must not expose menus or claim restoration");
    missing.Update(false);Check(!missing.restores && !missing.writes,"Failure leaves no restore obligation");
    Host hiddenHud;hiddenHud.hud=false;hiddenHud.Update(true);hiddenHud.Update(false);Check(!hiddenHud.hud && !hiddenHud.menus,"Originally hidden HUD remains hidden");
    Host external;external.Update(true);external.menus=false;external.Update(false);Check(external.writes==1 && external.restores==1,"An already hidden interface needs no second write during restoration");
    std::cout<<"Scoped editor menu visibility and HUD ownership passed\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
