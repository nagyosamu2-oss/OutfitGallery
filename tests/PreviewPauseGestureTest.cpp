#include "PreviewPauseGesture.h"
#include "PreviewStickOrbit.h"
#include <limits>
#include <cassert>
int main(){Gallery::PreviewPauseGesture g;
 Gallery::PreviewStickOrbit stick;
 assert(!stick.Update(true,1,0,1.f/60,0,0).changed); // held while opening
 assert(!stick.Update(true,.03f,-.02f,1.f/60,0,0).changed); // neutral arms
 auto right=stick.Update(true,1,0,1.f/60,0,0);assert(right.changed && std::abs(right.orbit-1.5f)<.001f && right.height==0);
 auto up=stick.Update(true,0,-1,1.f/60,0,0);assert(up.orbit==0 && std::abs(up.height-1.f)<.001f);
 auto half=stick.Update(true,.5f,0,1.f/60,0,0);assert(half.orbit>0 && half.orbit<right.orbit);
 auto wrapped=stick.Update(true,1,0,1.f/60,179,0);assert(std::abs(wrapped.orbit+179.5f)<.001f);
 auto limit=stick.Update(true,0,1,1.f/60,0,-20);assert(!limit.changed && limit.height==-20);
 auto upper=stick.Update(true,0,-1,1.f/60,0,180);assert(!upper.changed && upper.height==180);
 auto down=stick.Update(true,0,1,1.f/60,0,70);assert(down.orbit==0 && std::abs(down.height-69.f)<.001f);
 auto hitch=stick.Update(true,1,0,4,0,0);assert(std::abs(hitch.orbit-4.5f)<.001f);
 assert(!stick.Update(false,1,0,1.f/60,0,0).changed);
 assert(!stick.Update(true,1,0,1.f/60,0,0).changed); // popup/capture release requires neutral
 stick.Update(true,0,0,1.f/60,0,0);
 assert(stick.Update(true,1,0,1.f/60,0,0).changed);
 assert(!stick.Update(true,std::numeric_limits<float>::quiet_NaN(),0,1.f/60,0,0).changed);
 stick.Reset();assert(!stick.Update(true,1,0,1.f/60,0,0).changed);
 for(int rate:{30,60,120}) {
  Gallery::PreviewStickOrbit smooth;smooth.Update(true,0,0,1.f/rate,0,0);float angle=0;
  for(int n=0;n<rate;++n)angle=smooth.Update(true,1,0,1.f/rate,angle,0).orbit;
  assert(std::abs(angle-90)<.01f);
 }
 // Vertical pan is frame-rate independent and does not change orbit.
 for(int rate:{30,60,120}) {
  Gallery::PreviewStickOrbit pan;pan.Update(true,0,0,1.f/rate,12,60);float height=60;
  for(int n=0;n<rate;++n){auto step=pan.Update(true,0,-1,1.f/rate,12,height);assert(step.orbit==12);height=step.height;}
  assert(std::abs(height-120)<.01f);
 }
 auto step=[&](bool press,bool dbl,bool drag,bool release,bool hover=true,bool right=false,bool enabled=true){return g.Update(enabled,hover,press,dbl,drag,release,right);};
 assert(!step(true,false,false,false));assert(!step(false,false,false,true)); // single click
 assert(!step(true,true,false,false));assert(step(false,false,false,true)); // second release only
 assert(!step(false,false,false,true)); // never repeat
 assert(!step(true,true,false,false));assert(!step(false,false,true,false));assert(!step(false,false,false,true)); // drag cancels
 assert(!step(true,true,false,false));assert(!step(false,false,false,true)); // previous drag cannot be double-click source
 assert(!step(true,true,false,false));assert(!step(false,false,false,true,false)); // outside release
 g.Reset();assert(!step(true,true,false,false));assert(!step(false,false,false,true,true,true)); // right button cancels
 assert(!step(true,true,false,false));assert(!step(false,false,false,true,true,false,false)); // UI disabled
 assert(!step(false,false,false,true));
 assert(!step(true,true,false,false));g.Reset();assert(!step(false,false,false,true)); // reopen/mode switch
}
