#include "HiddenNodeReconcile.h"
#include <vector>
#include <stdexcept>
struct Node{bool hidden{};unsigned clears{};};
void Require(bool ok){if(!ok)throw std::runtime_error("Hidden node ownership regression");}
int main(){
    Node a{true},b{},foreign{true};std::vector<Node*> owned{&a};
    auto hidden=[](auto* n){return n->hidden;};
    auto set=[](auto* n,bool h){n->hidden=h;if(!h)++n->clears;};
    for(int frame=0;frame<100;++frame){
        Gallery::ReconcileHiddenNodes(owned,std::vector<Node*>{&a,&b,&foreign},hidden,set);
        Require(a.hidden && b.hidden && foreign.hidden && a.clears==0 && b.clears==0 && owned.size()==2);
    }
    // Changed scope/removed geometry releases only our obsolete flags.
    Gallery::ReconcileHiddenNodes(owned,std::vector<Node*>{&b,&foreign},hidden,set);
    Require(!a.hidden && a.clears==1 && b.hidden && foreign.hidden && owned.size()==1);
    Gallery::ReconcileHiddenNodes(owned,std::vector<Node*>{},hidden,set);
    Require(!b.hidden && b.clears==1 && foreign.hidden && foreign.clears==0 && owned.empty());
}
