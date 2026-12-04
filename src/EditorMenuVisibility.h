#pragma once
namespace Gallery {
// Game-thread ownership of the temporary interface flag. HUD snapshot callbacks
// remain with the host so an existing gallery HUD snapshot can be shared.
class EditorMenuVisibility {
    bool acquired{};
public:
    bool Active()const{return acquired;}
    template<class Read,class Write,class HideHud,class RestoreHud>
    bool Update(bool needed,Read read,Write write,HideHud hideHud,RestoreHud restoreHud) {
        if(!needed) {
            if(acquired) {
                if(read())write(false);
                restoreHud();acquired=false;
            }
            return read();
        }
        if(acquired || read())return read();
        // Do not expose the normal HUD if it cannot be hidden separately.
        if(!hideHud())return false;
        acquired=true;write(true);return true;
    }
};
}
