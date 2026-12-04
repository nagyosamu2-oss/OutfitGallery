#include "AppearanceSwap.h"
#include <stdexcept>
#include <vector>
#include <string>
void Require(bool value){if(!value)throw std::runtime_error("Appearance swap sequence regression");}
int main(){
    // Engine rebuild observers must never see the old real gear made visible
    // before the new logical appearance is published and rebuilt.
    bool hidden=true;int look=1;std::vector<std::string> steps;
    Gallery::ReplaceVisibleAppearance(true,
        [&]{hidden=false;steps.push_back("restore");},
        [&]{Require(hidden);look=2;steps.push_back("publish");},
        [&]{Require(hidden && look==2);steps.push_back("refresh");},
        [&]{Require(hidden);steps.push_back("reconcile");});
    Require(hidden && steps==std::vector<std::string>{"publish","refresh","reconcile"});
    // Partial scope changes may release a node after rebuilding, so real armor
    // that is no longer overridden cannot stay hidden indefinitely.
    Gallery::ReplaceVisibleAppearance(true,[&]{hidden=false;},[&]{Require(hidden);look=3;},
        [&]{Require(hidden && look==3);},[&]{hidden=false;});
    Require(!hidden);
    // Entering a paused appearance or a first application keeps the original
    // release-before-refresh path. The explicit clear/cancel code is unchanged.
    hidden=true;steps.clear();
    Gallery::ReplaceVisibleAppearance(false,
        [&]{hidden=false;steps.push_back("restore");},
        [&]{Require(!hidden);steps.push_back("publish");},
        [&]{Require(!hidden);steps.push_back("refresh");},
        [&]{throw std::runtime_error("Paused swap must not retain owned flags");});
    Require(steps==std::vector<std::string>{"restore","publish","refresh"});
}
