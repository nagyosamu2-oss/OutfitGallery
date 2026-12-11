#include "PhotoBackdrop.h"
#include <cassert>
#include <limits>
#include <string_view>
int main(){
    using namespace Gallery::PhotoBackdrop;
    assert(std::string_view(ModelPath(Colour::Grey))=="OutfitGallery\\StudioBackdrop.nif");
    assert(std::string_view(ModelPath(Colour::Black))!=ModelPath(Colour::Grey));
    assert(std::string_view(ModelPath(Colour::Pink))!=ModelPath(Colour::Black));
    assert(std::string_view(ModelPath(Colour::White))=="OutfitGallery\\StudioBackdropWhite.nif");
    assert(std::string_view(ModelPath(Colour::StoneWall))=="Architecture\\Whiterun\\WRCityWalls\\WRWallStrRubbled02Free.nif");
    assert(std::string_view(ModelPath(Colour::Custom))=="OutfitGallery\\StudioBackdropCustom.nif");
    // The selected texel must reproduce each RGB grid entry, and 8-bit input
    // must stay within two channel steps after the atlas' byte quantisation.
    for(unsigned i=0;i<64*64*64;++i){
        std::array<float,3> rgb{float((i>>12)&63)/63,float((i>>6)&63)/63,float(i&63)/63};
        auto sample=CustomSample(rgb);
        const auto address=static_cast<unsigned>(sample.v*512)*512+static_cast<unsigned>(sample.u*512);
        assert(address==i && sample.u>0 && sample.u<1 && sample.v>0 && sample.v<1);
    }
    for(unsigned c=0;c<256;++c){
        auto sample=CustomSample({float(c)/255,float(c)/255,float(c)/255});
        const auto address=static_cast<unsigned>(sample.v*512)*512+static_cast<unsigned>(sample.u*512);
        const float selected=std::round(float(address&63)*255/63);
        assert(std::abs(selected-float(c))<=2);
    }
    assert(CustomSample({-1,0,0}).u==CustomSample({0,0,0}).u);
    assert(CustomSample({2,1,1}).v==CustomSample({1,1,1}).v);
    assert(std::isfinite(CustomSample({std::numeric_limits<float>::quiet_NaN(),0,0}).u));
    Settings custom;custom.enabled=true;custom.colour=Colour::Custom;custom.customColour={.2f,.6f,.9f};custom.size=1.7f;
    ResetPlacement(custom);assert(custom.enabled&&custom.colour==Colour::Custom&&custom.size==1.f);
    assert((custom.customColour==std::array<float,3>{.2f,.6f,.9f}));
    custom.light={true,2.f,2.5f,-.4f,2.1f};ResetPlacement(custom);assert(custom.light.enabled&&custom.light.strength==2.f);
    ResetLight(custom.light);assert(custom.light.enabled&&custom.light.strength==.6f&&custom.light.range==1.2f&&custom.light.height==1.2f);
    custom.light.colour=LightColour::Custom;custom.light.customTint={.1f,.4f,.9f};
    ApplyLightPreset(custom.light,1);assert(MatchesLightPreset(custom.light,1)&&!MatchesLightPreset(custom.light,2));
    assert(custom.light.enabled&&custom.light.colour==LightColour::Custom&&custom.light.customTint[2]==.9f);
    ApplyLightPreset(custom.light,2);assert(MatchesLightPreset(custom.light,2)&&!MatchesLightPreset(custom.light,1));
    custom.light.height+=.1f;assert(!MatchesLightPreset(custom.light,2)&&!MatchesLightPreset(custom.light,0));
    const auto unchanged=custom.light;ApplyLightPreset(custom.light,99);assert(custom.light==unchanged);
    assert(LightTint(custom.light)==custom.light.customTint);
    custom.light.colour=LightColour::White;assert((LightTint(custom.light)==std::array<float,3>{1,1,1}));
    custom.light.colour=LightColour::Warm;assert(LightTint(custom.light)[0]>LightTint(custom.light)[2]);
    custom.light.colour=LightColour::Blue;assert(LightTint(custom.light)[2]>LightTint(custom.light)[0]);
    custom.light.colour=LightColour::Custom;custom.light.customTint={-1,2,std::numeric_limits<float>::quiet_NaN()};
    assert((LightTint(custom.light)==std::array<float,3>{0,1,1}));
    ResetLight(custom.light);assert(custom.light.colour==LightColour::White&&custom.light.enabled);
    for(auto colour:{LightColour::White,LightColour::Warm,LightColour::Blue}){
        custom.light.colour=colour;const auto beforeTint=LightTint(custom.light);
        SelectLightColour(custom.light,LightColour::Custom);assert(custom.light.customTint==beforeTint);
        SelectLightColour(custom.light,LightColour::Custom);assert(custom.light.customTint==beforeTint);
    }
    custom.light.customTint={.2f,.3f,.4f};SelectLightColour(custom.light,LightColour::Custom);
    assert((custom.light.customTint==std::array<float,3>{.2f,.3f,.4f}));
    for(bool background:{false,true})for(bool light:{false,true}){
        Settings combination;combination.enabled=background;combination.light.enabled=light;
        assert(NeedsUpdate(combination)==(background||light));
    }
    // Native +X becomes -Y: front sits on the existing placement plane,
    // native bottom meets the floor, and native Y is horizontally centred.
    assert(std::abs(StoneOffset.y-54.2013f*StoneScale-2*UnitsPerMetre)<.001f);
    assert(std::abs(StoneOffset.z-457.683f*StoneScale)<.001f);
    assert(std::abs(StoneOffset.x+(-857.777f+857.61f)*.5f*StoneScale)<.001f);
    assert(std::string_view(ModelPath(static_cast<Colour>(255)))==ModelPath(Colour::Grey));
    Settings settings;assert(settings.colour==Colour::Grey);assert(!settings.enabled&&settings.floor);
    Matrix matrix{{{{0,-1,0}},{{1,0,0}},{{0,0,1}}}};const auto inverse=Inverse(matrix);assert(inverse);
    for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c){float result{};for(unsigned k=0;k<3;++k)result+=matrix[r][k]*(*inverse)[k][c];assert(std::abs(result-(r==c?1.f:0.f))<.001f);}
    assert(!Inverse(Matrix{}));matrix[0][0]=std::numeric_limits<float>::quiet_NaN();assert(!Inverse(matrix));
    const Vector subject{100,200,30};const float u=UnitsPerMetre;
    auto p=Plan(subject,{100,200-3*u,100},settings);assert(p);
    auto light=PlanLight(*p,settings.light);
    assert(Finite(light.position)&&std::abs(light.position.y-subject.y-1.2f*u)<.001f);
    assert(std::abs(light.position.z-subject.z-1.21f*u)<.001f&&light.range==1.2f&&light.strength==.6f);
    auto largeSettings=settings;largeSettings.size=2;auto large=Plan(subject,{100,200-3*u,100},largeSettings);
    auto largeLight=PlanLight(*large,largeSettings.light);assert(std::abs(largeLight.position.y-light.position.y)<.001f);
    auto shiftedLight=settings.light;shiftedLight.horizontal=1;shiftedLight.height=2;
    auto shifted=PlanLight(*p,shiftedLight);assert(std::abs(shifted.position.x-light.position.x-u)<.001f);
    assert(std::abs(shifted.position.z-p->position.z-2*u)<.001f);
    shiftedLight.strength=std::numeric_limits<float>::quiet_NaN();shiftedLight.range=1000;shiftedLight.height=-100;
    auto boundedLight=PlanLight(*p,shiftedLight);assert(Finite(boundedLight.position)&&boundedLight.range==3&&boundedLight.strength==.6f);
    shiftedLight.strength=100;assert(PlanLight(*p,shiftedLight).strength==6.f);
    assert(std::abs(boundedLight.position.z-p->position.z)<.001f);
    assert(p->position.z>subject.z&&std::abs(p->position.z-subject.z-.01f*u)<.001f);
    // The local wall is at y=2 metres, so its world centre is depth metres behind the subject.
    assert(std::abs(p->position.y+2*u*p->scale-subject.y-settings.depth*u)<.001f);
    assert(std::abs(p->right.x-1)<.001f&&std::abs(p->away.y-1)<.001f);
    auto reverse=Plan(subject,{100,200+3*u,100},settings);assert(reverse&&reverse->away.y<-.99f);
    assert(std::abs(PlanLight(*reverse,settings.light).position.y-subject.y+1.2f*u)<.001f);
    auto side=Plan(subject,{100+3*u,200,100},settings);assert(side&&side->away.x<-.99f);
    assert(!Plan(subject,subject,settings));
    assert(!Plan(subject,{std::numeric_limits<float>::infinity(),0,0},settings));
    settings.size=std::numeric_limits<float>::quiet_NaN();settings.depth=1000;settings.horizontal=-100;settings.height=100;
    p=Plan(subject,{100,0,0},settings);assert(p&&Finite(p->position)&&p->scale==1);
    assert(std::abs(p->position.x-(subject.x-2*u))<.001f);
    assert(std::abs(p->position.z-(subject.z+u))<.001f);
    Session session;auto initial=session.Read();settings={};settings.enabled=true;
    assert(!session.Publish(initial.revision,settings));session.Begin();auto opened=session.Read();assert(session.Publish(opened.revision,settings));
    assert(!session.Publish(opened.revision,settings));
    session.Apply([](const auto& s){assert(s.enabled);return Status::Updated;});auto applied=session.Read();assert(applied.revision==applied.applied);
    session.Apply([](const auto&){return Status::SceneChanged;});auto failed=session.Read();assert(!failed.settings.enabled&&failed.status==Status::SceneChanged);
    session.Apply([](const auto& s){assert(!s.enabled);return Status::Off;});assert(session.Read().status==Status::SceneChanged);
    session.Reset();assert(!session.Publish(failed.revision,settings));session.Begin();assert(!session.Read().settings.enabled);
    auto newSession=session.Read();settings={};settings.enabled=true;settings.light.enabled=true;
    assert(session.Publish(newSession.revision,settings));session.Reset();assert(!session.Read().settings.light.enabled);
    session.Begin();assert(!session.Read().settings.light.enabled);
    auto independent=session.Read();settings={};settings.light.enabled=true;
    assert(session.Publish(independent.revision,settings));
    session.Apply([](const auto& s){assert(!s.enabled&&s.light.enabled);return Status::Updated;});
    assert(session.Read().status==Status::Updated&&session.Read().applied==session.Read().revision);
    session.Apply([](const auto&){return Status::SceneChanged;});
    assert(!session.Read().settings.enabled&&!session.Read().settings.light.enabled);
}
