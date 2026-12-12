#include "PoseSwitchGate.h"
#include <cassert>
#include <initializer_list>
int main(){
 using namespace Gallery::PosePresets;
 assert(CheckSwitch(0,true,false)==SwitchStep::Waiting);
 assert(CheckSwitch(119,true,false)==SwitchStep::Waiting);
 assert(CheckSwitch(120,true,false)==SwitchStep::Dispatch);
 assert(CheckSwitch(500,true,true)==SwitchStep::Waiting);
 assert(CheckSwitch(1499,true,true)==SwitchStep::Waiting);
 assert(CheckSwitch(1500,true,true)==SwitchStep::Cancel);
 assert(CheckSwitch(1500,true,false)==SwitchStep::Dispatch);
 assert(CheckSwitch(300,false,false)==SwitchStep::Cancel);
 // A reset can return before the engine consumes it. Do not send the new
 // event until the observed clip changes, even after the minimum delay.
 unsigned dispatched=0;
 for(auto time:{0ull,60ull,120ull,180ull,240ull}){
   bool oldActive=time<240;
   if(CheckSwitch(time,true,oldActive)==SwitchStep::Dispatch)++dispatched;
 }
 assert(dispatched==1);
}
