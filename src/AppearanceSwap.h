#pragma once
namespace Gallery {
// Game-thread orchestration only. Keep owned real-gear flags across a visible
// replacement, then reconcile against the refreshed biped before yielding.
template<class Restore,class Publish,class Refresh,class Reconcile>
void ReplaceVisibleAppearance(bool preserveHidden,Restore restore,Publish publish,Refresh refresh,Reconcile reconcile) {
    if(!preserveHidden)restore();
    publish();
    refresh();
    if(preserveHidden)reconcile();
}
}
