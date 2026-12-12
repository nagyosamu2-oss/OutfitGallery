#define NOMINMAX
#include "imgui.h"
#include "imgui_internal.h"
#include "PhotoLightingSession.h"
#include "PhotoBackdrop.h"
#include "PhotoScenePresets.h"
#include <atomic>
#include <cassert>
#include <numbers>
#include <string>
#include <vector>
ImRect lightPresetRect,lightRightRect,finePadRect,fineSliderRect,faceIconRect,masterCheck,mainCheck,faceCheck,facePanelRect;bool fineExpanded{};std::vector<ImRect> faceSwatches;
float lightingDividerY{}, strengthY{};
ImRect effectsButton,lightingClose,backdropHeader,backdropCheck,pinkBackdrop,blackBackdrop,whiteBackdrop,stoneBackdrop,customBackdrop,customSwatch,resetBackdrop;
ImRect backdropLightCheck,backdropLightStrength,backdropLightReset;bool backdropExpanded{};
ImRect backdropLightPreset[6],backdropPreset[9],backdropLightColour[4],presetNameField;std::map<std::string,ImRect> presetActions;
namespace UI {
using ::ImGuiTreeNodeFlags_AllowOverlap;using ::ImGuiCol_WindowBg;
using ::ImGuiStyleVar_ButtonTextAlign;
using ::ImGuiStyleVar_ItemSpacing;
using namespace ImGui;
using ::ImGuiCond_FirstUseEver;using ::ImGuiWindowFlags_AlwaysAutoResize;using ::ImGuiWindowFlags_NoCollapse;using ::ImGuiWindowFlags_NoFocusOnAppearing;using ::ImGuiWindowFlags_NoNavInputs;using ::ImGuiColorEditFlags_NoTooltip;using ::ImGuiColorEditFlags_NoInputs;using ::ImGuiColorEditFlags_NoOptions;using ::ImGuiColorEditFlags_NoAlpha;using ::ImDrawList;using ::ImU32;using ::ImVec2;using ::ImGuiCol_Header;using ::ImGuiCol_ButtonHovered;using ::ImGuiCol_ButtonActive;using ::ImGuiTreeNodeFlags_DefaultOpen;using ::ImGuiCol_Button;using ::ImGuiCol_Text;using ::ImGuiKey_MouseWheelY;
inline ImGuiIO* GetIO(){return &ImGui::GetIO();}
inline ImGuiStyle* GetStyle(){return &ImGui::GetStyle();}
inline void Separator() {
 ImGui::Separator();lightingDividerY=ImGui::GetItemRectMin().y;
}
inline bool Checkbox(const char* label,bool* value) {
 const bool result=ImGui::Checkbox(label,value);const ImRect rect{ImGui::GetItemRectMin(),ImGui::GetItemRectMax()};
 if(std::string(label)=="Lighting enabled")masterCheck=rect;
 if(std::string(label)=="Main light")mainCheck=rect;
 if(std::string(label)=="Face light")faceCheck=rect;
 if(std::string(label)=="Show backdrop")backdropCheck=rect;
 if(std::string(label)=="Backdrop light")backdropLightCheck=rect;
 return result;
}
inline bool Button(const char* label,ImVec2 size={}) {
 const bool result=ImGui::Button(label,size);
 presetActions[label]={ImGui::GetItemRectMin(),ImGui::GetItemRectMax()};
 for(unsigned i=0;i<9;++i)if(std::string(label)==std::to_string(i+1)+"##backdropPreset")backdropPreset[i]={ImGui::GetItemRectMin(),ImGui::GetItemRectMax()};
 if(std::string(label)=="Photo effects")effectsButton={ImGui::GetItemRectMin(),ImGui::GetItemRectMax()};
 if(std::string(label)=="X##closePhotoLightingTitle")lightingClose={ImGui::GetItemRectMin(),ImGui::GetItemRectMax()};
 if(std::string(label)=="Pink")pinkBackdrop={ImGui::GetItemRectMin(),ImGui::GetItemRectMax()};
 if(std::string(label)=="White")whiteBackdrop={ImGui::GetItemRectMin(),ImGui::GetItemRectMax()};
 if(std::string(label)=="Stone wall")stoneBackdrop={ImGui::GetItemRectMin(),ImGui::GetItemRectMax()};
 if(std::string(label)=="Custom colour" || (std::string(label)=="Custom" && std::string(ImGui::GetCurrentWindow()->Name)=="Lighting"))customBackdrop={ImGui::GetItemRectMin(),ImGui::GetItemRectMax()};
 if(std::string(label)=="Black")blackBackdrop={ImGui::GetItemRectMin(),ImGui::GetItemRectMax()};
 if(std::string(label)=="Reset backdrop placement")resetBackdrop={ImGui::GetItemRectMin(),ImGui::GetItemRectMax()};
 if(std::string(label)=="Reset backdrop light")backdropLightReset={ImGui::GetItemRectMin(),ImGui::GetItemRectMax()};
 if(std::string(ImGui::GetCurrentWindow()->Name).find("###ogBackdropLight")!=std::string::npos){
  const ImRect rect{ImGui::GetItemRectMin(),ImGui::GetItemRectMax()};
  if(std::string(label)=="1##backdropLightPreset")backdropLightPreset[0]=rect;
  for(unsigned i=0;i<6;++i)if(std::string(label)==std::to_string(i+1)+"##backdropLightPreset")backdropLightPreset[i]=rect;
  const char* labels[]{"White light","Warm light","Blue light","Custom"};
  for(int i=0;i<4;++i)if(std::string(label)==labels[i])backdropLightColour[i]=rect;
 }
 if(std::string(label)=="Studio white")lightPresetRect={ImGui::GetItemRectMin(),ImGui::GetItemRectMax()};
 return result;
}
inline bool InvisibleButton(const char* label,ImVec2 size,ImGuiButtonFlags flags=0) {
 const bool result=ImGui::InvisibleButton(label,size,flags);
 if(std::string(label)=="##photoLightDirection" && ImGui::GetItemRectMin().x>lightRightRect.Min.x)lightRightRect={ImGui::GetItemRectMin(),ImGui::GetItemRectMax()};
 if(std::string(label)=="##faceSettings")faceIconRect={ImGui::GetItemRectMin(),ImGui::GetItemRectMax()};
 if(std::string(label)=="##lightPositionPad")finePadRect={ImGui::GetItemRectMin(),ImGui::GetItemRectMax()};
 return result;
}
inline bool CollapsingHeader(const char* label,ImGuiTreeNodeFlags flags=0) {
 const bool result=ImGui::CollapsingHeader(label,flags);
 if(std::string(label)=="Fine position")fineExpanded=result;
 if(std::string(label)=="Studio backdrop"){backdropHeader={ImGui::GetItemRectMin(),ImGui::GetItemRectMax()};backdropExpanded=result;}
 return result;
}
inline bool SliderFloat(const char* label,float* value,float lo,float hi,const char* format="%.3f",ImGuiSliderFlags flags=0) {
 const bool result=ImGui::SliderFloat(label,value,lo,hi,format,flags);
 if(std::string(label)=="Light strength")strengthY=ImGui::GetItemRectMin().y;
 if(std::string(label)=="Backdrop light strength")backdropLightStrength={ImGui::GetItemRectMin(),ImGui::GetItemRectMax()};
 if(std::string(label)=="Horizontal (m)")fineSliderRect={ImGui::GetItemRectMin(),ImGui::GetItemRectMax()};
 return result;
}
inline bool ColorButton(const char* label,ImVec4 colour,ImGuiColorEditFlags flags=0,ImVec2 size={}) {
 const bool result=ImGui::ColorButton(label,colour,flags,size);
 if(std::string(label)=="##swatch")faceSwatches.emplace_back(ImGui::GetItemRectMin(),ImGui::GetItemRectMax());
 return result;
}
inline bool ColorEdit3(const char* label,float* rgb,ImGuiColorEditFlags flags=0) {
 const bool edited=ImGui::ColorEdit3(label,rgb,flags);
 if(std::string(label)=="##backdropCustomColour")customSwatch={ImGui::GetItemRectMin(),ImGui::GetItemRectMax()};
 return edited;
}
inline bool InputText(const char* label,char* buffer,std::size_t size,ImGuiInputTextFlags flags=0){auto result=ImGui::InputText(label,buffer,size,flags);if(std::string(label)=="Preset name")presetNameField={ImGui::GetItemRectMin(),ImGui::GetItemRectMax()};return result;}
namespace ImDrawListManager {
 inline void AddRectFilled(ImDrawList* d,ImVec2 a,ImVec2 b,ImU32 c,float r,int f){d->AddRectFilled(a,b,c,r,f);}
 inline void AddCircle(ImDrawList* d,ImVec2 p,float r,ImU32 c,int n,float t){d->AddCircle(p,r,c,n,t);}
 inline void AddLine(ImDrawList* d,ImVec2 a,ImVec2 b,ImU32 c,float t){d->AddLine(a,b,c,t);}
 inline void AddRect(ImDrawList* d,ImVec2 a,ImVec2 b,ImU32 c,float r,int f,float t){d->AddRect(a,b,c,r,f,t);}
 inline void AddCircleFilled(ImDrawList* d,ImVec2 p,float r,ImU32 c,int n){d->AddCircleFilled(p,r,c,n);}
 inline void AddText(ImDrawList* d,ImFont* f,float s,ImVec2 p,ImU32 c,const char* t){d->AddText(f,s,p,c,t);}
}
}
namespace ImGuiMCP=UI;
#define GALLERY_LIGHTING_HEADLESS
#include "PhotoLightingLayout.h"
namespace Gallery {
PhotoLighting::Session photoLighting;std::atomic<bool> showPhotoLighting{},saveBusy{};
const char* Tr(const char* text){return text;}const char* Label(const char* text){return text;}
PhotoBackdrop::Session photoBackdrop;
bool showPhotoEffects{}, focusPhotoEffects{};
bool active=true;bool showPosePresets{};
const char* EquipmentText(const char*,const char* en){return en;}
#include "PhotoBackdropUI.inc"
#include "PhotoLightingUI.inc"
}
ImVec2 buttonCenter;
void Frame(float width=600) {
 lightRightRect={};finePadRect={};fineExpanded=false;faceSwatches.clear();
 ImGui::NewFrame();ImGui::SetNextWindowPos({0,0});ImGui::SetNextWindowSize({width,950});
 ImGui::Begin("Lighting",nullptr,ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoBringToFrontOnFocus);
 Gallery::RenderPhotoLightingButton(ImGui::GetFrameHeight());
 auto a=ImGui::GetItemRectMin(),b=ImGui::GetItemRectMax();buttonCenter={(a.x+b.x)*.5f,(a.y+b.y)*.5f};
 assert(GImGui->ColorStack.Size==0);
 if(Gallery::showPhotoLighting) {
  Gallery::RenderPhotoLightingPanel();assert(!Gallery::showPhotoLighting || (fineExpanded && finePadRect.GetWidth()>0));
  if(width>=600) {assert(mainCheck.Min.x-masterCheck.Max.x>=ImGui::GetStyle().ItemSpacing.x*2.9f);assert(faceCheck.Min.x-mainCheck.Max.x>=ImGui::GetStyle().ItemSpacing.x*2.9f);
    assert(std::abs(backdropLightCheck.Min.x-faceCheck.Max.x-ImGui::GetStyle().ItemSpacing.x*3.f)<.1f);
    assert(std::abs(backdropLightCheck.Min.y-faceCheck.Min.y)<.1f);}
  if(!faceSwatches.empty())assert(faceSwatches.back().Max.y<fineSliderRect.Min.y);
  if(width>=400) {assert(lightPresetRect.Min.x>lightRightRect.Max.x);assert(fineSliderRect.Min.x>finePadRect.Max.x);}
 }
 ImGui::End();Gallery::RenderBackdropLightWindow();ImGui::Render();assert(GImGui->ColorStack.Size==0);
}
void ClickAt(ImVec2 position,int button=0){auto& io=ImGui::GetIO();io.AddMousePosEvent(position.x,position.y);Frame();io.AddMouseButtonEvent(button,true);Frame();io.AddMouseButtonEvent(button,false);Frame();}
void Click(){ClickAt(buttonCenter);}
ImGuiWindow* FaceWindow(){return ImGui::FindWindowByName("Face light (no shadows)###OutfitGalleryPhotoFace");}
void DragFaceWindow() {
 auto* window=FaceWindow();assert(window && window->Active);const auto old=window->Pos;
 const ImVec2 title{old.x+window->Size.x*.5f,old.y+ImGui::GetFontSize()*.5f};
 auto& io=ImGui::GetIO();io.AddMousePosEvent(title.x,title.y);Frame();io.AddMouseButtonEvent(0,true);Frame();
 io.AddMousePosEvent(title.x+45,title.y+25);Frame();Frame();io.AddMouseButtonEvent(0,false);Frame();
 const auto moved=window->Pos;assert(moved.x>old.x+30 && moved.y>old.y+15);
 Frame(900);Frame();assert(window->Pos.x==moved.x && window->Pos.y==moved.y);
}
void CheckFaceReopen() {
 auto* face=FaceWindow();assert(face && face->Active);
 auto* gallery=ImGui::FindWindowByName("Lighting");assert(gallery);
 const auto moved=face->Pos;
 Gallery::showPhotoLighting=false;Frame();Frame();assert(!face->Active);
 ImGui::BringWindowToDisplayFront(gallery);
 assert(ImGui::IsWindowAbove(gallery,face));
 Gallery::showPhotoLighting=true;Frame();
 assert(face->Active && ImGui::IsWindowAbove(face,gallery));
 assert(face->Pos.x==moved.x && face->Pos.y==moved.y);
 ImGui::FocusWindow(gallery);Frame();
 assert(GImGui->NavWindow==gallery && ImGui::IsWindowAbove(face,gallery));
}
int main() {
 std::filesystem::create_directories("scene-preset-ui-test-output");std::filesystem::current_path("scene-preset-ui-test-output");std::error_code error;
 std::filesystem::remove(Gallery::ScenePresets::LightFile,error);std::filesystem::remove(Gallery::ScenePresets::BackdropFile,error);
 ImGui::CreateContext();auto& io=ImGui::GetIO();io.IniFilename=nullptr;io.DisplaySize={1280,1080};io.DeltaTime=1.f/60;
 unsigned char* pixels;int w,h;io.Fonts->GetTexDataAsRGBA32(&pixels,&w,&h);
 Gallery::photoLighting.Begin();Gallery::showPosePresets=true;Frame();Frame();Click();assert(Gallery::showPhotoLighting && !Gallery::showPosePresets);assert(Gallery::photoLighting.Read().settings.MainOn());
 Frame(300);Frame(400);Frame(900);Frame();Click();assert(!Gallery::showPhotoLighting);assert(Gallery::photoLighting.Read().settings.MainOn());
 Gallery::showPhotoLighting=true;Frame();Frame();
 auto snapshot=Gallery::photoLighting.Read();auto selected=snapshot.settings;
 selected.mainEnabled=false;selected.faceEnabled=true;assert(Gallery::photoLighting.Publish(snapshot.revision,selected));
 Frame();Frame();const auto before=Gallery::photoLighting.Read().settings;
 assert(faceSwatches.size()==4 && before.FaceOn() && !before.MainOn());
 const auto* face=FaceWindow();assert(face && face->Pos.y<lightingDividerY);
 assert(lightingDividerY-face->Pos.y<ImGui::GetFrameHeight()*0.5f);
 Frame();assert(faceSwatches.size()==4);
 assert(Gallery::photoLighting.Read().settings.faceEnabled==before.faceEnabled);
 const auto warm=faceSwatches[1].GetCenter();ClickAt(warm);
 const auto after=Gallery::photoLighting.Read().settings;assert(after.faceTint==Gallery::PhotoLighting::kWarm);assert(after.tint==before.tint && after.faceEnabled==before.faceEnabled);
 ClickAt({1100,1000});Frame();assert(faceSwatches.size()==4);Gallery::saveBusy=true;Frame();
 Gallery::saveBusy=false;ClickAt(masterCheck.GetCenter());
 assert(!Gallery::photoLighting.Read().settings.FaceOn() && Gallery::photoLighting.Read().settings.faceEnabled);
 ClickAt(masterCheck.GetCenter());assert(Gallery::photoLighting.Read().settings.FaceOn() && !Gallery::photoLighting.Read().settings.MainOn());
 const float enabledStrengthY=strengthY;
 ClickAt(faceCheck.GetCenter());Frame();assert(faceSwatches.empty());
 assert(std::abs(strengthY-enabledStrengthY)<0.1f);
 ClickAt(faceCheck.GetCenter());Frame();assert(faceSwatches.size()==4);
 assert(std::abs(strengthY-enabledStrengthY)<0.1f);
 DragFaceWindow();
 CheckFaceReopen();
 Gallery::photoLighting.Reset();Frame();assert(!Gallery::photoLighting.Read().settings.MainOn());
 Gallery::photoBackdrop.Begin();
 Frame();assert(backdropCheck.GetWidth()>0);
 assert(!Gallery::photoBackdrop.Read().settings.enabled);
 ClickAt(backdropCheck.GetCenter());assert(Gallery::photoBackdrop.Read().settings.enabled);
 auto backdropState=Gallery::photoBackdrop.Read();auto backdropSettings=backdropState.settings;
 backdropSettings.depth=2.4f;backdropSettings.size=1.3f;backdropSettings.floor=false;
 assert(Gallery::photoBackdrop.Publish(backdropState.revision,backdropSettings));Frame();
 ClickAt(pinkBackdrop.GetCenter());auto pink=Gallery::photoBackdrop.Read().settings;
 assert(pink.colour==Gallery::PhotoBackdrop::Colour::Pink && pink.enabled && pink.depth==2.4f && pink.size==1.3f && !pink.floor);
 ClickAt(whiteBackdrop.GetCenter());auto white=Gallery::photoBackdrop.Read().settings;
 assert(white.colour==Gallery::PhotoBackdrop::Colour::White && white.enabled && white.depth==2.4f && white.size==1.3f && !white.floor);
 ClickAt(blackBackdrop.GetCenter());assert(Gallery::photoBackdrop.Read().settings.colour==Gallery::PhotoBackdrop::Colour::Black);
 ClickAt(stoneBackdrop.GetCenter());auto stone=Gallery::photoBackdrop.Read().settings;
 assert(stone.colour==Gallery::PhotoBackdrop::Colour::StoneWall && stone.enabled && stone.depth==2.4f && stone.size==1.3f && !stone.floor);
 ClickAt(customBackdrop.GetCenter());assert(Gallery::photoBackdrop.Read().settings.colour==Gallery::PhotoBackdrop::Colour::Custom);
 ClickAt(customSwatch.GetCenter());Frame();assert(ImGui::IsPopupOpen(nullptr,ImGuiPopupFlags_AnyPopupId));
 ClickAt({1100,1000});Frame();
 ClickAt(resetBackdrop.GetCenter());auto reset=Gallery::photoBackdrop.Read().settings;
 assert(reset.colour==Gallery::PhotoBackdrop::Colour::Custom && reset.enabled && reset.size==1.f);
 Gallery::saveBusy=true;Frame();ClickAt(backdropCheck.GetCenter());assert(Gallery::photoBackdrop.Read().settings.enabled);
 Gallery::saveBusy=false;Frame();ClickAt(backdropCheck.GetCenter());assert(!Gallery::photoBackdrop.Read().settings.enabled);
 Frame(900);Frame(900);
 assert(effectsButton.Min.x>blackBackdrop.Max.x && std::abs(effectsButton.Min.y-blackBackdrop.Min.y)<.1f);
 // Screenshot-equivalent panel/font ratio: the English effects button stays
 // beside the colour swatch, within the content bounds, with no overlap.
 Frame(700);Frame(700);
 assert(std::abs(effectsButton.Min.y-customSwatch.Min.y)<.1f);
 assert(effectsButton.Min.x>=customSwatch.Max.x+ImGui::GetStyle().ItemSpacing.x);
 assert(effectsButton.Max.x<=700-ImGui::GetStyle().WindowPadding.x+.1f);
 io.FontGlobalScale=1.8f;Frame(1260);Frame(1260);
 assert(std::abs(effectsButton.Min.y-customSwatch.Min.y)<.1f);
 assert(effectsButton.Min.x>=customSwatch.Max.x+ImGui::GetStyle().ItemSpacing.x);
 assert(effectsButton.Max.x<=1260-ImGui::GetStyle().WindowPadding.x+.1f);
 io.FontGlobalScale=1.f;Frame();Frame();
 Frame();ClickAt(effectsButton.GetCenter());assert(Gallery::showPhotoEffects && Gallery::focusPhotoEffects);
 // Checkbox over the header must not also collapse it. The light starts
 // independently while the background remains OFF.
 ClickAt(backdropLightCheck.GetCenter());Frame();assert(backdropExpanded);
 assert(!Gallery::photoBackdrop.Read().settings.enabled&&Gallery::photoBackdrop.Read().settings.light.enabled);
 auto* lightWindow=ImGui::FindWindowByName("Backdrop light###ogBackdropLight");assert(lightWindow&&lightWindow->Active);
 assert(lightWindow->Flags&ImGuiWindowFlags_NoNavInputs);
 const auto lightOld=lightWindow->Pos;auto& mouse=ImGui::GetIO();
 const ImVec2 title{lightOld.x+lightWindow->Size.x*.5f,lightOld.y+ImGui::GetFontSize()*.5f};
 mouse.AddMousePosEvent(title.x,title.y);Frame();mouse.AddMouseButtonEvent(0,true);Frame();
 mouse.AddMousePosEvent(title.x+480,title.y-250);Frame();Frame();mouse.AddMouseButtonEvent(0,false);Frame();
 assert(lightWindow->Pos.x>lightOld.x+400);
 const auto moved=lightWindow->Pos;
 assert(lightWindow->Size.x<ImGui::GetFontSize()*35.f);
 assert(backdropLightColour[0].Min.x-backdropLightStrength.Max.x<ImGui::GetFontSize()*13.f);
 for(int i=0;i<4;++i){assert(backdropLightColour[i].GetWidth()==backdropLightColour[0].GetWidth());
  assert(backdropLightColour[i].Min.x>backdropLightStrength.Max.x);}
 assert(std::abs(backdropLightPreset[0].Min.y-backdropLightReset.Min.y)<.1f);
 ClickAt(backdropLightPreset[0].GetCenter());auto preset1=Gallery::photoBackdrop.Read().settings.light;
 assert(preset1.enabled&&preset1.strength==2.3f&&preset1.range==2.7f&&preset1.height==.5f);
 ClickAt(backdropLightColour[1].GetCenter());assert(Gallery::photoBackdrop.Read().settings.light.colour==Gallery::PhotoBackdrop::LightColour::Warm);
 ClickAt(backdropLightPreset[1].GetCenter());auto preset2=Gallery::photoBackdrop.Read().settings.light;
 assert(preset2.strength==2.4f&&preset2.range==1.8f&&preset2.height==1.2f&&preset2.colour==Gallery::PhotoBackdrop::LightColour::White);
 ClickAt(backdropLightColour[2].GetCenter());assert(Gallery::photoBackdrop.Read().settings.light.colour==Gallery::PhotoBackdrop::LightColour::Blue);
 ClickAt(backdropLightColour[3].GetCenter());Frame();assert(ImGui::IsPopupOpen(nullptr,ImGuiPopupFlags_AnyPopupId));
 assert(Gallery::photoBackdrop.Read().settings.light.colour==Gallery::PhotoBackdrop::LightColour::Custom);
 assert((Gallery::photoBackdrop.Read().settings.light.customTint==std::array<float,3>{.4f,.65f,1.f}));
 ClickAt({1100,1000});Frame();
 auto lightSnap=Gallery::photoBackdrop.Read();auto lightSettings=lightSnap.settings;
 lightSettings.light.strength=2;lightSettings.light.range=2.5f;lightSettings.light.horizontal=.7f;
 assert(Gallery::photoBackdrop.Publish(lightSnap.revision,lightSettings));Frame();
 ClickAt(backdropLightReset.GetCenter());auto lightReset=Gallery::photoBackdrop.Read().settings.light;
 assert(lightReset.enabled&&lightReset.strength==.6f&&lightReset.range==1.2f&&lightReset.horizontal==0);
 // Save slot 6 through the real popup, change values, then recall colour + sliders.
 auto savedSnap=Gallery::photoBackdrop.Read();auto saved=savedSnap.settings;
 saved.light.strength=4.75f;saved.light.range=2.4f;saved.light.horizontal=-.7f;saved.light.height=2.f;
 saved.light.colour=Gallery::PhotoBackdrop::LightColour::Custom;saved.light.customTint={.2f,.4f,.8f};
 assert(Gallery::photoBackdrop.Publish(savedSnap.revision,saved));Frame();Frame();
 assert(backdropLightPreset[5].Max.x<=lightWindow->Pos.x+lightWindow->Size.x);
 ClickAt(backdropLightPreset[5].GetCenter(),1);Frame();ClickAt(presetActions.at("Save current settings to preset").GetCenter());Frame();
 auto lightBank=Gallery::ScenePresets::Read<Gallery::PhotoBackdrop::LightSettings,6>(Gallery::ScenePresets::LightFile);
 assert(lightBank.slots[5].settings && lightBank.slots[5].settings->customTint==saved.light.customTint);
 savedSnap=Gallery::photoBackdrop.Read();auto altered=savedSnap.settings;altered.light.strength=.2f;altered.light.colour=Gallery::PhotoBackdrop::LightColour::White;
 assert(Gallery::photoBackdrop.Publish(savedSnap.revision,altered));Frame();ClickAt(backdropLightPreset[5].GetCenter());Frame();
 assert(Gallery::photoBackdrop.Read().settings.light==saved.light);
 ClickAt(backdropLightPreset[5].GetCenter(),1);Frame();ClickAt(presetNameField.GetCenter());io.AddInputCharactersUTF8("My light");Frame();ClickAt(presetActions.at("Rename preset").GetCenter());Frame();
 lightBank=Gallery::ScenePresets::Read<Gallery::PhotoBackdrop::LightSettings,6>(Gallery::ScenePresets::LightFile);assert(lightBank.slots[5].name=="My light");
 // Backdrop slot 9 restores its type, RGB, sliders, floor and the light together.
 savedSnap=Gallery::photoBackdrop.Read();saved=savedSnap.settings;saved.colour=Gallery::PhotoBackdrop::Colour::Custom;saved.customColour={.1f,.3f,.5f};saved.size=1.6f;saved.depth=2.9f;saved.horizontal=.8f;saved.height=-.3f;saved.floor=false;
 assert(Gallery::photoBackdrop.Publish(savedSnap.revision,saved));Frame();Frame();
 ClickAt(backdropPreset[8].GetCenter(),1);Frame();ClickAt(presetActions.at("Save current settings to preset").GetCenter());Frame();
 savedSnap=Gallery::photoBackdrop.Read();altered=savedSnap.settings;altered.colour=Gallery::PhotoBackdrop::Colour::Grey;altered.size=.7f;altered.enabled=false;altered.light.enabled=false;altered.light.strength=.15f;altered.light.colour=Gallery::PhotoBackdrop::LightColour::White;
 assert(Gallery::photoBackdrop.Publish(savedSnap.revision,altered));Frame();
 ClickAt(backdropPreset[7].GetCenter());Frame();assert(!Gallery::photoBackdrop.Read().settings.enabled && !Gallery::photoBackdrop.Read().settings.light.enabled);
 ClickAt(backdropPreset[8].GetCenter());Frame();
 saved.enabled=true;saved.light.enabled=true;assert(Gallery::photoBackdrop.Read().settings==saved);
 savedSnap=Gallery::photoBackdrop.Read();altered=savedSnap.settings;altered.enabled=false;altered.light.enabled=false;
 assert(Gallery::photoBackdrop.Publish(savedSnap.revision,altered));Frame();ClickAt(backdropPreset[8].GetCenter());Frame();
 assert(Gallery::photoBackdrop.Read().settings==saved); // Same values, both OFF: recall still activates.

 ClickAt(backdropCheck.GetCenter());Frame();assert(!Gallery::photoBackdrop.Read().settings.enabled);
 ClickAt({backdropHeader.Min.x+40,backdropHeader.GetCenter().y});Frame();assert(!backdropExpanded&&lightWindow->Active);
 ClickAt({backdropHeader.Min.x+40,backdropHeader.GetCenter().y});Frame();assert(backdropExpanded);
 ClickAt(backdropCheck.GetCenter());Frame();assert(Gallery::photoBackdrop.Read().settings.enabled&&lightWindow->Active);
 ClickAt(backdropCheck.GetCenter());Frame();assert(!Gallery::photoBackdrop.Read().settings.enabled&&lightWindow->Active&&lightWindow->Pos.x==moved.x);
 const ImVec2 closeLight{lightWindow->Pos.x+lightWindow->Size.x-ImGui::GetStyle().FramePadding.x-ImGui::GetFontSize()*.5f,
     lightWindow->Pos.y+ImGui::GetStyle().FramePadding.y+ImGui::GetFontSize()*.5f};
 ClickAt(closeLight);Frame();assert(!Gallery::photoBackdrop.Read().settings.light.enabled);
 assert(!Gallery::photoBackdrop.Read().settings.enabled);
 const auto lightingBeforeClose=Gallery::photoLighting.Read().revision;
 const auto backdropBeforeClose=Gallery::photoBackdrop.Read().settings;
 ClickAt(lightingClose.GetCenter());assert(!Gallery::showPhotoLighting);
 assert(Gallery::photoLighting.Read().revision==lightingBeforeClose);
 assert(Gallery::photoBackdrop.Read().settings==backdropBeforeClose);
 Gallery::photoBackdrop.Reset();
 ImGui::DestroyContext();
}
