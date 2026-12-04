#include "WorldModelMenu.h"
#include "WorldModelPreview.h"
namespace Gallery::WorldModelMenu {
namespace {
constexpr std::string_view name="OutfitGalleryWorldModelScene";
std::atomic<bool> requested{};
bool registered{};
// No SWF, input handler, pause flag, cursor or control-map changes. The engine
// invokes this custom-rendering menu while its interface scene is being drawn.
class SceneMenu final:public RE::IMenu {
    bool logged{};
public:
    SceneMenu() {
        // Skyrim 1.6.1170 UI3DSceneManager's renderer calls UI::IsPauseMenuDisabled
        // and exits before drawing when false. Use the native menu flag so the
        // engine manages the count; never patch a global UI counter directly.
        menuFlags.set(RE::UI_MENU_FLAGS::kDisablePauseMenu,RE::UI_MENU_FLAGS::kAlwaysOpen,RE::UI_MENU_FLAGS::kCustomRendering,RE::UI_MENU_FLAGS::kAllowSaving,
            RE::UI_MENU_FLAGS::kRendersUnderPauseMenu,RE::UI_MENU_FLAGS::kTopmostRenderedMenu);
    }
    RE::UI_MESSAGE_RESULTS ProcessMessage(RE::UIMessage& message) override {
        if(message.type==RE::UI_MESSAGE_TYPE::kShow) {
            logged=false;SKSE::log::info("OG-WORLD-MODEL native-menu show");
            return RE::UI_MESSAGE_RESULTS::kHandled;
        }
        if(message.type==RE::UI_MESSAGE_TYPE::kHide) {
            SKSE::log::info("OG-WORLD-MODEL native-menu hide");
            return RE::UI_MESSAGE_RESULTS::kHandled;
        }
        return RE::UI_MESSAGE_RESULTS::kIgnore;
    }
    void AdvanceMovie(float,std::uint32_t) override {} // this menu has no movie
    void PostDisplay() override {
        if(!logged){SKSE::log::info("OG-WORLD-MODEL native PostDisplay reached");logged=true;}
        WorldModel::BeforeRender();
    }
};
RE::IMenu* Create(){return new SceneMenu();}
}
bool Requested(){return requested.load();}
void Update(bool needed) {
    if(REL::Module::IsVR())return;
    auto* ui=RE::UI::GetSingleton();auto* queue=RE::UIMessageQueue::GetSingleton();
    if(!ui || !queue)return;
    if(needed && !registered){ui->Register(name,Create);registered=true;}
    if(!registered || requested.load()==needed)return;
    requested=needed;
    queue->AddMessage(RE::BSFixedString(name),needed?RE::UI_MESSAGE_TYPE::kShow:RE::UI_MESSAGE_TYPE::kHide,nullptr);
}
}
