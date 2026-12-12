#define NOMINMAX
#include "imgui.h"
#include "imgui_internal.h"
#include "PosePresets.h"
#include "PosePanelNotice.h"
#include "PoseTabs.h"
#include "PoseDisplaySettings.h"
#include "GalleryLayout.h"
#include <atomic>
#include <cassert>
#include <cstdarg>
#include <cstdio>
std::map<std::string,ImRect> buttons,textRects;std::vector<ImRect> posePhotoRects;std::vector<std::string> texts;std::string tooltip;
namespace UI {
using namespace ImGui;using ::ImVec2;using ::ImDrawList;
using ::ImGuiCol_Button;using ::ImGuiCol_Header;using ::ImGuiCol_Text;using ::ImGuiStyleVar_FramePadding;
using ::ImGuiDragDropFlags_AcceptBeforeDelivery;using ::ImGuiDragDropFlags_AcceptNoDrawDefaultRect;
using ::ImGuiWindowFlags_NoNavInputs;using ::ImGuiWindowFlags_AlwaysVerticalScrollbar;
inline ImGuiIO* GetIO(){return &ImGui::GetIO();}inline ImGuiStyle* GetStyle(){return &ImGui::GetStyle();}
inline bool Button(const char* label,ImVec2 size={}){auto pressed=ImGui::Button(label,size);buttons[label]={ImGui::GetItemRectMin(),ImGui::GetItemRectMax()};if(std::string(label)=="No pose photo")posePhotoRects.push_back(buttons[label]);return pressed;}
inline bool BeginCombo(const char* label,const char* preview,ImGuiComboFlags flags=0){auto opened=ImGui::BeginCombo(label,preview,flags);buttons[label]={ImGui::GetItemRectMin(),ImGui::GetItemRectMax()};return opened;}
inline bool Selectable(const char* label,bool selected=false){auto result=ImGui::Selectable(label,selected);buttons[label]={ImGui::GetItemRectMin(),ImGui::GetItemRectMax()};return result;}
inline bool ImageButton(const char* id,void* texture,ImVec2 size,ImVec2 uv0,ImVec2 uv1){return ImGui::ImageButton(id,(ImTextureID)(intptr_t)texture,size,uv0,uv1);}
inline void Image(void* texture,ImVec2 size,ImVec2 uv0,ImVec2 uv1){ImGui::Image((ImTextureID)(intptr_t)texture,size,uv0,uv1);}
inline void TextWrapped(const char* format,...){char text[4096];va_list args;va_start(args,format);vsnprintf(text,sizeof(text),format,args);va_end(args);texts.push_back(text);ImGui::TextWrapped("%s",text);textRects[text]={ImGui::GetItemRectMin(),ImGui::GetItemRectMax()};}
inline void SetTooltip(const char* format,...){char text[4096];va_list args;va_start(args,format);vsnprintf(text,sizeof(text),format,args);va_end(args);tooltip=text;ImGui::SetTooltip("%s",text);}
namespace ImDrawListManager {
inline void AddRectFilled(ImDrawList* d,ImVec2 a,ImVec2 b,ImU32 c,float r,int f){d->AddRectFilled(a,b,c,r,f);}
inline void AddRect(ImDrawList* d,ImVec2 a,ImVec2 b,ImU32 c,float r,int f,float t){d->AddRect(a,b,c,r,f,t);}
inline void AddTriangleFilled(ImDrawList* d,ImVec2 a,ImVec2 b,ImVec2 c,ImU32 color){d->AddTriangleFilled(a,b,c,color);}
inline void AddLine(ImDrawList* d,ImVec2 a,ImVec2 b,ImU32 c,float t){d->AddLine(a,b,c,t);}
}
}
namespace Gallery {
namespace PosePresets {
Snapshot state;std::vector<Action> actions;std::string lastSource;std::size_t lastIndex{};std::vector<Entry> approvedDeletes;
Snapshot Read(){return state;}void Request(Action action,std::size_t index,std::string source){actions.push_back(action);lastIndex=index;lastSource=std::move(source);}
void RequestDeleteBatch(std::vector<Entry> approved){actions.push_back(Action::DeleteBatch);approvedDeletes=std::move(approved);}
}
bool showPosePresets=true,showPhotoLighting=true,saveBusy=false,photoRetakeActive=false,poseDisplayLayoutChanged=true;
std::atomic<unsigned> verificationTicks{},studioOpenSerial{1};float uiFrameScale=1.f,thumbnailVisibleWidth=1.f;
ImVec2 uiLayoutScreen{1920,1080};PoseDisplay::Settings poseDisplay{false,3};
float UiPx(float value){return value;}
const char* Tr(const char* text){return text;}const char* Label(const char* text){return text;}
std::filesystem::path PosePhotoPath(const std::string&){return {};}
void* LoadPortraitView(const std::filesystem::path&){return nullptr;}
#include "PosePresetUI.inc"
}
void Frame(){
 texts.clear();tooltip.clear();posePhotoRects.clear();ImGui::NewFrame();ImGui::SetNextWindowPos({0,0});ImGui::SetNextWindowSize({1000,900});
 ImGui::Begin("Gallery",nullptr,ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoResize);
 Gallery::RenderPosePresetButton(30);if(Gallery::showPosePresets)Gallery::RenderPosePresetPanel();ImGui::End();ImGui::Render();
}
void Move(ImVec2 p){ImGui::GetIO().AddMousePosEvent(p.x,p.y);Frame();}
void Click(ImVec2 p,int mouse=0){Move(p);ImGui::GetIO().AddMouseButtonEvent(mouse,true);Frame();ImGui::GetIO().AddMouseButtonEvent(mouse,false);Frame();Frame();}
void Drag(ImVec2 a,ImVec2 b){Move(a);ImGui::GetIO().AddMouseButtonEvent(0,true);Frame();Move({a.x+50,a.y+5});Frame();Move(b);Frame();Frame();ImGui::GetIO().AddMouseButtonEvent(0,false);Frame();Frame();}
int main(){
 std::filesystem::create_directories("pose-panel-ui-test-output");std::filesystem::current_path("pose-panel-ui-test-output");std::error_code error;std::filesystem::remove(Gallery::PoseTabs::File,error);
 ImGui::CreateContext();auto& io=ImGui::GetIO();io.IniFilename=nullptr;io.DisplaySize={1280,1080};io.DeltaTime=1.f/60;
 unsigned char* pixels;int w,h;io.Fonts->GetTexDataAsRGBA32(&pixels,&w,&h);
 using namespace Gallery;PosePresets::Entry entry{"Pose A","poseA","poses/a.hkx","poses/FNIS_list.txt"};PosePresets::state.saved={entry};PosePresets::state.message="Pose registered with photo.";
 PosePresets::state.randomSources={{"poses/FNIS_list.txt",2}};PosePresets::state.playingPoseName="Pose A";
 Frame();Frame();
 assert(buttons.at("Pose mod").Min.y<buttons.at("Register current pose").Min.y);
 assert(buttons.at("?##poseHelp").Max.x<buttons.at("X##closePosePanelTitle").Min.x);
 assert(std::any_of(texts.begin(),texts.end(),[](const auto& t){return t.starts_with("Click a photo to play.");}));
 assert(buttons.at("Random pose").Max.x<buttons.at("##posePrevious").Min.x && buttons.at("##posePrevious").Max.x<buttons.at("##poseNext").Min.x);
 assert(textRects.at("Current pose: Pose A").Min.x>buttons.at("##poseNext").Max.x);
 assert(textRects.at("Current pose: Pose A").Min.y<buttons.at("##poseNext").Max.y);
 Click(buttons.at("Random pose").GetCenter());assert(PosePresets::actions.size()==1 && PosePresets::lastSource.empty());PosePresets::actions.clear();
 Click(buttons.at("##posePrevious").GetCenter());assert(PosePresets::actions.back()==PosePresets::Action::Previous && PosePresets::lastSource.empty());PosePresets::actions.clear();
 Click(buttons.at("##poseNext").GetCenter());assert(PosePresets::actions.back()==PosePresets::Action::Next && PosePresets::lastSource.empty());PosePresets::actions.clear();
 Click(buttons.at("Pose mod").GetCenter());Click(buttons.at("poses/FNIS_list.txt (2)").GetCenter());Click(buttons.at("Random pose").GetCenter());
 assert(PosePresets::actions.size()==1 && PosePresets::actions.back()==PosePresets::Action::Random && PosePresets::lastSource=="poses/FNIS_list.txt");PosePresets::actions.clear();
 Click(buttons.at("##poseNext").GetCenter());assert(PosePresets::actions.back()==PosePresets::Action::Next && PosePresets::lastSource=="poses/FNIS_list.txt");PosePresets::actions.clear();
 Click(buttons.at("Pose mod").GetCenter());Click(buttons.at("All pose mods").GetCenter());Click(buttons.at("Random pose").GetCenter());assert(PosePresets::lastSource.empty());PosePresets::actions.clear();
 for(const char* message:{"Changing pose...","Saved pose is playing.","Random pose is playing. Register it if you like."}){
  PosePresets::state.message=message;Frame();assert(std::find(texts.begin(),texts.end(),message)==texts.end());
 }
 PosePresets::state.message="The animation graph rejected this pose.";Frame();assert(std::find(texts.begin(),texts.end(),PosePresets::state.message)!=texts.end());
 PosePresets::state.message="Pose registered with photo.";
 Frame();Frame();assert(std::none_of(texts.begin(),texts.end(),[](const auto& t){return t.starts_with("Click a photo to play.");}));
 Click(buttons.at("?##poseHelp").GetCenter());Frame();assert(std::any_of(texts.begin(),texts.end(),[](const auto& t){return t.starts_with("Choose a pose mod or All");}));
 Click({1200,1000});Frame();assert(!poseNotice.guide && std::none_of(texts.begin(),texts.end(),[](const auto& t){return t.starts_with("Click a photo to play.");}));
 const auto photo=buttons.at("No pose photo").GetCenter();Move(photo);Frame();assert(tooltip=="Pose A");
 Click(photo);assert(PosePresets::actions.size()==1 && PosePresets::actions.back()==PosePresets::Action::Play);PosePresets::actions.clear();
 Drag(photo,buttons.at("Tab 2").GetCenter());assert(PoseTabs::Visible(poseTabs,entry,"2") && PosePresets::actions.empty());
 Click(buttons.at("Tab 2").GetCenter());assert(poseTab=="2");
 Drag(buttons.at("No pose photo").GetCenter(),buttons.at("##poseTrash").GetCenter());assert(PoseTabs::Visible(poseTabs,entry,"#trash") && PosePresets::actions.empty());
 Click(buttons.at("##poseTrash").GetCenter());assert(poseTab=="#trash");Click(buttons.at("No pose photo").GetCenter());assert(PosePresets::actions.empty());
 Click(buttons.at("No pose photo").GetCenter(),1);assert(buttons.contains("Restore from Trash"));Click(buttons.at("Restore from Trash").GetCenter());assert(PoseTabs::Visible(poseTabs,entry,"2"));
 Click(buttons.at("Tab 2").GetCenter(),1);assert(buttons.contains("Create tab"));Click(buttons.at("Create tab").GetCenter());assert(poseTabs.tabs.size()==3 && poseTab=="3");
 assert(PoseTabs::Read()==poseTabs);
 PosePresets::Entry b{"Pose B","poseB","poses/b.hkx","poses/FNIS_list.txt"},c{"Pose C","poseC","poses/c.hkx","poses/FNIS_list.txt"};
 PosePresets::state.saved.push_back(b);PosePresets::state.saved.push_back(c);Frame();Frame();Click(buttons.at("Tab 1").GetCenter());Frame();assert(posePhotoRects.size()==2);
 const auto firstPhoto=posePhotoRects[0].GetCenter(),dropAfter=ImVec2{posePhotoRects[1].Max.x-3,posePhotoRects[1].GetCenter().y};
 Drag(firstPhoto,dropAfter);assert((PoseTabs::Ordered(poseTabs,PosePresets::state.saved,"1")==std::vector<std::size_t>{2,1}) && PosePresets::actions.empty());
 assert(PoseTabs::Read()==poseTabs);Frame();Click(posePhotoRects[0].GetCenter());assert(PosePresets::actions.back()==PosePresets::Action::Play && PosePresets::lastIndex==2);PosePresets::actions.clear();
 Drag(posePhotoRects[0].GetCenter(),buttons.at("##poseTrash").GetCenter());Frame();Drag(posePhotoRects[0].GetCenter(),buttons.at("##poseTrash").GetCenter());Frame();
 Click(buttons.at("##poseTrash").GetCenter(),1);Click(buttons.at("Empty Trash").GetCenter());Frame();assert(PosePresets::actions.empty());
 Click(buttons.at("Cancel").GetCenter());assert(PosePresets::actions.empty());
 Click(buttons.at("##poseTrash").GetCenter(),1);Click(buttons.at("Empty Trash").GetCenter());Frame();assert(PosePresets::actions.empty());Click(buttons.at("Empty Trash").GetCenter());
 assert(PosePresets::actions.size()==1 && PosePresets::actions.back()==PosePresets::Action::DeleteBatch && PosePresets::approvedDeletes.size()==2);
 for(const auto& e:PosePresets::approvedDeletes)assert(!PosePresets::SamePose(e,entry));PosePresets::actions.clear();
 Click(buttons.at("X##closePosePanelTitle").GetCenter());assert(!showPosePresets && PosePresets::actions.empty());
 Click(buttons.at("P##posePresets").GetCenter());assert(showPosePresets && !showPhotoLighting);assert(std::any_of(texts.begin(),texts.end(),[](const auto& t){return t.starts_with("Click a photo to play.");}));
 ImGui::DestroyContext();
}
