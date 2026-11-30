// Render and interact with the real launcher editor, without Skyrim or GPU textures.
#define NOMINMAX
#include "imgui.h"
#include "imgui_internal.h"
#include "Presets.h"
#include "WeaponLauncherSettings.h"
#include "LauncherCatalogFilter.h"
#include "LauncherSpellIcon.h"
#include "HotkeyChord.h"
#include "UiScale.h"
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
std::string editorHelpText;
std::string tooltipText;ImVec2 tooltipPosition;bool playFrame{};
std::set<std::string> highlighted;
std::vector<ImRect> spellIconRects;
unsigned spellIconBackgrounds{};
std::vector<unsigned> spellIconColors;
std::vector<ImTextureID> spellIconTextures;
ImRect optionsHeader;
ImRect generationCheckbox;
ImRect ammoCheckbox;
ImRect clearSpellCheckbox;
std::map<std::string,ImRect> bindingRects,pageButtons,pageMenus;
std::vector<ImRect> subRects;
std::vector<ImRect> clearSubRects;std::vector<ImGuiID> clearSubIDs;
std::map<std::string,float> backgroundAlpha;float pendingBackgroundAlpha=-1.f;
namespace UI {
using namespace ImGui;
using ::ImVec2;using ::ImGuiCond_Always;using ::ImGuiCol_Button;using ::ImGuiStyleVar_FramePadding;
using ::ImGuiWindowFlags_NoCollapse;using ::ImGuiWindowFlags_NoNavInputs;using ::ImGuiWindowFlags_NoResize;using ::ImGuiWindowFlags_NoMove;
using ::ImGuiWindowFlags_NoTitleBar;
using ::ImGuiWindowFlags_AlwaysAutoResize;
using ::ImGuiCond_Appearing;using ::ImGuiPopupFlags_AnyPopupId;
using ::ImGuiKey_GamepadL1;using ::ImGuiKey_GamepadR1;
ImGuiIO* GetIO(){return &ImGui::GetIO();}
ImGuiStyle* GetStyle(){return &ImGui::GetStyle();}
void PushID(const char* id){photoID=id;ImGui::PushID(id);}
void PopID(){ImGui::PopID();photoID.clear();}
void SetNextWindowBgAlpha(float alpha){pendingBackgroundAlpha=alpha;ImGui::SetNextWindowBgAlpha(alpha);}
bool Begin(const char* name,bool* open=nullptr,ImGuiWindowFlags flags=0){
    backgroundAlpha[name]=pendingBackgroundAlpha<0.f?ImGui::GetStyle().Colors[ImGuiCol_WindowBg].w:pendingBackgroundAlpha;
    pendingBackgroundAlpha=-1.f;return ImGui::Begin(name,open,flags);
}
bool Button(const char* text,ImVec2 size={0,0}) {
    const bool clicked=ImGui::Button(text,size);
    const std::string label=text;
    if(label.starts_with("Page ") || label=="+ Add page" || label=="<##launcherPreviousPage" || label==">##launcherNextPage")pageButtons[label]={ImGui::GetItemRectMin(),ImGui::GetItemRectMax()};
    if(std::string(ImGui::GetCurrentWindow()->Name)=="Weapon launcher settings") {
        const ImRect rect{ImGui::GetItemRectMin(),ImGui::GetItemRectMax()};bindingRects[text]=rect;
        if(std::string(text).starts_with("Subkey: "))subRects.push_back(rect);
        if(std::string(text)=="Clear subkey"){clearSubRects.push_back(rect);clearSubIDs.push_back(ImGui::GetItemID());}
    }
    if(!photoID.empty()) {
        const ImRect rect{ImGui::GetItemRectMin(),ImGui::GetItemRectMax()};
        const std::string name=ImGui::GetCurrentWindow()->Name;
        if(name.find("Launcher weapon catalog")!=std::string::npos)catalogButtons[photoID]=rect;
        else if(name=="Launcher preview")previewButtons[photoID]=rect;
        else if(name=="Weapon launcher")runtimeButtons[photoID]=rect;
        else if(name.find("Launcher page content")!=std::string::npos){if(playFrame)runtimeButtons[photoID]=rect;else previewButtons[photoID]=rect;}
    }
    return clicked;
}
bool MenuItem(const char* label,const char* shortcut=nullptr,bool selected=false,bool enabled=true) {
    const bool result=ImGui::MenuItem(label,shortcut,selected,enabled);pageMenus[label]={ImGui::GetItemRectMin(),ImGui::GetItemRectMax()};return result;
}
void SetTooltip(const char* format,...) {
    char text[4096];va_list args;va_start(args,format);std::vsnprintf(text,sizeof(text),format,args);va_end(args);
    tooltipText=text;ImGui::SetTooltip("%s",text);
}
void TextWrapped(const char* format,...) {
    char text[8192];va_list args;va_start(args,format);std::vsnprintf(text,sizeof(text),format,args);va_end(args);
    if(ImGui::GetCurrentWindow()->Flags&ImGuiWindowFlags_Popup)editorHelpText+=text;
    ImGui::TextWrapped("%s",text);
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
    if(std::string(label)=="Unequip spells outside the weapon set")clearSpellCheckbox={ImGui::GetItemRectMin(),ImGui::GetItemRectMax()};
    return result;
}
struct ImDrawListManager {
    static void AddRectFilled(ImDrawList* draw,ImVec2 a,ImVec2 b,unsigned color,float rounding,int flags){++spellIconBackgrounds;draw->AddRectFilled(a,b,color,rounding,flags);}
    static void AddImage(ImDrawList* draw,ImTextureID texture,ImVec2 a,ImVec2 b,ImVec2 uv0,ImVec2 uv1,unsigned color){spellIconRects.push_back({a,b});spellIconColors.push_back(color);spellIconTextures.push_back(texture);draw->AddImage(texture,a,b,uv0,uv1,color);}

    static void AddRect(ImDrawList* draw,ImVec2 a,ImVec2 b,unsigned color,float rounding,int flags,float thickness){
        if(color==0xFF30C8FF && !photoID.empty() && (std::string(ImGui::GetCurrentWindow()->Name)=="Weapon launcher" || std::string(ImGui::GetCurrentWindow()->Name).find("Launcher page content")!=std::string::npos))highlighted.insert(photoID);
        draw->AddRect(a,b,color,rounding,flags,thickness);
    }
};
}
namespace Gallery {
Library library;std::vector<Preset> presets;
std::atomic<bool> active{true},captureAllowed{true};
std::atomic<unsigned> presetRevision{1},studioOpenSerial{1},bindingMode{},capturedBinding{},hotkey{66},keyboardModifiers{},autoKeyboard{},autoModifiers{},gamepadHotkey{32},autoGamepad{};
unsigned libraryRevision{};float uiZoom=1,uiBackgroundOpacity=-1.f;
bool addMissing=false; // ordinary gallery preference, deliberately opposite to launcher default
std::atomic<bool> replenishWeaponAmmo{};
std::atomic<bool> clearUnspecifiedSpells{true};
unsigned savedStudioSettings{};void SaveSettingsIfDue(bool){++savedStudioSettings;}
std::array<std::atomic<unsigned>,2> keyboardSubkeys{},gamepadSubkeys{};
std::array<std::atomic<unsigned>,3> captureKeys{67,68,87},capturePads{32768,16384,64};
bool PadPressed(ImGuiKey key,bool repeat=false){return ImGui::IsKeyPressed(key,repeat);}
const char* Tr(const char* value){return value;}
std::string StatusText(const std::string& value){return value;}
std::string KeyLabel(unsigned value){return std::to_string(value);}
std::string PadLabel(unsigned value){return std::to_string(value);}
float UiPx(float value){return value;}
void ResetGalleryPadInput(const char*){}
unsigned iconResolves{};
bool iconAvailable=true;
LauncherSpellIconInfo ResolveLauncherSpellIcon(const Item& item){++iconResolves;return {item.localID==1 || item.localID==2?LauncherSpellIcon::Restoration:LauncherSpellIcon::None,item.localID==2};}
bool SpellIconAssetExists(const std::string& path){return iconAvailable && path.starts_with("Data/Interface/PNGIconInjector/base/");}
void* LoadPortraitView(const std::string& path){
    if(!iconAvailable)return nullptr;
    for(unsigned i=1;i<=10;++i)if(path==PNGIIStandardIconPath(static_cast<LauncherSpellIcon>(i),SpellIconAssetExists))return reinterpret_cast<void*>(100+i);
    return nullptr;
}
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
std::atomic<unsigned> binding{},captured{},capturedMods{},padEvents{},pageCount{1};
std::mutex messageMutex,requestMutex;std::string message,requestedPhoto;
bool writable=true;std::uint64_t dirty{};
bool KeyConflict(unsigned,unsigned,unsigned=0);bool PadConflict(unsigned,unsigned=0);
void PublishKeys(){}void SaveIfDue(bool=false){}
void Message(const std::string& value){message=value;}
}
#include "VoiceIconUI.inc"
#include "WeaponLauncherUI.inc"
}
void Check(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
void Frame() {
    editorHelpText.clear();pageButtons.clear();pageMenus.clear();bindingRects.clear();subRects.clear();clearSubRects.clear();clearSubIDs.clear();backgroundAlpha.clear();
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
    // Model the framework input backend, including Escape popup navigation.
    io.BackendFlags|=ImGuiBackendFlags_HasGamepad;
    io.ConfigFlags|=ImGuiConfigFlags_NavEnableKeyboard;
    io.IniFilename=nullptr;io.LogFilename=nullptr;io.DisplaySize={2560,1440};io.DeltaTime=1.f/60;
    unsigned char* pixels;int width,height;io.Fonts->GetTexDataAsRGBA32(&pixels,&width,&height);
    for(int i=0;i<12;++i){Preset p;p.photo="weapon-"+std::to_string(i)+".png";p.name=p.photo;p.weapons=true;
        Item right;right.hand="right";right.name="Sword "+std::to_string(i);Item left;left.hand="left";left.name="Shield "+std::to_string(i);p.items={right,left};if(i==1 || i==7){Item ammo;ammo.kind="ammo";ammo.name="Bolts "+std::to_string(i);p.items.push_back(ammo);}presets.push_back(p);}
    Launcher::settings.optionsOpen=false;Launcher::settings.catalogColumns=5;
    for(int i=0;i<4;++i)LauncherInsert(Launcher::settings,presets[i].photo);
    Launcher::BeginEditor();Frame();Frame();
    {
        const float originalOpacity=Launcher::settings.opacity;
        uiBackgroundOpacity=.91f;Launcher::settings.opacity=.23f;Frame();
        Check(std::abs(backgroundAlpha.at("Weapon launcher settings")-.91f)<.001f,"editor follows main background preference");
        Check(std::abs(backgroundAlpha.at("Launcher preview")-.23f)<.001f,"preview keeps independent launcher opacity");
        uiBackgroundOpacity=0.f;Frame();Check(backgroundAlpha.at("Weapon launcher settings")==0.f,"main fully transparent preference propagates");
        uiBackgroundOpacity=-1.f;Frame();Check(std::abs(backgroundAlpha.at("Weapon launcher settings")-ImGui::GetStyle().Colors[ImGuiCol_WindowBg].w)<.001f,"main reset restores editor theme background");
        Check(std::abs(backgroundAlpha.at("Launcher preview")-.23f)<.001f,"main opacity does not overwrite launcher setting");
        Launcher::settings.opacity=originalOpacity;
    }
    {
        const auto originalLibrary=library;
        const auto originalSettings=Launcher::settings;
        library.categories={{"normal","Clothes",false,false},{"accessory","Jewelry",true,false},
            {"fire","Fire",false,true},{"ice","Ice",false,true},{"empty","Empty",false,true}};
        library.labels[presets[0].photo].categories={"fire"};
        library.labels[presets[2].photo].categories={"fire","ice"};
        library.labels[presets[3].photo].categories={"ice"};++libraryRevision;
        const auto click=[&](ImVec2 point){io.AddMousePosEvent(point.x,point.y);Frame();io.AddMouseButtonEvent(0,true);Frame();io.AddMouseButtonEvent(0,false);Frame();Frame();};
        const auto shoulder=[&](ImGuiKey key){io.AddKeyEvent(key,true);Frame();io.AddKeyEvent(key,false);Frame();Frame();};
        Frame();Frame();
        Check(bindingRects.contains("Weapons") && bindingRects.contains("Fire") && bindingRects.contains("Ice"),"editor exposes all weapons and custom weapon tabs");
        Check(!bindingRects.contains("Clothes") && !bindingRects.contains("Jewelry"),"normal and accessory tabs are excluded");
        Check(catalogButtons.size()==12,"all weapons includes uncategorized photos");
        Check(editorHelpText.empty(),"detailed instructions are initially hidden");
        click(bindingRects.at("Fire").GetCenter());
        Check(Launcher::catalogCategory=="fire" && catalogButtons.size()==2 && catalogButtons.contains(presets[0].photo) && catalogButtons.contains(presets[2].photo),"tab click filters actual catalog photos by saved memberships");
        Check(previewButtons.size()==4 && Launcher::settings.photos==originalSettings.photos && Launcher::settings.activePage==originalSettings.activePage,"catalog filtering does not alter the placed preview or launcher page");
        shoulder(ImGuiKey_GamepadR1);
        Check(Launcher::catalogCategory=="ice" && catalogButtons.size()==2 && catalogButtons.contains(presets[3].photo),"RB advances only the left catalog tab");
        shoulder(ImGuiKey_GamepadR1);Check(Launcher::catalogCategory=="empty" && catalogButtons.empty(),"empty tab has no unrelated photos");
        shoulder(ImGuiKey_GamepadR1);Check(Launcher::catalogCategory=="#weapons" && catalogButtons.size()==12,"RB wraps through weapon tabs to all weapons");
        shoulder(ImGuiKey_GamepadL1);Check(Launcher::catalogCategory=="empty","LB wraps back to the last tab");
        click(bindingRects.at("?##launcherEditorHelp").GetCenter());
        Check(editorHelpText.find("right-click or drag back")!=std::string::npos && editorHelpText.find("LB/RB (L/R)")!=std::string::npos,"help button opens the existing instructions plus tab/shortcut guidance");
        shoulder(ImGuiKey_GamepadR1);Check(Launcher::catalogCategory=="empty","help popup blocks shoulder tab navigation");
        io.AddKeyEvent(ImGuiKey_Escape,true);Frame();io.AddKeyEvent(ImGuiKey_Escape,false);Frame();Frame();
        Launcher::binding=2;shoulder(ImGuiKey_GamepadR1);Check(Launcher::catalogCategory=="empty","binding capture blocks tab navigation");Launcher::binding=0;
        library.categories.pop_back();++libraryRevision;Frame();Frame();
        Check(Launcher::catalogCategory=="#weapons" && catalogButtons.size()==12,"removed selected tab falls back to all weapons");
        auto deleted=presets[0];library.labels[deleted.photo].deleted=true;
        Check(!LauncherCatalogContains(library,"#weapons",deleted) && !LauncherCatalogContains(library,"fire",deleted),"deleted photos remain excluded");
        auto ordinary=presets[0];ordinary.weapons=false;Check(!LauncherCatalogContains(library,"fire",ordinary),"wrong-scope membership cannot expose clothing");
        library=originalLibrary;++libraryRevision;Launcher::catalogCategory="#weapons";Frame();Frame();
    }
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
    {
        const auto original=Launcher::settings;
        Launcher::settings.key=30;Launcher::settings.keySub=31;Launcher::settings.pad=16384;Launcher::settings.padSub=8192;Frame();Frame();
        Check(clearSubRects.size()==2 && clearSubIDs[0]!=clearSubIDs[1],"same visible clear labels must have independent IDs");
        const auto prefixed=[&](const char* prefix){for(const auto& [name,rect]:bindingRects)if(name.starts_with(prefix))return rect;throw std::runtime_error("missing binding control");};
        Check(subRects.size()==2,"both devices use short Subkey labels");
        const auto key=prefixed("Keyboard: "),keySub=subRects[0],pad=prefixed("Gamepad: "),padSub=subRects[1];
        Check(bindingRects.contains("Keyboard: "+KeyLabel(30)),"keyboard primary label excludes its subkey");
        Check(bindingRects.contains("Gamepad: "+PadLabel(16384)),"gamepad primary label excludes its subkey");
        Check(keySub.Min.x-bindingRects.at("Disable keyboard").Max.x>ImGui::GetStyle().ItemSpacing.x*2.f,"keyboard groups have extra spacing");
        Check(padSub.Min.x-bindingRects.at("Disable gamepad").Max.x>ImGui::GetStyle().ItemSpacing.x*2.f,"gamepad groups have extra spacing");
        Check(key.Min.y==keySub.Min.y && key.Min.y==bindingRects.at("Disable keyboard").Min.y && key.Min.y==clearSubRects[0].Min.y,"keyboard controls share one row");
        Check(pad.Min.y==padSub.Min.y && pad.Min.y==bindingRects.at("Disable gamepad").Min.y && pad.Min.y==clearSubRects[1].Min.y && pad.Min.y>key.Min.y,"gamepad controls share the next row");
        const auto click=[&](ImVec2 point){io.AddMousePosEvent(point.x,point.y);Frame();io.AddMouseButtonEvent(0,true);Frame();io.AddMouseButtonEvent(0,false);Frame();Frame();};
        {const auto saved=savedStudioSettings;const bool old=clearUnspecifiedSpells;
         click(clearSpellCheckbox.GetCenter());Check(clearUnspecifiedSpells!=old && savedStudioSettings==saved+1,"launcher clear-spell checkbox changes and persists shared setting");
         click(clearSpellCheckbox.GetCenter());Check(clearUnspecifiedSpells==old,"launcher checkbox can restore setting");}

        click(clearSubRects[0].GetCenter());Check(!Launcher::settings.keySub && Launcher::settings.padSub==8192,"keyboard clear affects keyboard subkey only");
        click(clearSubRects[1].GetCenter());Check(!Launcher::settings.padSub && Launcher::settings.pad==16384 && Launcher::settings.key==30,"gamepad clear keeps primary bindings");
        Launcher::settings=original;Frame();Frame();
    }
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
    gamepadHotkey=8192;
    Check(!Launcher::PadConflict(16384,8192),"Gallery B binding is valid as a launcher subkey");
    Check(!Launcher::PadConflict(8192,16384),"same primary with a different subkey is distinct");
    Check(Launcher::PadConflict(8192,0),"identical primary and subkey remains conflicting");
    {
        const auto original=Launcher::settings;
        Launcher::settings.pad=16384;Launcher::settings.padSub=0;
        Launcher::captured=(4u<<16)|8192u;Launcher::ProcessBinding();
        Check(Launcher::settings.padSub==8192 && Launcher::settings.pad==16384,"real binding handler accepts menu B as launcher subkey");
        Launcher::captured=(2u<<16)|8192u;Launcher::ProcessBinding();
        Check(Launcher::settings.pad==16384,"binding cannot use the same key for both roles");
        Launcher::settings.key=30;Launcher::settings.modifiers=0;
        Launcher::captured=(3u<<16)|66u;Launcher::ProcessBinding();
        Check(Launcher::settings.keySub==66 && Launcher::settings.key==30,"menu keyboard key can be a launcher subkey");
        Launcher::settings=original;
    }
    gamepadHotkey=32;
    Check(Launcher::PadConflict(32),"existing global gallery opener keeps priority");
    Launcher::editor=false;active=false;Launcher::opened=true;Launcher::padMode=true;playFrame=true;
    Frame();Frame();Frame();
    auto* game=ImGui::FindWindowByName("Weapon launcher");Check(game && (game->Flags&ImGuiWindowFlags_NoTitleBar),"game launcher must be titleless");
    Check(tooltipText=="Sword 7\nShield 7\nBolts 7","pad popup must show weapon names only in right-left order");
    Check(tooltipPosition.y>=runtimeButtons.at(presets[7].photo).Max.y,"focus tooltip should be below its photo when space permits");
    const auto mouse=runtimeButtons.at(presets[1].photo).GetCenter();io.AddMousePosEvent(mouse.x,mouse.y);Frame();
    Check(tooltipText=="Sword 1\nShield 1\nBolts 1","mouse popup must omit title and hand labels");
    Check(highlighted==std::set<std::string>{presets[1].photo},"mouse hover must move the only frame immediately");
    Check(Launcher::requestedPhoto.empty(),"hovering must not equip a weapon");
    Launcher::settings.showWeaponNames=false;Frame();Frame();Check(tooltipText.empty(),"mouse popup can be disabled");
    Launcher::padMode=true;Frame();Check(tooltipText.empty(),"pad popup can be disabled");
    Launcher::settings.showWeaponNames=true;
    {auto one=presets[1];one.items.resize(1);Check(Launcher::Details(one)=="Sword 1","empty left hand and ammo add no placeholders");
     Item ammo;ammo.kind="ammo";ammo.name="Registered arrows";
     one.items.push_back(ammo);Check(Launcher::Details(one)=="Sword 1\nRegistered arrows","right weapon and ammunition have separate lines");
     one.items={ammo};Check(Launcher::Details(one)=="Registered arrows","ammo-only details have no blank prefix");
     ammo.hand="right";one.items={ammo,presets[1].items[1],presets[1].items[0]};
     Check(Launcher::Details(one)=="Sword 1\nShield 1\nRegistered arrows","ammo classification takes priority and ordering ignores source order");
     one.items[2].kind="spell";one.items[2].name="Flames";
     one.shout=Item{"Skyrim.esm",0x13E07,"Unrelenting Force","shout",""};
     Check(Launcher::Details(one).ends_with("Registered arrows\nUnrelenting Force"),"registered shout follows ammunition in launcher popup");
     one.items.clear();Check(Launcher::Details(one)=="Unrelenting Force","shout-only popup has no blank lines");
     one.shout=Item{"Skyrim.esm",0xABC,"Battle Cry","power",""};
     Check(Launcher::Details(one)=="Battle Cry","power-only popup displays registered name");
     one.items={presets[1].items[0]};
     Check(Launcher::Details(one)=="Sword 1\nBattle Cry","registered power name follows hand contents");
     one.shout.reset();one.items={presets[1].items[0],presets[1].items[1]};
     Check(Launcher::Details(one)=="Sword 1\nShield 1","sets without ammo keep their existing display");
     one.items.clear();Check(Launcher::Details(one).empty(),"empty set must have no names popup");}
    // Model the framework's callback-before-translation ordering: only events
    // that our policy leaves unconsumed can reach Dear ImGui.
    if(!LauncherConsumesOpenInput(true))io.AddMouseButtonEvent(0,true);Frame();
    if(!LauncherConsumesOpenInput(true))io.AddMouseButtonEvent(0,false);Frame();Frame();
    Check(Launcher::requestedPhoto==presets[1].photo,"mouse click must queue weapon selection");
    io.AddMousePosEvent(10,10);Frame();io.AddMouseButtonEvent(0,true);Frame();
    Check(Launcher::closeRequested,"outside click must close the launcher");io.AddMouseButtonEvent(0,false);Frame();
    {
        playFrame=false;Launcher::opened=false;active=true;Launcher::editor=true;Launcher::closeRequested=false;Launcher::requestedPhoto.clear();
        Launcher::settings={};Launcher::settings.optionsOpen=false;LauncherInsert(Launcher::settings,presets[0].photo);Launcher::positionRequested=true;
        Frame();Frame();
        Check(pageButtons.contains("Page 1") && pageButtons.contains("+ Add page"),"one-page editor must expose the page feature");
        const auto click=[&](ImVec2 point){io.AddMousePosEvent(point.x,point.y);Frame();io.AddMouseButtonEvent(0,true);Frame();io.AddMouseButtonEvent(0,false);Frame();Frame();};
        click(pageButtons.at("+ Add page").GetCenter());
        Check(LauncherPageCount(Launcher::settings)==2 && Launcher::settings.activePage==1 && previewButtons.empty(),"add page selects an empty independent page");
        click(catalogButtons.at(presets[1].photo).GetCenter());
        Check(LauncherPhotos(Launcher::settings)==std::vector<std::string>{presets[1].photo} && Launcher::settings.photos==std::vector<std::string>{presets[0].photo},"catalog clicks add only to the active page");
        click(pageButtons.at("Page 1").GetCenter());
        Check(Launcher::settings.activePage==0 && previewButtons.contains(presets[0].photo) && !previewButtons.contains(presets[1].photo),"editor tab click switches the right preview");
        auto tab=pageButtons.at("Page 1").GetCenter();io.AddMousePosEvent(tab.x,tab.y);Frame();io.AddMouseButtonEvent(1,true);Frame();io.AddMouseButtonEvent(1,false);Frame();Frame();
        Check(pageMenus.contains("Rename page") && pageMenus.contains("Create page") && pageMenus.contains("Delete page"),"page context menu offers all three actions");
        io.AddKeyEvent(ImGuiKey_Escape,true);Frame();io.AddKeyEvent(ImGuiKey_Escape,false);Frame();Frame();
        playFrame=true;Launcher::opened=true;active=false;Launcher::lastOpen=false;Launcher::padMode=true;Frame();Frame();
        Check(pageButtons.contains("<##launcherPreviousPage") && pageButtons.contains(">##launcherNextPage"),"multi-page runtime exposes header arrows");
        Check(runtimeButtons.contains(presets[0].photo) && !runtimeButtons.contains(presets[1].photo),"runtime renders the selected page only");
        Launcher::padEvents=512|4096;Frame();Frame();
        Check(Launcher::settings.activePage==1 && Launcher::requestedPhoto.empty() && runtimeButtons.contains(presets[1].photo),"RB changes page without equipping even with a simultaneous confirm edge");
        Launcher::padEvents=512;Frame();Frame();Check(Launcher::settings.activePage==0,"RB wraps to the first page");
        Launcher::padEvents=256;Frame();Frame();Check(Launcher::settings.activePage==1,"LB wraps to the last page");
        click(pageButtons.at("<##launcherPreviousPage").GetCenter());
        Check(Launcher::settings.activePage==0 && Launcher::requestedPhoto.empty(),"mouse header arrow changes page without equipment command");
        Check(LauncherDeletePage(Launcher::settings,1),"remove second page");Launcher::PageChanged();Frame();Frame();
        Check(!pageButtons.contains("<##launcherPreviousPage") && !pageButtons.contains(">##launcherNextPage"),"runtime hides the header again with one page");
        Check(runtimeButtons.contains(presets[0].photo) && presets.size()==12,"deleting page keeps original preset catalog");
    }
    {
        // Exercise classification, actual overlay commands, caching and missing PNG fallback.
        using I=LauncherSpellIcon;using S=LauncherSpellSchool;using E=LauncherSpellElement;
        Check(LauncherChooseSpellIcon(S::Destruction,E::Fire)==I::Fire,"fire destruction");
        Check(LauncherChooseSpellIcon(S::Destruction,E::Frost)==I::Frost,"frost destruction");
        Check(LauncherChooseSpellIcon(S::Destruction,E::Shock)==I::Shock,"shock destruction");
        Check(LauncherChooseSpellIcon(S::Destruction,E::Unknown)==I::Destruction,"unknown element falls back to destruction");
        Check(LauncherChooseSpellIcon(S::Unknown,E::Fire)==I::Generic,"unknown school uses generic spell, without guessing an element");
        for(auto school:{S::Alteration,S::Illusion,S::Conjuration,S::Restoration}) {
            const auto icon=LauncherChooseSpellIcon(school,E::Unknown);
            Check(icon!=I::None && icon!=I::Generic && !LauncherSpellIconFile(icon).empty(),"each school has a real image");
            Check(LauncherChooseSpellIcon(school,E::Fire)==icon,"non-destruction uses its school, not incidental resistance");
        }
        Preset p;p.weapons=true;p.photo="icon-trial.png";
        Item magic;magic.kind="spell";magic.hand="right";magic.localID=1;p.items={magic};
        auto hands=LauncherSpellHands(p,ResolveLauncherSpellIcon);Check(hands[0]==I::None && hands[1]==I::Restoration,"right spell marks right only");
        p.items[0].hand="left";hands=LauncherSpellHands(p,ResolveLauncherSpellIcon);Check(hands[0]==I::Restoration && hands[1]==I::None,"left spell marks left only");
        p.items[0].localID=2;hands=LauncherSpellHands(p,ResolveLauncherSpellIcon);Check(hands[0]==I::Restoration && hands[1]==I::Restoration,"two-handed spell marks both hands");
        p.items[0].localID=3;hands=LauncherSpellHands(p,ResolveLauncherSpellIcon);Check(hands[0]==I::None && hands[1]==I::None,"unresolved form has no icon");
        p.items[0].localID=1;
        for(const auto* kind:{"weapon","ammo","shout","power"}){p.items[0].kind=kind;hands=LauncherSpellHands(p,ResolveLauncherSpellIcon);Check(hands[0]==I::None && hands[1]==I::None,"non-hand-spell entries do not receive spell icons");}
        p.items[0].kind="spell";p.items[0].hand="right";presets={p};++presetRevision;
        Launcher::RefreshCatalog();const auto resolved=iconResolves;
        const auto galleryHands=SpellIconUI::Hands(p);const auto resolvedGallery=iconResolves;
        Check(galleryHands[1]==I::Restoration,"main gallery resolves right-hand icon");
        SpellIconUI::Hands(p);Check(iconResolves==resolvedGallery,"main gallery caches hand icons between frames");
        Launcher::RefreshCatalog();Check(iconResolves==resolvedGallery,"unchanged catalog does not re-resolve spells each frame");
        const auto render=[&](std::array<I,2> icons,bool available,bool portrait=false) {
            Launcher::spellHands[p.photo]=icons;iconAvailable=available;
            spellIconRects.clear();spellIconBackgrounds=0;spellIconColors.clear();spellIconTextures.clear();
            ImGui::NewFrame();ImGui::SetNextWindowPos({10,10});ImGui::SetNextWindowSize({400,400});ImGui::Begin("Spell icon overlay trial");
            const auto a=ImGui::GetCursorScreenPos();Launcher::Photo(p,200.f,250.f,portrait,false,false);const auto b=ImGui::GetItemRectMax();
            const auto result=spellIconRects.size();Check(spellIconBackgrounds==result,"every icon has one background");
            unsigned count=0;
            for(unsigned hand=0;hand<2;++hand)if(available && icons[hand]!=I::None) {
                const auto& rect=spellIconRects.at(count);const float expected=hand?b.x-39.f:a.x+3.f;
                Check(std::abs(rect.Min.x-expected)<.01f && std::abs(rect.Min.y-(b.y-39.f))<.01f,"icon is inside the correct lower corner");
                Check(spellIconColors[count]==LauncherSpellIconColor(icons[hand]),"each hand uses its own tint");
                Check(spellIconTextures[count]==reinterpret_cast<void*>(100+static_cast<unsigned>(icons[hand])),"each hand loads the corresponding source image");++count;
            }
            ImGui::End();ImGui::Render();return result;
        };
        Check(render({I::None,I::None},true)==0,"no icon for empty hands");
        for(unsigned i=1;i<=9;++i){const auto icon=static_cast<I>(i);Check(render({icon,I::None},true)==1,"all nine icons draw on left");Check(render({I::None,icon},true,true)==1,"all nine icons draw on right in portrait mode");}
        Check(render({I::Fire,I::Shock},true)==2,"mixed elements retain independent shapes and colors");
        Check(spellIconColors==std::vector<unsigned>{0xFF3636C7,0xFF00ABEA},"red fire and yellow shock use correct ABGR packing");
        Check(LauncherSpellIconColor(I::Frost)==0xFFFFFB1F,"cyan frost uses correct ABGR packing");
        Check(render({I::Fire,I::Shock},false)==0,"missing images preserve photo selection");
        p.shout=Item{"Skyrim.esm",0x13E07,"Unrelenting Force","shout",""};
        Check(LauncherVoiceIcon(p)==I::Shout,"saved shout has its own glyph");
        const auto voiceRender=[&](bool available,float width=200.f) {
            Launcher::spellHands[p.photo]={I::Fire,I::Shock};iconAvailable=available;
            spellIconRects.clear();spellIconBackgrounds=0;spellIconColors.clear();spellIconTextures.clear();
            ImGui::NewFrame();ImGui::SetNextWindowPos({10,10});ImGui::SetNextWindowSize({400,400});ImGui::Begin("Voice overlay trial");
            Launcher::Photo(p,width,250,false,false,false);const auto b=ImGui::GetItemRectMax();
            if(available) {
                Check(spellIconRects.size()==3,"voice badge coexists with both hand icons");
                const auto& voice=spellIconRects.back();
                Check(voice.Max.y<spellIconRects[1].Min.y && voice.Min.x==spellIconRects[1].Min.x,"voice icon is above the right-hand badge without overlap");
                Check(voice.Max.x<b.x && voice.Min.y>b.y-100.f,"voice badge stays in photo corner");
                Check(spellIconTextures.back()==reinterpret_cast<void*>(100+static_cast<unsigned>(LauncherVoiceIcon(p))),"shout/power uses the correct texture");
            }else Check(spellIconRects.empty(),"missing voice PNG leaves selection available");
            ImGui::End();ImGui::Render();
        };
        voiceRender(true);voiceRender(true,24.f);voiceRender(false);
        p.shout->kind="power";Check(LauncherVoiceIcon(p)==I::Generic,"saved power uses power glyph");voiceRender(true);
        p.shout->kind="spell";Check(LauncherVoiceIcon(p)==I::None,"invalid voice metadata does not display a false badge");
        p.shout.reset();Check(LauncherVoiceIcon(p)==I::None,"existing sets without voice get no badge");

    }
    ImGui::DestroyContext();std::cout<<"Launcher editor background drops, independent catalog sizing and folding passed\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
