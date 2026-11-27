// Render and interact with the real launcher editor, without Skyrim or GPU textures.
#define NOMINMAX
#include "imgui.h"
#include "imgui_internal.h"
#include "Presets.h"
#include "WeaponLauncherSettings.h"
#include "HotkeyChord.h"
#include <atomic>
#include <mutex>
#include <chrono>
#include <map>
#include <iostream>
#include <cstdarg>
#include <cstdio>
std::uint64_t GetTickCount64(){return static_cast<std::uint64_t>(std::chrono::steady_clock::now().time_since_epoch().count());}
std::string photoID;
std::map<std::string,ImRect> catalogButtons,previewButtons,runtimeButtons;
std::string tooltipText;ImVec2 tooltipPosition;bool playFrame{};
std::set<std::string> highlighted;
ImRect optionsHeader;
ImRect generationCheckbox;
ImRect ammoCheckbox;
namespace UI {
using namespace ImGui;
using ::ImVec2;using ::ImGuiCond_Always;using ::ImGuiCol_Button;using ::ImGuiStyleVar_FramePadding;
using ::ImGuiWindowFlags_NoCollapse;using ::ImGuiWindowFlags_NoNavInputs;using ::ImGuiWindowFlags_NoResize;using ::ImGuiWindowFlags_NoMove;
using ::ImGuiWindowFlags_NoTitleBar;
ImGuiIO* GetIO(){return &ImGui::GetIO();}
ImGuiStyle* GetStyle(){return &ImGui::GetStyle();}
void PushID(const char* id){photoID=id;ImGui::PushID(id);}
void PopID(){ImGui::PopID();photoID.clear();}
bool Button(const char* text,ImVec2 size={0,0}) {
    const bool clicked=ImGui::Button(text,size);
    if(!photoID.empty()) {
        const ImRect rect{ImGui::GetItemRectMin(),ImGui::GetItemRectMax()};
        const std::string name=ImGui::GetCurrentWindow()->Name;
        if(name.find("Launcher weapon catalog")!=std::string::npos)catalogButtons[photoID]=rect;
        else if(name=="Launcher preview")previewButtons[photoID]=rect;
        else if(name=="Weapon launcher")runtimeButtons[photoID]=rect;
    }
    return clicked;
}
void SetTooltip(const char* format,...) {
    char text[4096];va_list args;va_start(args,format);std::vsnprintf(text,sizeof(text),format,args);va_end(args);
    tooltipText=text;ImGui::SetTooltip("%s",text);
}
void TextUnformatted(const char* text,const char* end=nullptr) {
    if(ImGui::GetCurrentWindow()->Flags&ImGuiWindowFlags_Tooltip){tooltipText=text;tooltipPosition=ImGui::GetWindowPos();}
    ImGui::TextUnformatted(text,end);
}
bool CollapsingHeader(const char* label) {
    const bool result=ImGui::CollapsingHeader(label);optionsHeader={ImGui::GetItemRectMin(),ImGui::GetItemRectMax()};return result;
}
bool Checkbox(const char* label,bool* value) {
    const bool result=ImGui::Checkbox(label,value);
    if(std::string(label)=="Add missing equipment (launcher)")generationCheckbox={ImGui::GetItemRectMin(),ImGui::GetItemRectMax()};
    if(std::string(label)=="Replenish ammunition to 20 (launcher)")ammoCheckbox={ImGui::GetItemRectMin(),ImGui::GetItemRectMax()};
    return result;
}
struct ImDrawListManager {
    static void AddRect(ImDrawList* draw,ImVec2 a,ImVec2 b,unsigned color,float rounding,int flags,float thickness){
        if(color==0xFF30C8FF && !photoID.empty() && std::string(ImGui::GetCurrentWindow()->Name)=="Weapon launcher")highlighted.insert(photoID);
        draw->AddRect(a,b,color,rounding,flags,thickness);
    }
};
}
namespace Gallery {
Library library;std::vector<Preset> presets;
std::atomic<bool> active{true},captureAllowed{true};
std::atomic<unsigned> presetRevision{1},studioOpenSerial{1},bindingMode{},capturedBinding{},hotkey{66},keyboardModifiers{},autoKeyboard{},autoModifiers{},gamepadHotkey{32},autoGamepad{};
unsigned libraryRevision{};float uiZoom=1;
bool addMissing=false; // ordinary gallery preference, deliberately opposite to launcher default
std::atomic<bool> replenishWeaponAmmo{};
std::array<std::atomic<unsigned>,3> captureKeys{67,68,87},capturePads{32768,16384,64};
const char* Tr(const char* value){return value;}
std::string StatusText(const std::string& value){return value;}
std::string KeyLabel(unsigned value){return std::to_string(value);}
std::string PadLabel(unsigned value){return std::to_string(value);}
float UiPx(float value){return value;}
void ResetGalleryPadInput(const char*){}
void* LoadPortraitView(const std::string&){return nullptr;}
void DisposePortraitView(const std::string&){}
struct ScopedGalleryScale {ScopedGalleryScale(ImVec2,float){}};
namespace WeaponAssignment {
void Close(){}
std::vector<Preset> Catalog(){return presets;}
void UV(void*,float,float,ImVec2& a,ImVec2& b){a={0,0};b={1,1};}
void DrawWholePhoto(void*,ImVec2,float,float){}
}
namespace Launcher {
WeaponLauncherSettings settings;
std::atomic<bool> opened{},editor{},hasSelection{},closeRequested{};
std::atomic<bool> padMode{};
std::atomic<unsigned> binding{},captured{},capturedMods{},padEvents{};
std::mutex messageMutex,requestMutex;std::string message,requestedPhoto;
bool writable=true;std::uint64_t dirty{};
void PublishKeys(){}void SaveIfDue(bool=false){}
void Message(const std::string& value){message=value;}
}
#include "WeaponLauncherUI.inc"
}
void Check(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
void Frame() {
    Gallery::Launcher::NewFrame();catalogButtons.clear();previewButtons.clear();runtimeButtons.clear();tooltipText.clear();highlighted.clear();
    ImGui::NewFrame();if(playFrame)Gallery::Launcher::RenderWindow();else Gallery::Launcher::RenderEditor();ImGui::Render();
}
void DragPhoto(const std::string& photo,ImVec2 target,bool placed=false) {
    Frame();const auto& buttons=placed?previewButtons:catalogButtons;Check(buttons.contains(photo),"drag source must be visible");
    auto& io=ImGui::GetIO();const auto source=buttons.at(photo).GetCenter();
    io.AddMousePosEvent(source.x,source.y);Frame();io.AddMouseButtonEvent(0,true);Frame();
    io.AddMousePosEvent(source.x+30,source.y+30);Frame();
    io.AddMousePosEvent(target.x,target.y);Frame();Frame();
    io.AddMouseButtonEvent(0,false);Frame();Frame();
}
int main(){try {
    using namespace Gallery;ImGui::CreateContext();auto& io=ImGui::GetIO();
    io.IniFilename=nullptr;io.LogFilename=nullptr;io.DisplaySize={2560,1440};io.DeltaTime=1.f/60;
    unsigned char* pixels;int width,height;io.Fonts->GetTexDataAsRGBA32(&pixels,&width,&height);
    for(int i=0;i<12;++i){Preset p;p.photo="weapon-"+std::to_string(i)+".png";p.name=p.photo;p.weapons=true;
        Item right;right.hand="right";right.name="Sword "+std::to_string(i);Item left;left.hand="left";left.name="Shield "+std::to_string(i);p.items={right,left};presets.push_back(p);}
    Launcher::settings.optionsOpen=false;Launcher::settings.catalogColumns=5;
    for(int i=0;i<4;++i)LauncherInsert(Launcher::settings,presets[i].photo);
    Launcher::BeginEditor();Frame();Frame();
    // Drop into empty space beyond the grid, outside every photo/button.
    const ImVec2 background{io.DisplaySize.x*.965f,io.DisplaySize.y*.73f};
    DragPhoto(presets[4].photo,background);
    Check(Launcher::settings.photos.size()==5,"fifth photo must append on background drop");
    for(int i=5;i<10;++i){const auto before=Launcher::settings.photos.size();DragPhoto(presets[i].photo,background);Check(Launcher::settings.photos.size()==before+1,"later photo background drops must work");}
    Check(Launcher::settings.photos.size()==10,"no four-item drag limit");
    Frame();DragPhoto(presets[7].photo,previewButtons.at(presets[0].photo).GetCenter());
    Check(Launcher::settings.photos.size()==10 && Launcher::settings.photos.front()==presets[7].photo,"photo reorder must beat full-window append target");
    Frame();DragPhoto(presets[7].photo,previewButtons.at(presets[1].photo).GetCenter(),true);
    Check(Launcher::settings.photos.size()==10,"placed-photo reorder retains all registrations");
    Frame();const auto beforeRemoval=Launcher::settings.photos;
    DragPhoto(presets[0].photo,catalogButtons.at(presets[1].photo).GetCenter(),true);
    auto expectedRemoval=beforeRemoval;std::erase(expectedRemoval,presets[0].photo);
    Check(Launcher::settings.photos==expectedRemoval,"returning placed photo to catalog removes only that registration");
    Check(presets.size()==12 && Launcher::catalog.size()==12,"return drop preserves original weapon presets");
    DragPhoto(presets[0].photo,background);
    Check(Launcher::settings.photos.size()==10,"returned weapon can be registered again");
    const auto unchanged=Launcher::settings.photos;
    DragPhoto(presets[0].photo,catalogButtons.at(presets[1].photo).GetCenter());
    Check(Launcher::settings.photos==unchanged,"catalog-to-catalog drop must not remove a registration");
    Frame();const auto lastRow=catalogButtons.at(presets[11].photo);
    const ImVec2 catalogBlank{lastRow.Max.x+lastRow.GetWidth(),lastRow.GetCenter().y};
    DragPhoto(presets[2].photo,catalogBlank,true);
    Check(Launcher::settings.photos.size()==9 && std::find(Launcher::settings.photos.begin(),Launcher::settings.photos.end(),presets[2].photo)==Launcher::settings.photos.end(),"blank catalog area accepts return drops");
    DragPhoto(presets[2].photo,background);
    Check(Launcher::settings.photos.size()==10,"blank-area removal also permits re-registration");
    Frame();const auto rightWidth=previewButtons.at(presets[0].photo).GetWidth();const auto leftWidth=catalogButtons.at(presets[0].photo).GetWidth();
    Launcher::settings.catalogColumns=8;Frame();Frame();
    Check(catalogButtons.at(presets[0].photo).GetWidth()<leftWidth,"catalog columns must shrink left thumbnails");
    Check(std::abs(previewButtons.at(presets[0].photo).GetWidth()-rightWidth)<.1f,"left columns must leave launcher cell size unchanged");
    const float collapsedTop=catalogButtons.at(presets[0].photo).Min.y;
    const auto point=optionsHeader.GetCenter();io.AddMousePosEvent(point.x,point.y);Frame();io.AddMouseButtonEvent(0,true);Frame();io.AddMouseButtonEvent(0,false);Frame();Frame();
    Check(Launcher::settings.optionsOpen,"settings header must expand by click");
    Check(catalogButtons.at(presets[0].photo).Min.y>collapsedTop,"collapsing settings must free catalog space");
    Check(Launcher::settings.addMissing && !addMissing,"launcher generation default must be independent from gallery");
    const auto toggle=generationCheckbox.GetCenter();io.AddMousePosEvent(toggle.x,toggle.y);Frame();io.AddMouseButtonEvent(0,true);Frame();io.AddMouseButtonEvent(0,false);Frame();Frame();
    Check(!Launcher::settings.addMissing && !addMissing,"launcher checkbox must change its own preference only");
    addMissing=true;Frame();Check(!Launcher::settings.addMissing,"gallery setting must not override launcher choice");
    io.AddMouseButtonEvent(0,true);Frame();io.AddMouseButtonEvent(0,false);Frame();Frame();
    Check(Launcher::settings.addMissing && addMissing,"launcher can be enabled independently");
    Check(!Launcher::settings.replenishAmmo && !replenishWeaponAmmo,"both ammunition options default OFF");
    const auto ammo=ammoCheckbox.GetCenter();io.AddMousePosEvent(ammo.x,ammo.y);Frame();io.AddMouseButtonEvent(0,true);Frame();io.AddMouseButtonEvent(0,false);Frame();Frame();
    Check(Launcher::settings.replenishAmmo && !replenishWeaponAmmo,"launcher ammunition must enable independently");
    replenishWeaponAmmo=true;io.AddMouseButtonEvent(0,true);Frame();io.AddMouseButtonEvent(0,false);Frame();Frame();
    Check(!Launcher::settings.replenishAmmo && replenishWeaponAmmo,"normal ammo option must not override launcher OFF");
    for(unsigned value:{4096u,8192u,1u,2u,4u,8u,32768u}) {
        Launcher::captured=(2u<<16)|value;Launcher::ProcessBinding();Check(Launcher::settings.pad==value,"free face/direction/capture buttons must bind");
    }
    Check(Launcher::PadConflict(32),"existing global gallery opener keeps priority");
    Launcher::editor=false;active=false;Launcher::opened=true;Launcher::padMode=true;playFrame=true;
    Frame();Frame();Frame();
    auto* game=ImGui::FindWindowByName("Weapon launcher");Check(game && (game->Flags&ImGuiWindowFlags_NoTitleBar),"game launcher must be titleless");
    Check(tooltipText=="Sword 7\nShield 7","pad popup must show weapon names only in right-left order");
    Check(tooltipPosition.y>=runtimeButtons.at(presets[7].photo).Max.y,"focus tooltip should be below its photo when space permits");
    const auto mouse=runtimeButtons.at(presets[1].photo).GetCenter();io.AddMousePosEvent(mouse.x,mouse.y);Frame();
    Check(tooltipText=="Sword 1\nShield 1","mouse popup must omit title and hand labels");
    Check(highlighted==std::set<std::string>{presets[1].photo},"mouse hover must move the only frame immediately");
    Check(Launcher::requestedPhoto.empty(),"hovering must not equip a weapon");
    Launcher::settings.showWeaponNames=false;Frame();Frame();Check(tooltipText.empty(),"mouse popup can be disabled");
    Launcher::padMode=true;Frame();Check(tooltipText.empty(),"pad popup can be disabled");
    Launcher::settings.showWeaponNames=true;
    {auto one=presets[1];one.items.pop_back();Check(Launcher::Details(one)=="Sword 1","empty left hand must add no placeholder");
     one.items.clear();Check(Launcher::Details(one).empty(),"empty set must have no names popup");}
    // Model the framework's callback-before-translation ordering: only events
    // that our policy leaves unconsumed can reach Dear ImGui.
    if(!LauncherConsumesOpenInput(true))io.AddMouseButtonEvent(0,true);Frame();
    if(!LauncherConsumesOpenInput(true))io.AddMouseButtonEvent(0,false);Frame();Frame();
    Check(Launcher::requestedPhoto==presets[1].photo,"mouse click must queue weapon selection");
    io.AddMousePosEvent(10,10);Frame();io.AddMouseButtonEvent(0,true);Frame();
    Check(Launcher::closeRequested,"outside click must close the launcher");io.AddMouseButtonEvent(0,false);Frame();
    ImGui::DestroyContext();std::cout<<"Launcher editor background drops, independent catalog sizing and folding passed\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
