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
    assert(std::string_view(ModelPath(static_cast<Colour>(255)))==ModelPath(Colour::Grey));
    Settings settings;assert(settings.colour==Colour::Grey);assert(!settings.enabled&&settings.floor);
    Matrix matrix{{{{0,-1,0}},{{1,0,0}},{{0,0,1}}}};const auto inverse=Inverse(matrix);assert(inverse);
    for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c){float result{};for(unsigned k=0;k<3;++k)result+=matrix[r][k]*(*inverse)[k][c];assert(std::abs(result-(r==c?1.f:0.f))<.001f);}
    assert(!Inverse(Matrix{}));matrix[0][0]=std::numeric_limits<float>::quiet_NaN();assert(!Inverse(matrix));
    const Vector subject{100,200,30};const float u=UnitsPerMetre;
    auto p=Plan(subject,{100,200-3*u,100},settings);assert(p);
    assert(p->position.z>subject.z&&std::abs(p->position.z-subject.z-.01f*u)<.001f);
    // The local wall is at y=2 metres, so its world centre is depth metres behind the subject.
    assert(std::abs(p->position.y+2*u*p->scale-subject.y-settings.depth*u)<.001f);
    assert(std::abs(p->right.x-1)<.001f&&std::abs(p->away.y-1)<.001f);
    auto reverse=Plan(subject,{100,200+3*u,100},settings);assert(reverse&&reverse->away.y<-.99f);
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
}
