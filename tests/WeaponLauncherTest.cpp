#include "WeaponLauncherSettings.h"
#include "PhotoPause.h"
#include <iostream>
#include <limits>
void Check(bool ok){if(!ok)throw std::runtime_error("Weapon launcher regression failed");}
int main(){try {
    using namespace Gallery;
    WeaponLauncherSettings s;Check(!s.key && !s.pad && s.closeAfter && !s.portrait && s.columns==4);
    s.keySub=31;s.padSub=8192;
    s.key=30;s.modifiers=1;s.pad=16384;s.hold=1.2f;s.closeAfter=false;s.portrait=true;
    Check(LauncherInsert(s,"sword.png"));Check(LauncherInsert(s,"bow.png"));Check(LauncherInsert(s,"shield.png","bow.png"));
    Check(s.photos==std::vector<std::string>({"sword.png","shield.png","bow.png"}));
    Check(!LauncherInsert(s,"shield.png","shield.png"));
    Check(LauncherInsert(s,"bow.png","sword.png"));Check(s.photos.front()=="bow.png" && s.photos.size()==3);
    Check(!LauncherInsert(s,"../outside.png"));
    const auto bytes=EncodeLauncherSettings(s);const auto restored=DecodeLauncherSettings(bytes);
    Check(EncodeLauncherSettings(restored)==bytes);Check(restored.keySub==31 && restored.padSub==8192);
    const auto rejects=[&](const nlohmann::json& j){bool failed=false;try{DecodeLauncherSettings(j.dump());}catch(...){failed=true;}Check(failed);};
    auto j=nlohmann::json::parse(bytes);
    for(const char* field:{"key","modifiers","pad","columns"}){auto bad=j;bad[field]=-1;rejects(bad);}
    for(unsigned value:{1u,28u,200u,203u,205u,208u}){auto bad=j;bad["key"]=value;rejects(bad);}
    for(unsigned value:{3u,15u,65535u}){auto bad=j;bad["pad"]=value;rejects(bad);}
    for(unsigned value:{1u,2u,4u,8u,4096u,8192u}){auto good=j;good["padSub"]=0;good["pad"]=value;Check(DecodeLauncherSettings(good.dump()).pad==value);}
    {auto legacy=j;legacy.erase("keySub");legacy.erase("padSub");const auto old=DecodeLauncherSettings(legacy.dump());Check(!old.keySub && !old.padSub);}
    {auto bad=j;bad["padSub"]=16384;rejects(bad);}
    {auto bad=j;bad["keySub"]=30;rejects(bad);}
    {auto bad=j;bad["padSub"]=-1;rejects(bad);}
    {auto legacy=j;legacy.erase("catalogColumns");legacy.erase("optionsOpen");legacy.erase("showWeaponNames");const auto old=DecodeLauncherSettings(legacy.dump());Check(old.catalogColumns==5 && old.optionsOpen && old.showWeaponNames && old.photos==s.photos);}
    {auto bad=j;bad["catalogColumns"]=1;rejects(bad);}
    {auto bad=j;bad["catalogColumns"]=2.5;rejects(bad);}
    {auto bad=j;bad["catalogColumns"]=4294967300ull;rejects(bad);}
    {auto custom=s;custom.catalogColumns=8;custom.optionsOpen=false;const auto read=DecodeLauncherSettings(EncodeLauncherSettings(custom));Check(read.catalogColumns==8 && !read.optionsOpen);}
    {auto custom=s;custom.showWeaponNames=false;Check(!DecodeLauncherSettings(EncodeLauncherSettings(custom)).showWeaponNames);}
    {auto legacy=j;legacy.erase("addMissing");const auto old=DecodeLauncherSettings(legacy.dump());Check(old.addMissing && old.photos==s.photos);}
    {auto legacy=j;legacy.erase("replenishAmmo");Check(!DecodeLauncherSettings(legacy.dump()).replenishAmmo);}
    {auto ammo=s;ammo.replenishAmmo=true;Check(DecodeLauncherSettings(EncodeLauncherSettings(ammo)).replenishAmmo);}
    {auto bad=j;bad["replenishAmmo"]="yes";rejects(bad);}
    {auto custom=s;custom.addMissing=false;Check(!DecodeLauncherSettings(EncodeLauncherSettings(custom)).addMissing);}
    {auto bad=j;bad["addMissing"]=1;rejects(bad);}
    {auto bad=j;bad["showWeaponNames"]="yes";rejects(bad);}
    {
        LauncherPadGesture gesture;using E=LauncherPadGesture::Event;
        Check(gesture.Update(true,true,0,.5f,false)==E::None);
        Check(gesture.Update(false,true,.6f,.5f,false)==E::Toggle);
        Check(gesture.Update(false,false,.6f,.5f,true)==E::None); // opening release never selects/cancels
        Check(gesture.Update(true,true,0,.5f,true)==E::None);
        Check(gesture.Update(false,false,.1f,.5f,true)==E::Tap); // A/B/direction short UI action
        Check(gesture.Update(false,false,.1f,.5f,true)==E::None);
        gesture.Update(true,true,0,.5f,true);
        Check(gesture.Update(false,true,.5f,.5f,true)==E::Toggle);
        Check(gesture.Update(false,false,.6f,.5f,true)==E::None);
        Check(gesture.Update(true,true,0,0,false)==E::Toggle); // optional zero-duration activation
        Check(!LauncherConsumePad(false,E::None));Check(!LauncherConsumePad(false,E::Tap));
        Check(LauncherConsumePad(false,E::Toggle));Check(LauncherConsumePad(true,E::None));
        LauncherPadGesture normal;
        auto press=normal.Update(true,true,0,.8f,false);Check(!LauncherConsumePad(false,press));
        auto release=normal.Update(false,false,.2f,.8f,false);Check(!LauncherConsumePad(false,release));
        Check(!LauncherConsumesOpenInput(true));Check(LauncherConsumesOpenInput(false));
    }
    for(const char* value:{"../x.png","x/y.png","x\\y.png","C:x.png",".",".."}){auto bad=j;bad["photos"]={value};rejects(bad);}
    {auto bad=j;bad["photos"]={std::string("a\0b",3)};rejects(bad);}
    {auto bad=j;bad["photos"]={"same.png","same.png"};rejects(bad);}
    {auto bad=j;bad["columns"]=4.5;rejects(bad);}
    for(float value:{-1.f,2.f}){auto bad=j;bad["opacity"]=value;rejects(bad);}
    for(float value:{-1.f,4.f}){auto bad=j;bad["hold"]=value;rejects(bad);}
    {auto good=j;good["hold"]=0;Check(DecodeLauncherSettings(good.dump()).hold==0);}
    {auto bad=j;bad["columns"]=4294967300ull;rejects(bad);}
    {auto bad=j;bad["rect"]={0,0,0,1};rejects(bad);}
    {auto bad=j;bad["schema"]=3;rejects(bad);}
    {
        auto legacy=j;legacy["schema"]=1;legacy.erase("pages");legacy.erase("activePage");legacy.erase("firstPageName");
        auto pages=DecodeLauncherSettings(legacy.dump());
        Check(LauncherPageCount(pages)==1 && pages.activePage==0 && LauncherPageName(pages,0)=="Page 1" && LauncherPhotos(pages)==s.photos);
        Check(!LauncherDeletePage(pages,0) && !LauncherStepPage(pages,1));
        Check(LauncherCreatePage(pages) && pages.activePage==1 && LauncherPhotos(pages).empty());
        Check(LauncherInsert(pages,"magic.png") && pages.photos==s.photos);
        Check(LauncherRenamePage(pages,1,"魔法と撮影"));
        Check(!LauncherRenamePage(pages,1,"") && !LauncherRenamePage(pages,1,"bad\nname") && !LauncherRenamePage(pages,1,std::string(97,'x')));
        Check(LauncherInsert(pages,"bow.png")); // one photo may occur on separate pages
        const auto saved=DecodeLauncherSettings(EncodeLauncherSettings(pages));
        Check(saved.activePage==1 && LauncherPhotos(saved)==LauncherPhotos(pages) && saved.photos==s.photos && LauncherPageName(saved,1)=="魔法と撮影");
        Check(LauncherStepPage(pages,1) && pages.activePage==0);
        Check(LauncherStepPage(pages,-1) && pages.activePage==1);
        Check(!LauncherSelectPage(pages,2));
        Check(LauncherPageDelta(256)==-1 && LauncherPageDelta(512)==1 && LauncherPageDelta(768)==0);
        Check(LauncherDeletePage(pages,0) && pages.activePage==0 && pages.photos==saved.pages[0].photos && pages.firstPageName=="魔法と撮影");
        Check(!LauncherDeletePage(pages,0));
        while(LauncherPageCount(pages)<launcherMaxPages)Check(LauncherCreatePage(pages));
        Check(!LauncherCreatePage(pages));
        const auto many=DecodeLauncherSettings(EncodeLauncherSettings(pages));Check(LauncherPageCount(many)==launcherMaxPages && many.activePage==launcherMaxPages-1);
        auto invalid=nlohmann::json::parse(EncodeLauncherSettings(saved));
        {auto bad=invalid;bad["activePage"]=2;rejects(bad);}
        {auto bad=invalid;bad["activePage"]=-1;rejects(bad);}
        {auto bad=invalid;bad["pages"][0]["photos"]={"same.png","same.png"};rejects(bad);}
        {auto bad=invalid;bad["pages"][0]["photos"]={"../outside.png"};rejects(bad);}
        {auto bad=invalid;bad["firstPageName"]="";rejects(bad);}
        {auto bad=invalid;bad["pages"]="broken";rejects(bad);}
        auto order=s;Check(LauncherCreatePage(order));Check(LauncherInsert(order,"a.png") && LauncherInsert(order,"b.png") && LauncherInsert(order,"b.png","a.png"));
        Check(LauncherPhotos(order).front()=="b.png" && order.photos==s.photos);
        Check(LauncherCreatePage(order));Check(LauncherRenamePage(order,2,"Last"));
        Check(LauncherDeletePage(order,1) && order.activePage==1 && LauncherPageName(order,1)=="Last");
    }
    WeaponLauncherSettings full;
    for(unsigned i=0;i<128;++i)Check(LauncherInsert(full,std::to_string(i)+".png"));
    Check(!LauncherInsert(full,"overflow.png"));Check(LauncherInsert(full,"127.png","0.png"));
    Check(full.photos.size()==128 && full.photos.front()=="127.png");
    using A=LauncherSelection::Action;LauncherSelection pending;
    Check(pending.Poll(0,false,true)==A::None);
    pending.Choose("bow.png");Check(pending.Poll(100,true,false)==A::Wait);
    Check(pending.Poll(100000,true,false)==A::Wait); // frozen attack never times out while choosing
    Check(pending.Poll(100001,false,false)==A::Wait);
    Check(pending.Poll(100200,false,true)==A::Apply);pending.Clear();
    Check(pending.Poll(100201,false,true)==A::None); // no repeat after application
    pending.Choose("sword.png");Check(pending.Poll(200000,true,true)==A::Apply);pending.Clear(); // keep-open mode
    pending.Choose("sword.png");pending.Poll(300000,false,false);
    Check(pending.Poll(305000,false,false)==A::Expired && pending.photo.empty());
    pending.Choose("late.png");pending.Poll(400000,false,false);Check(pending.Poll(405001,false,true)==A::Expired);
    pending.Choose("bow.png");pending.Clear();Check(pending.Poll(0,false,true)==A::None); // load/revert cancel
    PhotoPause pause;bool frozen=false;pause.Toggle(frozen);Check(frozen && pause.Owns());pause.Release(frozen);Check(!frozen);
    frozen=true;pause.Toggle(frozen);Check(frozen && !pause.Owns());pause.Release(frozen);Check(frozen);
    std::cout<<"Weapon launcher settings, order, pause ownership and deferred selection passed\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
