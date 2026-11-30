#define NOMINMAX
#include "imgui.h"
#include "imgui_internal.h"
#include "Presets.h"
#include "HotkeyChord.h"
#include <atomic>
#include <vector>
#include <string>
#include <iostream>
#include <stdexcept>
#include <cstdarg>
#include <cstdio>
struct ButtonRecord {std::string text;ImRect rect;ImGuiID id;};
std::vector<ButtonRecord> buttons;std::string helpText;bool automatic{};
namespace UI {
using namespace ImGui;using ::ImGuiCond_Appearing;
ImGuiIO* GetIO(){return &ImGui::GetIO();}ImGuiStyle* GetStyle(){return &ImGui::GetStyle();}
bool Button(const char* text,ImVec2 size={}){const bool clicked=ImGui::Button(text,size);buttons.push_back({text,{ImGui::GetItemRectMin(),ImGui::GetItemRectMax()},ImGui::GetItemID()});return clicked;}
void TextWrapped(const char* format,...){char text[8192];va_list args;va_start(args,format);std::vsnprintf(text,sizeof(text),format,args);va_end(args);if(ImGui::GetCurrentWindow()->Flags&ImGuiWindowFlags_Popup)helpText+=text;ImGui::TextWrapped("%s",text);}
}
namespace Gallery {
InputSettings saved{30,8192,.6f};unsigned saves{};std::string status;
std::atomic<unsigned> bindingMode{};std::uint64_t bindingDeadline{};
std::atomic<float> padHoldSeconds{.6f},autoHoldSeconds{.8f};
std::array<std::atomic<unsigned>,3> captureKeys{67,68,87},capturePads{32768,16384,64};
const char* Tr(const char* text){return text;}const char* Label(const char* text){return text;}
std::string KeyLabel(unsigned key){return key?"Key"+std::to_string(key):"Disabled";}
std::string PadLabel(unsigned key){return key?"Pad"+std::to_string(key):"Disabled";}
std::uint64_t GetTickCount64(){return 123;}
InputSettings CurrentInputSettings(){auto next=saved;next.holdSeconds=padHoldSeconds;next.autoHoldSeconds=autoHoldSeconds;for(unsigned n=0;n<3;++n){next.captureKeys[n]=captureKeys[n];next.capturePads[n]=capturePads[n];}return next;}
void SaveInputSettings(const InputSettings& next){saved=next;++saves;padHoldSeconds=next.holdSeconds;autoHoldSeconds=next.autoHoldSeconds;for(unsigned n=0;n<3;++n){captureKeys[n]=next.captureKeys[n];capturePads[n]=next.capturePads[n];}}
void SetStatus(const char* text){status=text;}
#include "HotkeySettingsUI.inc"
}
void Check(bool condition,const char* message){if(!condition)throw std::runtime_error(message);}
ButtonRecord Find(const std::string& text,unsigned occurrence=0){for(const auto& button:buttons)if(button.text==text){if(!occurrence)return button;--occurrence;}throw std::runtime_error("Missing button: "+text);}
void Frame(){buttons.clear();helpText.clear();ImGui::NewFrame();ImGui::SetNextWindowPos({10,10});ImGui::SetNextWindowSize({1400,1000});ImGui::Begin("Shortcut settings");if(automatic)Gallery::RenderAutoHotkeys();else Gallery::RenderHotkeys();ImGui::End();ImGui::Render();}
void Click(const ButtonRecord& button){auto& io=ImGui::GetIO();auto point=button.rect.GetCenter();io.AddMousePosEvent(point.x,point.y);Frame();io.AddMouseButtonEvent(0,true);Frame();io.AddMouseButtonEvent(0,false);Frame();Frame();}
int main(){try {
 using namespace Gallery;ImGui::CreateContext();auto& io=ImGui::GetIO();io.IniFilename=nullptr;io.LogFilename=nullptr;io.DisplaySize={2560,1440};io.DeltaTime=1.f/60;io.ConfigFlags|=ImGuiConfigFlags_NavEnableKeyboard;
 unsigned char* pixels;int width,height;io.Fonts->GetTexDataAsRGBA32(&pixels,&width,&height);
 saved.keyboardModifiers=HotkeyChord::Ctrl;saved.keyboardSubkeys={42,43};saved.gamepadSubkeys={256,512};saved.autoKeyboard=31;saved.autoGamepad=16384;
 Frame();Frame();const auto original=saved;
 auto primary=Find("Keyboard: Ctrl + Key30"),sub=Find("Subkey: Key42"),pad=Find("Gamepad: Pad8192"),padSub=Find("Subkey: Pad256");
 Check(primary.rect.Min.y==sub.rect.Min.y && sub.rect.Min.x>primary.rect.Max.x+12,"keyboard main and separate subkey share a spaced row");
 Check(pad.rect.Min.y==padSub.rect.Min.y && pad.rect.Min.y>primary.rect.Min.y,"gamepad gets its own compact row");
 Check(Find("Clear subkey",0).id!=Find("Clear subkey",1).id,"keyboard and gamepad clear controls have distinct IDs");
 Check(helpText.empty() && saves==0,"idle rendering neither saves settings nor expands detailed help");
 Click(primary);Check(bindingMode==1 && bindingDeadline==10123,"main keyboard click starts existing capture mode");
 Click(Find("Cancel binding"));Check(bindingMode==0,"capture remains cancellable");
 Click(Find("Subkey: Key42"));Check(bindingMode==11,"main keyboard subkey uses its existing capture mode");bindingMode=0;Frame();
 Click(Find("Subkey: Pad256"));Check(bindingMode==12,"main pad subkey uses its existing capture mode");bindingMode=0;Frame();
 Click(Find("Clear subkey",0));Check(saved.keyboardSubkeys[0]==0 && saved.gamepadSubkeys[0]==256 && saved.keyboard==30 && saved.autoKeyboard==31,"keyboard subkey clear preserves other bindings");
 Click(Find("Clear subkey",1));Check(saved.gamepadSubkeys[0]==0 && saved.gamepad==8192,"pad subkey clear preserves primary binding");
 Click(Find("Disable gamepad"));Check(saved.gamepad==0 && saved.keyboard==30,"main pad disable preserves required keyboard entry point");
 const unsigned defaults[]{67,68,87};
 for(unsigned n=0;n<3;++n){Click(Find("Keyboard: Key"+std::to_string(defaults[n])));Check(bindingMode==3+n*2,"registration keyboard mode unchanged");bindingMode=0;Frame();}
 Click(Find("Disable",1));Check(saved.captureKeys[1]==0 && saved.capturePads[1]==0 && saved.captureKeys[0]==67,"registration disable is row-specific");
 Click(Find("Reset capture keys"));Check(saved.captureKeys==original.captureKeys && saved.capturePads==original.capturePads,"registration reset preserves defaults");
 Click(Find("?##shortcutHelp"));Check(helpText.find("Subkeys are optional")!=std::string::npos && helpText.find("Navigation buttons are reserved")!=std::string::npos,"help contains subkey and registration guidance");
 io.AddKeyEvent(ImGuiKey_Escape,true);Frame();io.AddKeyEvent(ImGuiKey_Escape,false);Frame();Frame();
 automatic=true;Frame();Frame();Check(Find("Keyboard: Key31").rect.Min.y==Find("Subkey: Key43").rect.Min.y,"automatic shortcuts use the same compact layout");
 Click(Find("Subkey: Key43"));Check(bindingMode==13,"auto keyboard subkey capture mode unchanged");bindingMode=0;Frame();
 Click(Find("Subkey: Pad512"));Check(bindingMode==14,"auto pad subkey capture mode unchanged");bindingMode=0;Frame();
 Click(Find("Disable keyboard"));Check(saved.autoKeyboard==0 && saved.keyboard==30,"auto keyboard disable does not affect main entry point");
 Click(Find("Disable gamepad"));Check(saved.autoGamepad==0 && saved.gamepad==0,"auto pad disable stays in its own settings");
 ImGui::DestroyContext();std::cout<<"Compact shortcut UI passed\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
