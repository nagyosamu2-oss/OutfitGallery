#include <atomic>
#include <string_view>
#include <string>
#include <vector>
#include <cstdint>
#include <stdexcept>
#include <iostream>
#include <memory>
namespace RE {
enum class UI_MENU_FLAGS:unsigned {kPausesGame=1,kDisablePauseMenu=1<<7,kAlwaysOpen=2,kUsesCursor=4,kCustomRendering=1<<15,kAllowSaving=1<<11,kRendersUnderPauseMenu=1<<21,kTopmostRenderedMenu=1<<9};
struct Flags {unsigned bits{};template<class... T>void set(T... f){((bits|=unsigned(f)),...);}bool Has(UI_MENU_FLAGS f){return (bits&unsigned(f))!=0;}};
enum class UI_MESSAGE_TYPE {kShow,kHide,kOther};
enum class UI_MESSAGE_RESULTS {kHandled,kIgnore};
struct UIMessage {UI_MESSAGE_TYPE type;};
struct IMenu {Flags menuFlags;virtual ~IMenu()=default;virtual UI_MESSAGE_RESULTS ProcessMessage(UIMessage&)=0;virtual void AdvanceMovie(float,std::uint32_t)=0;virtual void PostDisplay()=0;};
struct BSFixedString {std::string value;explicit BSFixedString(std::string_view v):value(v){}};
struct UI {using Create_t=IMenu*();unsigned registrations{};Create_t* creator{};std::string name;
    static UI* GetSingleton(){static UI ui;return &ui;}
    void Register(std::string_view n,Create_t* c){++registrations;name=n;creator=c;}};
struct UIMessageQueue {std::vector<UI_MESSAGE_TYPE> messages;
    static UIMessageQueue* GetSingleton(){static UIMessageQueue q;return &q;}
    void AddMessage(const BSFixedString&,UI_MESSAGE_TYPE type,void*){messages.push_back(type);}};
}
namespace REL {struct Module {inline static bool vr=false;static bool IsVR(){return vr;}};}
namespace SKSE::log {template<class... T>void info(T&&...) {}}
namespace Gallery::WorldModel {unsigned captures{};void BeforeRender(){++captures;}}
#include "../src/WorldModelMenu.cpp"
void Check(bool v,const char* text){if(!v)throw std::runtime_error(text);}
int main(){try {
    using namespace Gallery;auto* ui=RE::UI::GetSingleton();auto* queue=RE::UIMessageQueue::GetSingleton();
    WorldModelMenu::Update(false);Check(queue->messages.empty() && !ui->registrations,"Inactive preview must not register/open a menu");
    WorldModelMenu::Update(true);Check(ui->registrations==1 && queue->messages.size()==1 && WorldModelMenu::Requested(),"Preview registers and requests its native menu once");
    WorldModelMenu::Update(true);Check(queue->messages.size()==1,"Repeated game ticks must not queue duplicate show messages");
    std::unique_ptr<RE::IMenu> menu(ui->creator());
    Check(menu->menuFlags.Has(RE::UI_MENU_FLAGS::kDisablePauseMenu),"Native 3D renderer requires an open menu that disables the pause menu");
    Check(menu->menuFlags.Has(RE::UI_MENU_FLAGS::kAlwaysOpen),"Preview must render while gallery hides standard menus");
    Check(menu->menuFlags.Has(RE::UI_MENU_FLAGS::kCustomRendering),"Menu must use native custom rendering");
    Check(menu->menuFlags.Has(RE::UI_MENU_FLAGS::kAllowSaving) && !menu->menuFlags.Has(RE::UI_MENU_FLAGS::kPausesGame) && !menu->menuFlags.Has(RE::UI_MENU_FLAGS::kUsesCursor),"Render helper must not pause, capture the cursor or forbid saving");
    RE::UIMessage show{RE::UI_MESSAGE_TYPE::kShow};Check(menu->ProcessMessage(show)==RE::UI_MESSAGE_RESULTS::kHandled,"Native show message handled without a SWF");
    Check(WorldModel::captures==0,"Show and game tick do not render outside the native phase");
    menu->AdvanceMovie(1,2);menu->PostDisplay();Check(WorldModel::captures==1,"Actual production PostDisplay dispatches the preview capture");
    WorldModelMenu::Update(false);Check(queue->messages.back()==RE::UI_MESSAGE_TYPE::kHide && !WorldModelMenu::Requested(),"Cleanup requests menu closure");
    WorldModelMenu::Update(false);Check(queue->messages.size()==2,"Closure is coalesced");
    RE::UIMessage hide{RE::UI_MESSAGE_TYPE::kHide};Check(menu->ProcessMessage(hide)==RE::UI_MESSAGE_RESULTS::kHandled,"Native hide handled");
    WorldModelMenu::Update(true);Check(ui->registrations==1 && queue->messages.size()==3,"Reopening reuses registration");
    WorldModelMenu::Update(false);const auto prior=queue->messages.size();REL::Module::vr=true;WorldModelMenu::Update(true);
    Check(queue->messages.size()==prior && !WorldModelMenu::Requested(),"Unsupported VR does not open a helper menu");
    std::cout<<"Native preview menu dispatch and lifecycle passed\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
