#include "ClothingConfirmHold.h"
#include "ClothingModelNavigation.h"
#include "ClothingPanelAccess.h"
#define NOMINMAX
#include "imgui.h"
#include "imgui_internal.h"
#include "ClothingEditorState.h"
#include "PadInputPolicy.h"
#include "SubkeyChord.h"
#include "ClothingCandidateFilter.h"
#include "ClothingNameSearch.h"
#include "WorldModelThumbnails.h"
#include "ModelThumbnailPolicy.h"
#include "ClothingSort.h"
#include "ClothingHoverPreview.h"
#include "EditorPreferences.h"
#include "ClothingEditorPadState.h"
#include "ClothingWornSelection.h"
#include "ClothingRecentSelection.h"
#include "ClothingPhotoCache.h"
#include "ClothingPickerPolicy.h"
#include "ClothingPickerInteraction.h"
#include "GalleryLayout.h"
#include "PresetNameLayout.h"
#include "FirstUseNavigation.h"
#include <atomic>
#include <memory>
#include <mutex>
#include <set>
#include <stdexcept>
#include <iostream>
struct Record {std::string label;ImRect rect;bool enabled;ImGuiID id{};float fieldWidth{};bool checked{};};
std::vector<Record> controls;
struct PhotoRectRecord {ImVec2 minimum,maximum;ImU32 colour;float thickness;};
std::vector<PhotoRectRecord> photoRectCalls,modelFillCalls,modelLineCalls;
std::vector<ImDrawList*> rectOwners;
std::vector<std::string> drawnModelText;
std::vector<std::pair<std::string,ImU32>> captionColours;
std::vector<std::string> textLabels,tooltipLabels;
bool firstUseTest{},testJapaneseLabels{};
namespace UI {
using namespace ImGui;
// The framework context layout is not part of the editor's ABI contract.
// Production editor code must use functions, never dereference that context.
void GetCurrentContext()=delete;
using ::ImVec2;using ::ImVec4;using ::ImRect;using ::ImGuiNavLayer_Main;using ::ImGuiCol_Border;using ::ImGuiWindowFlags_NoBackground;using ::ImGuiChildFlags_AlwaysUseWindowPadding;using ::ImGuiWindowFlags_NavFlattened;
using ::ImGuiCond_Always;using ::ImGuiItemFlags_NoNavDefaultFocus;using ::ImGuiWindowFlags_AlwaysAutoResize;using ::ImGuiWindowFlags_NoMove;using ::ImGuiWindowFlags_NoSavedSettings;using ::ImGuiWindowFlags_NoCollapse;
using ::ImGuiComboFlags_HeightLargest;using ::ImGuiCol_Text;using ::ImGuiPopupFlags_AnyPopupId;
using ::ImGuiWindowFlags_NoBringToFrontOnFocus;
using ::ImGuiFocusedFlags_ChildWindows;using ::ImGuiKey_GamepadFaceRight;
using ::ImGuiWindowFlags_NoInputs;using ::ImGuiWindowFlags_NoNavInputs;using ::ImGuiWindowFlags_HorizontalScrollbar;using ::ImGuiWindowFlags_AlwaysVerticalScrollbar;
using ::ImGuiCol_NavHighlight;using ::ImGuiStyleVar_FramePadding;using ::ImGuiCol_Button;using ::ImGuiCol_ButtonHovered;using ::ImGuiCol_ButtonActive;using ::ImGuiStyleVar_ScrollbarSize;
using ::ImGuiCol_ChildBg;using ::ImGuiHoveredFlags_RootAndChildWindows;using ::ImGuiHoveredFlags_AllowWhenBlockedByActiveItem;
using ::ImGuiKey;using ::ImGuiKey_GamepadDpadLeft;using ::ImGuiKey_GamepadDpadRight;using ::ImGuiKey_GamepadDpadUp;using ::ImGuiKey_GamepadDpadDown;
using ::ImGuiKey_GamepadLStickLeft;using ::ImGuiKey_GamepadLStickRight;using ::ImGuiKey_GamepadLStickUp;using ::ImGuiKey_GamepadLStickDown;
using ::ImGuiKey_GamepadR3;using ::ImGuiKey_GamepadStart;using ::ImGuiKey_GamepadFaceDown;using ::ImGuiKey_GamepadL1;using ::ImGuiKey_GamepadR1;using ::ImGuiKey_GamepadL2;using ::ImGuiKey_GamepadR2;
struct ImDrawListManager {
 static void AddImage(ImDrawList* d,void* view,ImVec2 a,ImVec2 b,ImVec2 uv0,ImVec2 uv1,ImU32 colour){d->AddImage(view,a,b,uv0,uv1,colour);}
 static void AddText(ImDrawList* d,ImFont* f,float size,ImVec2 at,ImU32 colour,const char* text){d->AddText(f,size,at,colour,text);drawnModelText.push_back(text);}
 static void AddLine(ImDrawList* d,ImVec2 a,ImVec2 b,ImU32 c,float t){d->AddLine(a,b,c,t);modelLineCalls.push_back({a,b,c,t});}
 static void AddCircle(ImDrawList* d,ImVec2 a,float r,ImU32 c,int n,float t){d->AddCircle(a,r,c,n,t);}
 static void AddRectFilled(ImDrawList* d,ImVec2 a,ImVec2 b,ImU32 c,float r,int flags){d->AddRectFilled(a,b,c,r,flags);modelFillCalls.push_back({a,b,c,0});}
 static void AddRect(ImDrawList* d,ImVec2 a,ImVec2 b,ImU32 c,float r,int flags,float t){d->AddRect(a,b,c,r,flags,t);photoRectCalls.push_back({a,b,c,t});rectOwners.push_back(d);}
};
void Image(void* view,ImVec2 size){ImGui::Image(view,size);controls.push_back({"Setup image",{ImGui::GetItemRectMin(),ImGui::GetItemRectMax()},false});}
void SetTooltip(const char* format,const char* text){tooltipLabels.push_back(text);ImGui::SetTooltip(format,text);}
int lastColumns{};bool BeginTable(const char* id,int columns){lastColumns=columns;return ImGui::BeginTable(id,columns);}
ImGuiIO* GetIO(){return &ImGui::GetIO();}ImGuiStyle* GetStyle(){return &ImGui::GetStyle();}
bool Button(const char* text,ImVec2 size={}){auto click=ImGui::Button(text,size);controls.push_back({text,{ImGui::GetItemRectMin(),ImGui::GetItemRectMax()},!(ImGui::GetItemFlags()&ImGuiItemFlags_Disabled),GImGui->LastItemData.ID});return click;}
bool ImageButton(const char* id,void* texture,ImVec2 size,ImVec2 uv0,ImVec2 uv1){const auto click=ImGui::ImageButton(id,texture,size,uv0,uv1);controls.push_back({"Image photo",{ImGui::GetItemRectMin(),ImGui::GetItemRectMax()},true,GImGui->LastItemData.ID,size.x});return click;}
bool InputText(const char* text,char* buffer,std::size_t size){const auto width=ImGui::CalcItemWidth();auto changed=ImGui::InputText(text,buffer,size);controls.push_back({text,{ImGui::GetItemRectMin(),ImGui::GetItemRectMax()},!(ImGui::GetItemFlags()&ImGuiItemFlags_Disabled),0,width});return changed;}
bool Checkbox(const char* text,bool* value){auto changed=ImGui::Checkbox(text,value);controls.push_back({text,{ImGui::GetItemRectMin(),ImGui::GetItemRectMax()},!(ImGui::GetItemFlags()&ImGuiItemFlags_Disabled),GImGui->LastItemData.ID,0,*value});return changed;}
void TextUnformatted(const char* text){textLabels.push_back(text);captionColours.emplace_back(text,ImGui::GetColorU32(ImGuiCol_Text));ImGui::TextUnformatted(text);}
bool Selectable(const char* text,bool selected=false,int flags=0,ImVec2 size={}){auto click=ImGui::Selectable(text,selected,flags,size);std::string visible=text;if(visible.ends_with("###editRow"))visible.resize(visible.size()-10);controls.push_back({visible,{ImGui::GetItemRectMin(),ImGui::GetItemRectMax()},!(ImGui::GetItemFlags()&ImGuiItemFlags_Disabled),GImGui->LastItemData.ID});return click;}
bool BeginCombo(const char* text,const char* preview,ImGuiComboFlags flags=0){const auto width=ImGui::CalcItemWidth();auto opened=ImGui::BeginCombo(text,preview,flags);controls.push_back({text,{ImGui::GetItemRectMin(),ImGui::GetItemRectMax()},!(ImGui::GetItemFlags()&ImGuiItemFlags_Disabled),0,width});return opened;}
}
namespace Gallery::WorldModelThumbnails {
unsigned clears{};
unsigned pumps{},pauses{},statisticsReads{};std::size_t visibleCount{},nearbyCount{};
void Begin(unsigned){}void* View(const Item&){return nullptr;}float Aspect(const Item&){return 1;}bool Skipped(const Item&){return false;}
void Pump(const std::vector<Item>& visible,unsigned,const std::vector<Item>& nearby){++pumps;visibleCount=visible.size();nearbyCount=nearby.size();}void Pause(){++pauses;}void Clear(){++clears;}Stats Statistics(){++statisticsReads;return {};}
}
namespace Gallery {
std::mutex randomTryOnMutex,presetsMutex;
TryOnCustomState tryOnCustom;
std::atomic<unsigned> studioOpenSerial{1},command{};
std::atomic<bool> tryOnCustomPending{},saveBusy{},clothingEditorInput{true},clothingEditorBackRequested{},clothingEditorKeyboardBackRequested{};
bool tryOnCustomVisible=true,captureAllowed=true;
float clothingEditorTop=200;
int presetNameLines=1;bool editorShowNames=false,editorModelImages=false;int editorModelColumns=4,editorModelNameLines=2;unsigned saves{};
void SaveSettingsIfDue(bool){++saves;}
void ProcessClothingEditorCapturePad(){}
std::vector<Preset> presets;
Library pickerLibrary;
std::set<ImGuiKey> padEvents;
const Library& ClothingPickerLibrary(){return pickerLibrary;}
bool ClothingPickerPad(ImGuiKey key,bool){return padEvents.contains(key);}
bool ClothingEditorSortPressed(){return padEvents.contains(ImGuiKey_GamepadStart);}
bool previewShortcutReserved{};
bool ClothingEditorPreviewTogglePressed(){return !previewShortcutReserved && padEvents.contains(ImGuiKey_GamepadR3);}
ClothingPickerBounds testPreviewBounds;
bool ClothingPickerPreviewContains(float x,float y,float,float){return testPreviewBounds.Contains(x,y);}
std::string CategoryTitle(const Category& c){return c.name;}
int testColumns=4;int& GalleryColumns(){return testColumns;}bool GalleryPortrait(){return true;}
unsigned gamepadHotkey=32,autoGamepad{},gamepadSubkeys[2]{},capturePads[3]{32768,16384,64};
std::atomic<float> padHoldSeconds{.8f};std::atomic<unsigned> physicalPadHeld{};unsigned rawPadEdges{};
std::uint64_t columnClock{};std::uint64_t GetTickCount64(){return columnClock;}
bool RawPadPressed(unsigned bit,bool){return (rawPadEdges&bit)!=0;}
#include "GalleryColumnsShortcutUI.inc"
struct TryOnPluginChoice{std::string name,search;};
std::shared_ptr<const std::vector<TryOnPluginChoice>> randomPluginList;
unsigned randomPluginListSerial=1;bool randomPluginListRequested{};
const char* EquipmentText(const char* ja,const char* en){return testJapaneseLabels?ja:en;}
bool editorIncludeWigs{},editorRaceOnly{true},editorExcludeOfficial{};std::uint32_t editorWigSlots{DefaultEditorWigSlots};std::vector<std::string> favoritePlugins;
int language{};unsigned framePadEdges{},framePadRepeat{},upgradeAnswers{};
bool galleryPadPointer=true,needsUpgradePrompt=true;
std::atomic<bool> defaultUpgradeReproduction{true},skipUpgradePrompt{};
const char* Tr(const char* text){return text;}
float uiTestScale=1.f;float UiPx(float value){return value*uiTestScale;}
bool NeedsUpgradePrompt(){return needsUpgradePrompt;}
void ChooseUpgradeMode(bool){++upgradeAnswers;needsUpgradePrompt=false;}
bool PadPressed(ImGuiKey key,bool){return padEvents.contains(key);}
void* LoadPortraitView(const std::string&);
#include "FirstUseSetupUI.inc"
namespace RandomTryOn {std::string LowerAscii(std::string text){std::transform(text.begin(),text.end(),text.begin(),[](unsigned char c){return static_cast<char>(std::tolower(c));});return text;}}
struct Size{float x,y;};struct Layout{float width,height;};
int ReadLayoutSurface(){return 0;}Layout ResolveLayoutSize(Size s,Size,int){return {s.x,s.y};}
void DisposeClothingPhotoView(const std::string&){}
bool photoTextureTest{};void* LoadClothingPhotoView(const std::string&){return photoTextureTest?reinterpret_cast<void*>(1):nullptr;}
void DisposePortraitView(const std::string&){}void* LoadPortraitView(const std::string& path){return path.ends_with("Setup-MenuFramework.jpg")?reinterpret_cast<void*>(1):nullptr;}
bool ClothingSetVisible(const Preset&){return true;}bool ClothingEditActive(){return true;}
int operation=-1;std::size_t action{};
bool simulatePending{};unsigned editRequests{};
bool requestedChecked{};
bool confirmHeld{};
bool ClothingConfirmHeld(){return confirmHeld;}
std::uint64_t ClothingConfirmNow(){return columnClock;}
void ClothingEditRequest(int op,std::size_t row=0){if(simulatePending && (tryOnCustomPending || command))return;operation=op;action=row;++editRequests;if(simulatePending){tryOnCustomPending=true;command=39;}}
void ClothingEditNameSearch(const std::string& query){tryOnCustom.nameSearchQuery=query;ClothingEditRequest(13);}
void ClothingEditSetChecked(std::size_t row,bool checked){requestedChecked=checked;ClothingEditRequest(8,row);}
namespace WorldModel {
unsigned requests{},clears{},messages{};Item item;unsigned session{};
void Request(const Item& i,unsigned n){++requests;item=i;session=n;}
void ClearRequest(){++clears;}
void* previewView=reinterpret_cast<void*>(1);
void* View(){return previewView;}float Aspect(){return 1;}std::string Message(){++messages;return "No world model.";}
}
#include "PresetNameUI.inc"
#include "ClothingEditorUI.inc"
}
void Check(bool condition,const char* message){if(!condition)throw std::runtime_error(message);}
Record Find(const std::string& text){for(auto& r:controls)if(r.label==text)return r;throw std::runtime_error("Missing control: "+text);}
void Frame(){Gallery::columnClock+=16;controls.clear();rectOwners.clear();photoRectCalls.clear();modelFillCalls.clear();modelLineCalls.clear();drawnModelText.clear();captionColours.clear();ImGui::NewFrame();ImGui::SetNextWindowPos({0,0});ImGui::SetNextWindowSize({ImGui::GetIO().DisplaySize.x*.53f,ImGui::GetIO().DisplaySize.y});ImGui::Begin("Background",nullptr,ImGuiWindowFlags_NoTitleBar|Gallery::ClothingEditorBackgroundFlags(Gallery::clothingEditorInput));if(firstUseTest)Gallery::RenderUpgradeChoice();else UI::Button("Background button");ImGui::End();if(!firstUseTest)Gallery::RenderTryOnDialogs();ImGui::Render();Gallery::padEvents.clear();Gallery::rawPadEdges=0;}
void RightClick(const std::string& label){auto r=Find(label);auto& io=ImGui::GetIO();io.AddMousePosEvent(r.rect.GetCenter().x,r.rect.GetCenter().y);Frame();io.AddMouseButtonEvent(1,true);Frame();io.AddMouseButtonEvent(1,false);Frame();}
void Click(const std::string& label){auto r=Find(label);auto& io=ImGui::GetIO();io.AddMousePosEvent(r.rect.GetCenter().x,r.rect.GetCenter().y);Frame();io.AddMouseButtonEvent(0,true);Frame();io.AddMouseButtonEvent(0,false);Frame();}
int main(){try {
    ImGui::CreateContext();auto& io=ImGui::GetIO();io.IniFilename=nullptr;io.DisplaySize={2560,1440};io.DeltaTime=1.f/60.f;
    io.ConfigFlags|=ImGuiConfigFlags_NavEnableKeyboard|ImGuiConfigFlags_NavEnableGamepad;io.BackendFlags|=ImGuiBackendFlags_HasGamepad;
    unsigned char* pixels;int width,height;io.Fonts->GetTexDataAsRGBA32(&pixels,&width,&height);
    auto& s=Gallery::tryOnCustom;s.session=1;s.ready=true;s.appearanceOnly=true;s.rows={{"A.esp",1,"Top A","armor"},{"B.esp",2,"Top B","armor"}};
    s.history.slots={4,4};s.history.current.selected={true,false};s.history.Normalize(s.history.current);s.visibleRows={0,1};
    Frame();Frame();
    Check(Gallery::captureAllowed,"Ready editor permits capture without closing");
    Check(!Gallery::editorShowNames && std::none_of(controls.begin(),controls.end(),[](const auto& r){return r.label=="Search equipment###editSearch";}),"Search must be hidden by default");
    Click("Equipment name search");Check(Gallery::editorShowNames && Gallery::saves==1,"Names checkbox persists preference");Find("Search equipment###editSearch");
    Click("Equipment name search");Check(!Gallery::editorShowNames,"Names may be hidden again");
    Check(std::abs(Find("Filter###editPluginSearch").fieldWidth-Find("Plugin###editPlugin").fieldWidth)<.1f,"Editor plugin input and combo share the same visible field width");
    Check(!Find("Undo").enabled && !Find("Redo").enabled,"Empty history buttons must be disabled");
    Check(std::abs(Find("Favorite plugins").rect.Min.y-Find("Filter###editPluginSearch").rect.Min.y)<2,"History stays beside plugin search");
    Click("Background button");
    auto& windows=ImGui::GetCurrentContext()->Windows;
    Check(std::find(windows.begin(),windows.end(),ImGui::FindWindowByName("Background"))<std::find(windows.begin(),windows.end(),ImGui::FindWindowByName("Edit outfit###tryOnCustom")),"Background focus must not cover editor");
    Click("[32] Top B");
    Check(Gallery::operation==0 && Gallery::action==1,"Click must request this row only");
    s.history.current.selected={false,true};Frame();Click("[Worn] [32] Top B");
    Check(Gallery::operation==0 && Gallery::action==1,"Clicking worn row must toggle the same row");
    Check(Gallery::WorldModel::requests>0 && Gallery::WorldModel::session==s.session,"Hovered rows request a model using session identifiers");
    auto rightRequests=Gallery::editRequests;RightClick("[Worn] [32] Top B");
    Check(Gallery::editRequests==rightRequests+1 && Gallery::operation==12 && Gallery::action==1,"Right click toggles worn-part lock instead of removal");
    const auto lockSelection=s.history.current.selected;const auto lockUndo=s.history.undo.size();
    Gallery::ToggleClothingPartLock(s.locked,s.history.current.selected,1);Frame();Frame();Find("[Locked] [Worn] [32] Top B");
    Check(s.history.current.selected==lockSelection && s.history.undo.size()==lockUndo,"Lock marker changes without equipping or adding Undo history");
    RightClick("[Locked] [Worn] [32] Top B");Check(Gallery::operation==12,"Right click on locked part requests unlock");Gallery::ToggleClothingPartLock(s.locked,s.history.current.selected,1);Frame();Frame();
    rightRequests=Gallery::editRequests;RightClick("[32] Top A");Check(Gallery::editRequests==rightRequests,"Right click on unselected row never equips it");

    Check(std::find(textLabels.begin(),textLabels.end(),"World model")==textLabels.end(),"Model preview has no heading");
    ImGuiWindow* compactModel=nullptr;
    for(auto* w:ImGui::GetCurrentContext()->Windows)if(std::string(w->Name).find("/ClothingWorldModel")!=std::string::npos && w->Active)compactModel=w;
    Check(compactModel && compactModel->Size.x>ImGui::FindWindowByName("Edit outfit###tryOnCustom")->Size.x*.34f && compactModel->Size.x<ImGui::FindWindowByName("Edit outfit###tryOnCustom")->Size.x*.39f && compactModel->Size.y<=compactModel->Size.x+1,"Preview remains a compact square at the right");
    bool ownBorder=false;
    for(std::size_t n=0;n<photoRectCalls.size();++n) {
        const auto& rect=photoRectCalls[n];
        if(rectOwners[n]==compactModel->DrawList && std::abs(rect.minimum.x-compactModel->Pos.x-1.f)<.1f && std::abs(rect.maximum.y-compactModel->Pos.y-compactModel->Size.y+1.f)<.1f)ownBorder=true;
    }
    Check(ownBorder,"World-model border is drawn in its own overlay child, above underlying thumbnail windows");
    Check(!(compactModel->ChildFlags&ImGuiChildFlags_Border) && (compactModel->Flags&ImGuiWindowFlags_NoBackground),"Native parent-side model decorations are disabled");
    Check(std::any_of(modelFillCalls.begin(),modelFillCalls.end(),[&](const auto& rect){return rect.minimum.x==compactModel->Pos.x && rect.minimum.y==compactModel->Pos.y && rect.maximum.x==compactModel->Pos.x+compactModel->Size.x && rect.maximum.y==compactModel->Pos.y+compactModel->Size.y && (rect.colour>>24)==255;}),"Preview paints an opaque background covering the full model window");
    Check(Gallery::WorldModel::messages==0,"Preview does not request status text");
    Gallery::WorldModel::previewView=nullptr;Frame();
    Check(!compactModel->Active,"No empty preview window while a model is loading");
    Gallery::WorldModel::previewView=reinterpret_cast<void*>(1);Frame();
    s.wearingSeen={true,true};
    auto hasWorn=[] {return std::any_of(controls.begin(),controls.end(),[](const auto& r){return r.label.ends_with("##wornPart");});};
    auto* rowsWindow=static_cast<ImGuiWindow*>(nullptr);
    for(auto* candidate:ImGui::GetCurrentContext()->Windows)if(std::string(candidate->Name).find("EditClothingRows")!=std::string::npos)rowsWindow=candidate;
    Check(rowsWindow!=nullptr,"Candidate content window exists");
    const auto candidateWidth=rowsWindow->Size.x;
    Check(compactModel->Pos.x+compactModel->Size.x<=rowsWindow->Pos.x+rowsWindow->Size.x-ImGui::GetStyle().ScrollbarSize,"Model leaves the scrollbar gutter uncovered");
    Check(std::abs(compactModel->Pos.y+compactModel->Size.y*.5f-rowsWindow->Pos.y-rowsWindow->Size.y*.5f)<2.f,"Model is centered vertically beside equipment rows");
    io.AddMousePosEvent(rowsWindow->Pos.x+rowsWindow->Size.x*.8f,rowsWindow->Pos.y+rowsWindow->Size.y*.2f);for(int settle=0;settle<15;++settle)Frame();
    Check(hasWorn(),"Hovering content right side opens worn list");
    Check(std::none_of(controls.begin(),controls.end(),[](const auto& c){return c.label=="[32] Top A##wornPart";}),"Earlier worn items must not accumulate in a new panel opening");
    auto* modelWindow=ImGui::FindWindowByName("Edit outfit###tryOnCustom/ClothingWorldModel");
    Check(!modelWindow || !modelWindow->Active,"Worn panel takes priority over model display");
    Check(rowsWindow->Size.x==candidateWidth,"Hover overlay must not shrink candidate area");
    Click("[32] Top B##wornPart");Check(Gallery::operation==8 && Gallery::action==1 && !Gallery::requestedChecked,"Worn checkbox requests explicit removal");
    Check(std::find(textLabels.begin(),textLabels.end(),"Current equipment ON/OFF")!=textLabels.end(),"Worn panel names its direct ON/OFF role");
    Check(compactModel->Active && compactModel->Pos.x+compactModel->Size.x<rowsWindow->Pos.x+rowsWindow->Size.x*.5f && Gallery::WorldModel::item.name=="Top B","Mouse worn equipment shows its model on the left");
    s.history.SetEnabled(1,false);Frame();Find("[32] Top B##wornPart");
    Click("[32] Top B##wornPart");Check(Gallery::operation==8 && Gallery::action==1 && Gallery::requestedChecked,"Removed part remains available for restoring");
    s.history.SetEnabled(1,true);
    io.AddMousePosEvent(rowsWindow->Pos.x+10,rowsWindow->Pos.y+10);Frame();Frame();
    Check(!hasWorn() && rowsWindow->Size.x==candidateWidth,"Moving to left hides overlay without reflow");
    // Only explicit part operations enter the MRU; no hover/opening defaults.
    io.AddMousePosEvent(rowsWindow->Pos.x+rowsWindow->Size.x*.8f,rowsWindow->Pos.y+rowsWindow->Size.y*.6f);for(int settle=0;settle<15;++settle)Frame();
    Check(std::none_of(controls.begin(),controls.end(),[](const auto& c){return c.label=="[32] Top B##recentPart";}),"Equipped parts are hidden in history");
    Check(std::find(textLabels.begin(),textLabels.end(),"Selection history")!=textLabels.end(),"History heading is short");
    const auto currentB=Find("[32] Top B##wornPart");
    s.history.SetEnabled(1,false);Frame();Frame();
    Check(!Find("[32] Top B##wornPart").checked && Find("[32] Top B##wornPart").rect.Min.y==currentB.rect.Min.y,"Unchecked current equipment keeps its row and position");
    Check(std::none_of(controls.begin(),controls.end(),[](const auto& c){return c.label=="[32] Top B##recentPart";}),"Removed current item cannot appear twice during one panel opening");
    io.AddMousePosEvent(rowsWindow->Pos.x+10,rowsWindow->Pos.y+10);Frame();Frame();
    io.AddMousePosEvent(rowsWindow->Pos.x+rowsWindow->Size.x*.8f,rowsWindow->Pos.y+rowsWindow->Size.y*.6f);for(int settle=0;settle<15;++settle)Frame();Find("[32] Top B##recentPart");
    Check(std::none_of(controls.begin(),controls.end(),[](const auto& c){return c.label=="[32] Top A##recentPart";}),"Opening gear and hover-only parts are not recorded");
    io.AddMousePosEvent(rowsWindow->Pos.x+10,rowsWindow->Pos.y+10);Frame();Frame();
    Click("[32] Top A");
    io.AddMousePosEvent(rowsWindow->Pos.x+rowsWindow->Size.x*.8f,rowsWindow->Pos.y+rowsWindow->Size.y*.6f);for(int settle=0;settle<15;++settle)Frame();
    Check(Find("[32] Top A##recentPart").rect.Min.y<Find("[32] Top B##recentPart").rect.Min.y,"Recent explicit selection appears first");
    const auto retainedState=s;s.visibleRows={};s.history.current.selected={false,false};s.wearingSeen={false,false};Frame();Frame();
    const auto historyRequests=Gallery::editRequests;
    const auto historyItem=Find("[32] Top B##recentPart");
    io.AddMousePosEvent(historyItem.rect.GetCenter().x,historyItem.rect.GetCenter().y);Frame();
    io.AddMouseButtonEvent(0,true);Frame();
    for(int held=0;held<4;++held){Frame();Find("[32] Top B##recentPart");}
    io.AddMouseButtonEvent(0,false);Frame();Find("[32] Top B##recentPart");
    Check(Gallery::editRequests==historyRequests+1 && Gallery::operation==8 && Gallery::action==1 && Gallery::requestedChecked,"History can restore a part outside the visible catalog");
    const auto historyA=Find("[32] Top A##recentPart");
    s.history.SetEnabled(1,true);Frame();Frame();
    Check(Find("[32] Top B##recentPart").checked && Find("[32] Top B##recentPart").rect.Min.y==historyItem.rect.Min.y && Find("[32] Top A##recentPart").rect.Min.y==historyA.rect.Min.y,"Equipped history item stays in place with its check mark");
    Check(std::none_of(controls.begin(),controls.end(),[](const auto& c){return c.label=="[32] Top B##wornPart";}),"History selection cannot grow current equipment while open");
    Click("[32] Top B##recentPart");Check(!Gallery::requestedChecked,"Same history position can immediately request OFF");
    s.history.SetEnabled(1,false);Frame();Frame();Check(!Find("[32] Top B##recentPart").checked,"History check tracks OFF without moving");
    io.AddMousePosEvent(rowsWindow->Pos.x+10,rowsWindow->Pos.y+10);Frame();Frame();
    io.AddMousePosEvent(rowsWindow->Pos.x+rowsWindow->Size.x*.8f,rowsWindow->Pos.y+rowsWindow->Size.y*.6f);for(int settle=0;settle<15;++settle)Frame();
    Check(Find("[32] Top B##recentPart").rect.Min.y<Find("[32] Top A##recentPart").rect.Min.y,"Closing and reopening applies the updated MRU order");
    s=retainedState;s.history.SetEnabled(1,true);
    io.AddMousePosEvent(rowsWindow->Pos.x+10,rowsWindow->Pos.y+10);Frame();Frame();
    const auto shortState=s;
    for(int n=2;n<120;++n){s.rows.push_back({"Many.esp",static_cast<unsigned>(n),"Additional clothing "+std::to_string(n),"armor"});s.history.slots.push_back(4);s.visibleRows.push_back(n);}
    s.history.Normalize(s.history.current);Frame();Frame();
    Check(rowsWindow->ScrollbarY,"Long catalog has a vertical scrollbar");
    const float scrollHitWidth=rowsWindow->ScrollbarSizes.x;
    Check(scrollHitWidth>=ImGui::GetStyle().ScrollbarSize*1.09f && scrollHitWidth<ImGui::GetStyle().ScrollbarSize*1.2f,"Editor scrollbar is modestly wider than global style and narrower than the prior trial");
    auto scrollbarRequests=Gallery::editRequests;
    io.AddMousePosEvent(rowsWindow->Pos.x+rowsWindow->Size.x-scrollHitWidth+4,rowsWindow->Pos.y+rowsWindow->Size.y*.75f);Frame();
    io.AddMouseButtonEvent(0,true);Frame();io.AddMouseButtonEvent(0,false);Frame();Frame();
    if(!(rowsWindow->Scroll.y>0 && Gallery::editRequests==scrollbarRequests))std::cerr<<"bar width="<<scrollHitWidth<<" scroll="<<rowsWindow->Scroll.y<<" max="<<rowsWindow->ScrollMax.y<<" requests="<<Gallery::editRequests<<" old="<<scrollbarRequests<<" active="<<GImGui->ActiveId<<"\n";
    Check(rowsWindow->Scroll.y>0 && Gallery::editRequests==scrollbarRequests,"Expanded scrollbar left edge scrolls without selecting equipment");
    ImGui::SetScrollY(rowsWindow,0);Frame();Frame();

    io.AddMousePosEvent(rowsWindow->Pos.x+rowsWindow->Size.x*.8f,rowsWindow->Pos.y+rowsWindow->Size.y*.2f);for(int settle=0;settle<15;++settle)Frame();
    ImGuiWindow* wornWindow=nullptr;
    for(auto* window:ImGui::GetCurrentContext()->Windows)if(std::string(window->Name).find("ClothingWornPanel")!=std::string::npos)wornWindow=window;
    Check(wornWindow && wornWindow->Active && wornWindow->Pos.x+wornWindow->Size.x<=rowsWindow->Pos.x+rowsWindow->Size.x-ImGui::GetStyle().ScrollbarSize,"Worn overlay leaves catalog scrollbar exposed");
    const auto longCatalog=s;
    io.AddMousePosEvent(rowsWindow->Pos.x+10,rowsWindow->Pos.y+10);Frame();Frame();
    s.history.current.selected.assign(s.rows.size(),true);
    io.AddMousePosEvent(rowsWindow->Pos.x+rowsWindow->Size.x*.8f,rowsWindow->Pos.y+rowsWindow->Size.y*.2f);
    for(int settle=0;settle<15;++settle)Frame();
    Check(wornWindow->Active && wornWindow->ScrollbarY,"Long current equipment list has its own scrollbar");
    const auto beforePanelScrollRequests=Gallery::editRequests;
    io.AddMousePosEvent(wornWindow->Pos.x+wornWindow->Size.x-wornWindow->ScrollbarSizes.x*.5f,wornWindow->Pos.y+wornWindow->Size.y*.75f);Frame();
    io.AddMouseButtonEvent(0,true);Frame();
    for(int held=0;held<4;++held){Frame();Check(wornWindow->Active && hasWorn(),"Holding overlay scrollbar keeps current/history panel open");}
    io.AddMouseButtonEvent(0,false);Frame();Frame();
    Check(wornWindow->Scroll.y>0 && Gallery::editRequests==beforePanelScrollRequests,"Overlay scrollbar scrolls without selecting equipment");
    io.AddMousePosEvent(rowsWindow->Pos.x+10,rowsWindow->Pos.y+10);Frame();Frame();s=longCatalog;
    io.AddMousePosEvent(rowsWindow->Pos.x+rowsWindow->Size.x*.8f,rowsWindow->Pos.y+rowsWindow->Size.y*.2f);for(int settle=0;settle<15;++settle)Frame();
    io.AddMousePosEvent(rowsWindow->Pos.x+rowsWindow->Size.x-ImGui::GetStyle().ScrollbarSize*.5f,rowsWindow->Pos.y+rowsWindow->Size.y*.5f);Frame();Frame();
    Check(!hasWorn(),"Scrollbar gutter must not reopen worn overlay");
    io.AddMouseWheelEvent(0,-1);Frame();Frame();Check(rowsWindow->Scroll.y>0,"Exposed scrollbar area scrolls catalog");
    s=shortState;io.AddMousePosEvent(rowsWindow->Pos.x+10,rowsWindow->Pos.y+10);Frame();Frame();
    s.history.undo.push_back(s.history.current);s.history.redo.push_back(s.history.current);Frame();
    Click("Undo");Check(Gallery::operation==1,"Undo action");Click("Redo");Check(Gallery::operation==2,"Redo action");
    Click("Reset outfit");Check(Gallery::operation==3,"Reset action");
    Check(Find("Equipment name search").rect.Min.y<Find("Same sources").rect.Min.y,"Names checkbox moves above source controls");
    Click("Include wigs");Check(Gallery::editorIncludeWigs,"Wig source inclusion is optional");
    Click("Include wigs");
    const auto selectionBeforeSources=s.history.current.selected;
    Click("Same sources");Check(Gallery::operation==9,"Source button requests candidates only");
    Check(s.history.current.selected==selectionBeforeSources,"Source browsing keeps selected outfit");
    s.sourcePlugins={"Original.esp","UBE patch.esp"};Frame();Find("Plugin###editPlugin");
    s.sourcePlugins.clear();

    Gallery::randomPluginList=std::make_shared<const std::vector<Gallery::TryOnPluginChoice>>(std::vector<Gallery::TryOnPluginChoice>{{"A.esp","a.esp"},{"B.esp","b.esp"}});
    Click("Plugin###editPlugin");Frame();Find("B.esp");
    Gallery::clothingEditorBackRequested=true;Frame();Frame();
    s.plugin="A.esp";Frame();Click("Favorite plugins");Frame();Click("Add selected plugin");Frame();
    Check(Gallery::favoritePlugins==std::vector<std::string>{"A.esp"},"Favorite plugin is registered");
    Check(!Find("Add selected plugin").enabled,"Duplicate favorite is disabled");
    tooltipLabels.clear();const auto favoriteRow=Find("A.esp");
    io.AddMousePosEvent(favoriteRow.rect.GetCenter().x,favoriteRow.rect.GetCenter().y);Frame();Frame();
    Check(std::find(tooltipLabels.begin(),tooltipLabels.end(),"A.esp")==tooltipLabels.end(),"Favorite plugin rows do not duplicate their names in a tooltip");
    const auto removeButton=Find("X##removeFavorite");tooltipLabels.clear();io.AddMousePosEvent(removeButton.rect.GetCenter().x,removeButton.rect.GetCenter().y);Frame();Frame();
    Check(std::find(tooltipLabels.begin(),tooltipLabels.end(),"Remove from favorites")!=tooltipLabels.end(),"Remove button keeps its action tooltip");
    const auto priorOp=Gallery::operation;Gallery::clothingEditorBackRequested=true;Frame();Frame();
    Check(Gallery::operation==priorOp && ImGui::GetCurrentContext()->OpenPopupStack.empty(),"Back closes plugin list without cancelling the edit");
    s.plugin="B.esp";Frame();Click("Favorite plugins");Frame();Click("A.esp");Frame();
    Check(Gallery::operation==6 && s.plugin=="A.esp" && ImGui::GetCurrentContext()->OpenPopupStack.empty(),"Favorite selection requests catalog and closes popup");
    Click("Favorite plugins");Frame();Click("X##removeFavorite");Frame();
    Check(Gallery::favoritePlugins.empty(),"Favorite can be removed");
    Gallery::clothingEditorBackRequested=true;Frame();Frame();
    Click("...##wigSlots");Frame();Find("31");
    const auto beforeWigPopup=Gallery::operation;Gallery::clothingEditorBackRequested=true;Frame();Frame();
    Check(Gallery::operation==beforeWigPopup && ImGui::GetCurrentContext()->OpenPopupStack.empty(),"B closes wig settings only");
    // The new candidate settings fit inside the existing popup and persist immediately.
    Click("...##wigSlots");Frame();
    Check(Find("Race-compatible only").rect.Min.y>Find("Default (31, 41)").rect.Max.y,"Race filter sits below wig slot defaults");
    const auto filterSaves=Gallery::saves;
    Click("Race-compatible only");Check(!Gallery::editorRaceOnly && Gallery::saves>filterSaves,"Race filter changes are saved");
    Click("Race-compatible only");Click("Exclude base game and DLC");Check(Gallery::editorExcludeOfficial,"Official filter is optional");
    Click("Exclude base game and DLC");
    for(const auto& item:controls)if(item.label=="Race-compatible only" || item.label=="Exclude base game and DLC")Check(item.rect.Min.x>=0 && item.rect.Max.x<=io.DisplaySize.x && item.rect.Min.y>=0 && item.rect.Max.y<=io.DisplaySize.y,"Filter checkboxes fit display");
    Gallery::clothingEditorBackRequested=true;Frame();Frame();
    const auto filterState=s;
    s.wearingSeen={true,false};s.history.current.selected={true,false};s.compatibleRows={false,false};s.visibleRows={0,1};Frame();Frame();
    Find("[Worn] [32] Top A");
    Check(std::none_of(controls.begin(),controls.end(),[](const auto& c){return c.label=="[32] Top B";}),"Unselected incompatible candidate is hidden");
    Gallery::editorRaceOnly=false;Frame();Find("[32] Top B");
    s.visibleRows={1};Gallery::editorRaceOnly=true;Frame();Find("[Worn] [32] Top A");
    s.wearingSeen={true,true};s.visibleRows.clear();s.history.current.selected={true,false};Frame();Frame();
    const auto originalY=Find("[Worn] [32] Top A").rect.Min.y,addedY=Find("[32] Top B").rect.Min.y;
    s.history.current.selected={false,true};Frame();Frame();
    Check(Find("[32] Top A").rect.Min.y==originalY && Find("[Worn] [32] Top B").rect.Min.y==addedY,"Conflicting replacement keeps both row positions");
    s.history.current.selected={false,false};Frame();Frame();
    Check(Find("[32] Top A").rect.Min.y==originalY && Find("[32] Top B").rect.Min.y==addedY,"Both OFF items survive outside catalog and race filter");
    s=filterState;Frame();Frame();
    Gallery::Preset preset;preset.photo="sample.png";preset.name="Saved outfit";preset.items={s.rows[0]};Gallery::presets={preset};
    auto longName=preset;longName.photo="long.png";longName.name="A very long saved outfit name with several colors and accessories that cannot fit in a single thumbnail caption";
    Gallery::presets={longName};Gallery::presetNameLines=0;Gallery::editorShowNames=true;
    Click("Outfit sets");textLabels.clear();Frame();
    Check(std::any_of(textLabels.begin(),textLabels.end(),[](const auto& text){return text.starts_with("A very long") && text.find("...")!=std::string::npos && text.find('\n')==std::string::npos;}),"Legacy picker captions must use one-line truncation like main gallery");
    Gallery::presetNameLines=2;textLabels.clear();Frame();
    Check(std::any_of(textLabels.begin(),textLabels.end(),[](const auto& text){return text.starts_with("A very long") && text.find('\n')!=std::string::npos;}),"Explicit multiline setting remains supported");
    Click("Outfit sets");Gallery::presetNameLines=1;Gallery::editorShowNames=false;Gallery::presets={preset};Frame();
    Click("Outfit sets");Frame();Find("##editHeadIcon");Find("##editAccessoryIcon");
    io.AddMousePosEvent(rowsWindow->Pos.x+rowsWindow->Size.x*.8f,rowsWindow->Pos.y+rowsWindow->Size.y*.2f);for(int settle=0;settle<15;++settle)Frame();
    Check(!hasWorn(),"Photo chooser must not show worn overlay");
    Check(UI::lastColumns==6,"Picker must use current gallery columns and portrait setting");
    Check(Find("Apply this appearance").rect.Min.y==Find("Outfit sets").rect.Min.y,"Actions and picker share one row");
    const auto modelRequests=Gallery::WorldModel::requests;Frame();
    Check(Gallery::WorldModel::requests==modelRequests,"Photo picker must not request item models");
    Click("Saved outfit");
    Check(Gallery::operation==6 && s.candidatePreset && s.candidatePreset->photo=="sample.png","Photo selects candidates without applying an outfit");
    Check(s.history.current.selected[1],"Browsing a saved set must keep current selection");
    auto head=preset;head.name="Saved headgear";head.photo="head.png";head.slotMask=1;
    auto accessory=preset;accessory.name="Saved accessories";accessory.photo="accessory.png";accessory.accessories=true;
    Gallery::presets={preset,head,accessory};
    Click("##editHeadIcon");Frame();Click("Saved headgear");
    Check(Gallery::operation==7 && s.candidatePreset->photo=="head.png","Headgear photo applies immediately");
    Check(s.visibleRows==std::vector<std::size_t>({0,1}),"Headgear action keeps original candidate list");
    Frame();Find("Saved headgear"); // stays open after applying
    auto photoRequests=Gallery::editRequests;Click("Saved headgear");
    Check(Gallery::editRequests==photoRequests+1 && Gallery::operation==7,"Same photo can request toggle again without reopening");
    Find("Saved headgear");
    io.AddMousePosEvent(rowsWindow->Pos.x-5,rowsWindow->Pos.y+20);Frame();Frame();
    Find("Saved headgear"); // Leaving below/beside photos keeps the chooser open.
    RightClick("Saved headgear");

    Click("##editHeadIcon");Frame();
    auto headPhoto=Find("Saved headgear");io.AddMousePosEvent(headPhoto.rect.Min.x+20,headPhoto.rect.Min.y+20);Frame();Frame();
    ImGuiWindow* photoWindow=nullptr;
    for(auto* window:GImGui->Windows)if(window->Active && std::string(window->Name).find("ClothingPickerPhotos")!=std::string::npos)photoWindow=window;
    Check(photoWindow && photoWindow->Active,"Head photo region exists");
    const auto beforeDelayedClose=Gallery::editRequests;
    io.AddMousePosEvent(photoWindow->Pos.x+20,photoWindow->Pos.y-1);for(int wait=0;wait<5;++wait)Frame();Find("Saved headgear");
    io.AddMousePosEvent(headPhoto.rect.Min.x+20,headPhoto.rect.Min.y+20);Frame();Frame();Find("Saved headgear");
    io.AddMousePosEvent(photoWindow->Pos.x+20,photoWindow->Pos.y-1);for(int wait=0;wait<15;++wait)Frame();Find("Saved headgear");
    for(int wait=0;wait<10;++wait)Frame();Frame();
    Check(Gallery::editRequests==beforeDelayedClose && std::none_of(controls.begin(),controls.end(),[](const auto& c){return c.label=="Saved headgear";}),"Remaining above photos closes only after dwell without an equipment request");
    Click("##editHeadIcon");Frame();
    headPhoto=Find("Saved headgear");io.AddMousePosEvent(headPhoto.rect.GetCenter().x,headPhoto.rect.GetCenter().y);Frame();Frame();
    Gallery::testPreviewBounds={photoWindow->Pos.x,photoWindow->Pos.y-50,photoWindow->Pos.x+100,photoWindow->Pos.y};
    io.AddMousePosEvent(photoWindow->Pos.x+20,photoWindow->Pos.y-1);Frame();Frame();Find("Saved headgear"); // A floating preview above the photos is protected.
    Gallery::testPreviewBounds={};
    rightRequests=Gallery::editRequests;
    io.AddMousePosEvent(io.DisplaySize.x-50,io.DisplaySize.y*.5f);Frame();io.AddMouseButtonEvent(1,true);Frame();
    io.AddMousePosEvent(io.DisplaySize.x-80,io.DisplaySize.y*.55f);Frame();io.AddMouseButtonEvent(1,false);Frame();
    Find("Saved headgear");Check(Gallery::editRequests==rightRequests,"Right dragging the character preview leaves the chooser open and does not change clothing");
    RightClick("Saved headgear");
    Check(Gallery::editRequests==rightRequests && std::none_of(controls.begin(),controls.end(),[](const auto& c){return c.label=="Saved headgear";}),"Photo right click returns without applying photo or clearing underlying equipment");
    Click("##editAccessoryIcon");Frame();Click("Saved accessories");
    Check(Gallery::operation==7 && s.candidatePreset->photo=="accessory.png","Accessory photo applies immediately");
    Frame();Find("Saved accessories");
    photoRequests=Gallery::editRequests;Gallery::clothingEditorBackRequested=true;Frame();Frame();
    Check(Gallery::editRequests==photoRequests && std::none_of(controls.begin(),controls.end(),[](const auto& c){return c.label=="Saved accessories";}),"B leaves photo comparison without cancelling or applying again");
    Click("##editAccessoryIcon");Frame();rightRequests=Gallery::editRequests;RightClick("Saved accessories");
    Check(Gallery::editRequests==rightRequests && std::none_of(controls.begin(),controls.end(),[](const auto& c){return c.label=="Saved accessories";}),"Accessory photo right click also only returns");
    Click("Outfit sets");Frame();rightRequests=Gallery::editRequests;
    io.AddMousePosEvent(io.DisplaySize.x-50,io.DisplaySize.y*.5f);Frame();Frame();Find("Saved outfit");
    RightClick("Saved outfit");
    Check(Gallery::editRequests==rightRequests && std::none_of(controls.begin(),controls.end(),[](const auto& c){return c.label=="Saved outfit";}),"Outfit chooser right click returns without choosing a set or changing clothing");
    Click("##editAccessoryIcon");Frame();
    auto accessoryPhoto=Find("Saved accessories");io.AddMousePosEvent(accessoryPhoto.rect.GetCenter().x,accessoryPhoto.rect.GetCenter().y);Frame();Frame();
    for(auto* window:GImGui->Windows)if(window->Active && std::string(window->Name).find("ClothingPickerPhotos")!=std::string::npos)photoWindow=window;
    io.AddMousePosEvent(photoWindow->Pos.x+20,photoWindow->Pos.y+photoWindow->Size.y+1);Frame();Frame();Find("Saved accessories");
    for(int wait=0;wait<18;++wait)Frame();
    Check(std::none_of(controls.begin(),controls.end(),[](const auto& c){return c.label=="Saved accessories";}),"Remaining below photos closes accessory comparison after dwell");
    Gallery::pickerLibrary.labels[accessory.photo].exchangeSlots=4;
    Gallery::pickerLibrary.categories={{"favorites","Favorites"},{"casual","Casual"},{"jewels","Jewels",true}};
    Gallery::pickerLibrary.labels[preset.photo].categories={"favorites"};
    Gallery::pickerLibrary.labels[accessory.photo].categories={"jewels"};
    Click("Outfit sets");Frame();
    Click("Favorites##clothingTabfavorites");Frame();Find("Saved outfit");
    Gallery::padEvents={ImGuiKey_GamepadR1};Frame();Find("Casual##clothingTabcasual");
    Gallery::padEvents={ImGuiKey_GamepadL1};Frame();Find("Saved outfit");
    Gallery::padEvents={ImGuiKey_GamepadL2};Frame();Find("Saved headgear");
    Gallery::padEvents={ImGuiKey_GamepadR2};Frame();Find("Saved accessories");
    Gallery::padEvents={ImGuiKey_GamepadR2};Frame();Find("Saved accessories"); // cycles to custom accessory tab
    Click("Saved accessories");Check(s.candidatePreset->exchangeSlots==4,"Accessory photo must carry equipment manager selection");
    s.appearanceOnly=false;Frame();Click("Wear this outfit");Check(Gallery::operation==5,"Normal mode explicitly equips the edited outfit");
    s.appearanceOnly=true;Frame();Click("Apply this appearance");Check(Gallery::operation==5,"Appearance mode applies only the appearance");
    Click("Cancel and close");Check(Gallery::operation==4,"Cancel action");
    Gallery::tryOnCustomPending=true;Frame();Check(!Find("Apply this appearance").enabled && !Find("Cancel and close").enabled && !Gallery::captureAllowed,"Pending request blocks editing and capture");
    Gallery::tryOnCustomPending=false;
    for(auto size:{ImVec2{1920,1080},ImVec2{1280,720}}) {
        io.DisplaySize=size;Gallery::clothingEditorTop=size.y*.18f;Frame();Frame();
        for(const auto& control:controls)Check(control.rect.Min.x>=0 && control.rect.Max.x<=size.x && control.rect.Min.y>=0 && control.rect.Max.y<=size.y,"Controls must fit display");
        Check(Find("Undo").rect.Min.x>Find("Cancel and close").rect.Max.x,"History remains right of cancel");
    }
    Gallery::clothingEditorKeyboardBackRequested=true;Frame();Check(Gallery::operation==4,"Escape requests editor cancellation");
    Gallery::operation=-1;Gallery::tryOnCustomPending=true;Frame();
    auto* editor=ImGui::FindWindowByName("Edit outfit###tryOnCustom");
    const ImVec2 closePoint{editor->Pos.x+editor->Size.x-ImGui::GetStyle().FramePadding.x-ImGui::GetFontSize()*.5f,editor->TitleBarRect().GetCenter().y};
    io.AddMousePosEvent(closePoint.x,closePoint.y);Frame();io.AddMouseButtonEvent(0,true);Frame();io.AddMouseButtonEvent(0,false);Frame();
    Check(Gallery::operation==-1,"Title close waits for pending edit");
    Gallery::tryOnCustomPending=false;Frame();Check(Gallery::operation==4,"Title X cancels without closing gallery");

    { // Sort only the projected row IDs; transactions and selection stay intact.
        const auto beforeSort=s;s.rows={{"B.esp",10,"Sort feet","armor"},{"A.esp",11,"Sort head","armor"},{"C.esp",12,"Sort body","armor"},{"A.esp",13,"Sort arms","armor"}};
        s.visibleRows={0,1,2,3};s.compatibleRows={true,true,true,true};s.wearingSeen={true,true,true,true};
        s.history.slots={1u<<7,1u,1u<<2,1u<<3};s.history.current.selected={false,false,false,false};s.history.Normalize(s.history.current);
        io.AddMousePosEvent(-100,-100);Frame();Frame();
        const auto countBeforeSort=Gallery::editRequests;
        const auto inOrder=[&](const std::vector<std::string>& labels){float y=-1;for(const auto& label:labels){const auto next=Find(label).rect.Min.y;if(next<=y)return false;y=next;}return true;};
        Click("Body order");Frame();Frame();Check(inOrder({"[30] Sort head","[32] Sort body","[33] Sort arms","[37] Sort feet"}),"Body sort shows head body arms feet");
        Click("Slot order");Frame();Frame();Check(inOrder({"[30] Sort head","[32] Sort body","[33] Sort arms","[37] Sort feet"}),"Slot sort follows numeric slots");
        Click("Name order");Frame();Frame();Check(inOrder({"[33] Sort arms","[32] Sort body","[37] Sort feet","[30] Sort head"}),"Name order uses equipment names");
        Click("Default order");Frame();Frame();Check(inOrder({"[37] Sort feet","[30] Sort head","[32] Sort body","[33] Sort arms"}),"Default restores original order");
        Check(Gallery::editRequests==countBeforeSort && std::none_of(s.history.current.selected.begin(),s.history.current.selected.end(),[](bool v){return v;}),"Sorting never equips or edits history");
        for(auto display:{ImVec2{1920,1080},ImVec2{1280,720}}){io.DisplaySize=display;Frame();Frame();Check(Find("Default order").rect.Min.x>Find("Cancel and close").rect.Max.x && Find("Name order").rect.Max.x<Find("Undo").rect.Min.x,"Sort controls fit between cancel and history");}
        io.DisplaySize={1920,1080};s=beforeSort;Frame();Frame();
    }
    // Drive native ImGui navigation as well as the game's editor-only B bridge.
    Gallery::tryOnCustomVisible=false;Frame();Gallery::tryOnCustomVisible=true;
    io.DisplaySize={1920,1080};io.AddMousePosEvent(-100,-100);
    Gallery::operation=-1;Gallery::command=0;Gallery::tryOnCustomPending=false;
    s=shortState;s.history.current.selected={false,true};s.visibleRows={0,1};
    Gallery::pickerLibrary={};Gallery::presets={preset,head,accessory};Frame();Frame();
    auto focus=[&](const std::string& label,ImGuiWindow* window){
        const auto item=Find(label);ImGui::FocusWindow(window);
        ImRect relative=item.rect;relative.Translate({-window->Pos.x,-window->Pos.y});
        ImGui::SetNavID(item.id,ImGuiNavLayer_Main,window->ID,relative);
        GImGui->NavDisableHighlight=false;GImGui->NavDisableMouseHover=true;
        Frame();Frame();return item.id;
    };
    auto press=[&](ImGuiKey key){
        if(key==ImGuiKey_GamepadFaceRight)Gallery::clothingEditorBackRequested=true;
        io.AddKeyEvent(key,true);Gallery::padEvents={key};Frame();
        io.AddKeyEvent(key,false);Frame();Frame();
    };
    auto finish=[&]{
        if(Gallery::operation==0)s.history.Toggle(Gallery::action);
        else if(Gallery::operation==8)s.history.SetEnabled(Gallery::action,Gallery::requestedChecked);
        Gallery::tryOnCustomPending=false;Gallery::command=0;Frame();Frame();
    };
    // Start cycles all four modes, retaining the same row ID and child window.
    Click("Default order");io.AddMousePosEvent(-100,-100);Frame();Frame();
    const auto originalNames=std::array{s.rows[0].name,s.rows[1].name};s.rows[0].name="Zulu";s.rows[1].name="Alpha";Frame();Frame();
    const auto sortRow=focus("[32] Zulu",rowsWindow);const auto sortRequests=Gallery::editRequests;
    for(int n=0;n<4;++n){
        press(ImGuiKey_GamepadStart);
        Check(GImGui->NavId==sortRow && GImGui->NavWindow==rowsWindow && !GImGui->NavWindowingTarget && Gallery::editRequests==sortRequests,"Start sorts without moving focus, opening window switcher or applying equipment");
        Check((Find("[32] Zulu").rect.Min.y>Find("[Worn] [32] Alpha").rect.Min.y)==(n==2),"Start reaches name order and loops back to basic");
    }
    s.rows[0].name=originalNames[0];s.rows[1].name=originalNames[1];Frame();Frame();
    const auto rowId=focus("[32] Top A",rowsWindow);
    // Native keyboard focus and a different hovered row must publish one
    // request per frame, otherwise the async loader debounce never expires.
    const auto hoverB=Find("[Worn] [32] Top B");
    io.AddMousePosEvent(hoverB.rect.Min.x+30,hoverB.rect.Min.y+5);Frame();Frame();
    const auto requestsBefore=Gallery::WorldModel::requests;Frame();
    Check(Gallery::WorldModel::requests==requestsBefore+1 && Gallery::WorldModel::item.name=="Top B","Mouse hover wins over a different focused model with one request");
    io.AddMousePosEvent(-100,-100);Frame();focus("[32] Top A",rowsWindow);
    const auto bottomRow=focus("[Worn] [32] Top B",rowsWindow);
    auto boundaryRequests=Gallery::editRequests;
    for(auto key:{ImGuiKey_GamepadDpadDown,ImGuiKey_GamepadLStickDown}) {
        for(int n=0;n<3;++n)press(key);
        Check(GImGui->NavWindow==rowsWindow && GImGui->NavId==bottomRow,"Down at final visible equipment row stays put");
        io.AddKeyEvent(key,true);for(int n=0;n<45;++n)Frame();io.AddKeyEvent(key,false);Frame();Frame();
        Check(GImGui->NavWindow==rowsWindow && GImGui->NavId==bottomRow,"Held Down cannot wrap equipment cursor");
    }
    press(ImGuiKey_GamepadDpadUp);Check(GImGui->NavId==rowId,"Up from bottom still reaches previous equipment");
    for(int n=0;n<3;++n)press(ImGuiKey_GamepadDpadUp);
    Check(GImGui->NavWindow==rowsWindow && GImGui->NavId==rowId,"Up at first equipment row stays put");
    press(ImGuiKey_GamepadDpadDown);Check(GImGui->NavId==bottomRow,"Interior Down still reaches next equipment");
    Check(Gallery::editRequests==boundaryRequests,"Boundary navigation never changes clothing");
    focus("[32] Top A",rowsWindow);
    Gallery::simulatePending=true;auto requestCount=Gallery::editRequests;
    press(ImGuiKey_GamepadFaceDown);
    Check(Gallery::editRequests==requestCount+1 && Gallery::operation==0 && Gallery::action==0,"Native A selects focused equipment once");
    Frame();Frame();finish();
    Check(GImGui->NavWindow==rowsWindow && GImGui->NavId==rowId,"Row cursor survives pending disable and Worn label change");
    press(ImGuiKey_GamepadFaceDown);
    Check(Gallery::editRequests==requestCount+2 && Gallery::operation==0 && Gallery::action==0,"A can toggle same row again without moving cursor");
    finish();s.history.current.selected={false,true};Frame();
    Gallery::simulatePending=false;
    press(ImGuiKey_GamepadDpadRight);
    Check(GImGui->NavWindow && std::string(GImGui->NavWindow->Name).find("ClothingWornPanel")!=std::string::npos,"Right enters current appearance panel");
    Check(Gallery::WorldModel::item.name=="Top B","Focused worn equipment requests its own world model");
    Check(compactModel->Active && compactModel->Pos.x+compactModel->Size.x<wornWindow->Pos.x,"Worn model appears on the left without covering worn controls");
    Check((compactModel->Flags&ImGuiWindowFlags_NoInputs)==ImGuiWindowFlags_NoInputs,"Model overlay never takes mouse or pad input");
    tooltipLabels.clear();Frame();
    Check(std::none_of(tooltipLabels.begin(),tooltipLabels.end(),[](const auto& text){return text.find("Top B")!=std::string::npos;}),"Gamepad worn focus does not duplicate equipment name tooltip");
    const auto nativeRecentRequests=Gallery::editRequests;
    press(ImGuiKey_GamepadDpadDown);
    Check(GImGui->NavId==Find("[32] Top A##recentPart").id,"Down enters selection history after current equipment");
    press(ImGuiKey_GamepadFaceDown);
    Check(Gallery::editRequests==nativeRecentRequests+1 && Gallery::operation==8 && Gallery::action==0 && Gallery::requestedChecked,"Controller A restores the focused history item");
    const auto nativeHistoryRow=Find("[32] Top A##recentPart");
    s.history.SetEnabled(0,true);Frame();Frame();Frame();
    Check(Find("[32] Top A##recentPart").checked && Find("[32] Top A##recentPart").rect.Min.y==nativeHistoryRow.rect.Min.y,"Restored history stays checked at its original position");
    Check(GImGui->NavId==nativeHistoryRow.id,"Controller focus stays on the same history checkbox after ON");
    Check(std::none_of(controls.begin(),controls.end(),[](const auto& c){return c.label=="[32] Top A##wornPart";}),"Controller history ON cannot duplicate an item into current equipment");
    press(ImGuiKey_GamepadFaceDown);Check(!Gallery::requestedChecked,"Controller A can turn OFF the same unmoved history row");s.history.SetEnabled(0,false);Frame();Frame();
    Check(GImGui->NavId==nativeHistoryRow.id && !Find("[32] Top A##recentPart").checked,"Controller focus remains stable after OFF");
    press(ImGuiKey_GamepadDpadLeft);
    Check(GImGui->NavWindow==rowsWindow && GImGui->NavId==rowId,"Left restores equipment cursor");
    requestCount=Gallery::editRequests;press(ImGuiKey_GamepadFaceRight);
    Check(Gallery::editRequests==requestCount && GImGui->NavWindow==editor,"B from equipment returns to editor controls");
    Click("Favorite plugins");Frame();requestCount=Gallery::editRequests;
    press(ImGuiKey_GamepadFaceRight);
    Check(Gallery::editRequests==requestCount && GImGui->OpenPopupStack.empty(),"Native B closes favorites without cancelling editor");
    Gallery::favoritePlugins={"A.esp","B.esp"};
    s.plugin="C.esp";s.sourcePlugins.clear();
    focus("Favorite plugins",editor);requestCount=Gallery::editRequests;
    press(ImGuiKey_GamepadFaceDown);Frame();Frame();
    ImGuiWindow* favoriteChild=nullptr;for(auto* w:GImGui->Windows)if(w->Active && std::string(w->Name).find("FavoritePluginRows")!=std::string::npos)favoriteChild=w;
    Check(favoriteChild && (favoriteChild->Flags&ImGuiWindowFlags_NavFlattened),"Favorites use native flat navigation without a child-frame entry");
    Check(Gallery::editRequests==requestCount && !GImGui->OpenPopupStack.empty(),"Opening favorites with A does not select a plugin");
    focus("Add selected plugin",favoriteChild->ParentWindow);
    press(ImGuiKey_GamepadDpadDown);
    Check(GImGui->NavId==Find("A.esp").id,"Down moves directly from add button to first favorite without entering a frame");
    press(ImGuiKey_GamepadDpadRight);
    const auto firstRemove=Find("X##removeFavorite").id;
    Check(GImGui->NavId==firstRemove,"Right directly reaches the favorite removal button");
    press(ImGuiKey_GamepadDpadDown);
    Check(GImGui->NavId!=firstRemove && Gallery::editRequests==requestCount,"Down navigates favorite rows without selecting or deleting");
    press(ImGuiKey_GamepadFaceRight);Check(GImGui->OpenPopupStack.empty() && Gallery::editRequests==requestCount,"B closes favorites without affecting equipment");
    Gallery::favoritePlugins.clear();
    for(const auto& opener:std::vector<std::string>{"Outfit sets","Outfit sets","##editHeadIcon","##editAccessoryIcon"}) {
        focus(opener,editor);requestCount=Gallery::editRequests;
        press(ImGuiKey_GamepadFaceDown);Frame();Frame();
        Check(Gallery::editRequests==requestCount,"Opening A cannot also select cached photo");
        Check(std::any_of(controls.begin(),controls.end(),[](const auto& c){return c.label.starts_with("Saved ");}),"Reopened photo chooser stays visible");
        press(ImGuiKey_GamepadFaceRight);
        Check(Gallery::editRequests==requestCount && GImGui->NavWindow==editor,"B from photos returns to editor controls");
    }
    io.AddMousePosEvent(-100,-100);Frame();
    focus("##editHeadIcon",editor);press(ImGuiKey_GamepadFaceDown);Frame();
    // First A enters the photos from the tab strip, the second applies.
    press(ImGuiKey_GamepadFaceDown);Gallery::simulatePending=true;
    requestCount=Gallery::editRequests;press(ImGuiKey_GamepadFaceDown);
    Check(Gallery::editRequests==requestCount+1 && Gallery::operation==7,"Native pad applies partial photo once and keeps comparison open");
    Frame();Find("Saved headgear");
    press(ImGuiKey_GamepadFaceDown);Check(Gallery::editRequests==requestCount+1,"Pending photo application blocks another A");
    Gallery::tryOnCustomPending=false;Gallery::command=0;Frame();Frame();
    press(ImGuiKey_GamepadFaceDown);Check(Gallery::editRequests==requestCount+2 && Gallery::operation==7,"Native A toggles same photo after pending completes");
    requestCount=Gallery::editRequests;press(ImGuiKey_GamepadFaceRight);
    Check(Gallery::editRequests==requestCount,"B during pending comparison only returns to editor");
    Gallery::tryOnCustomPending=false;Gallery::command=0;Gallery::simulatePending=false;Frame();Frame();
    // Editor shoulder shortcuts only navigate; an opening A cannot confirm.
    focus("[32] Top A",rowsWindow);requestCount=Gallery::editRequests;
    const auto originRowId=GImGui->NavId;
    press(ImGuiKey_GamepadR1);press(ImGuiKey_GamepadR1);
    Check(GImGui->NavWindow==rowsWindow && GImGui->NavId==originRowId && Gallery::editRequests==requestCount,"RB round-trip returns to the original text candidate without editing");
    press(ImGuiKey_GamepadL1);
    Check(GImGui->NavWindow==editor && GImGui->NavId==Find("Apply this appearance").id && Gallery::editRequests==requestCount,"LB focuses action row without applying or cancelling");
    press(ImGuiKey_GamepadDpadRight);
    Check(GImGui->NavId==Find("Reset outfit").id && Gallery::editRequests==requestCount,"Native Right replaces RB along the action row");
    press(ImGuiKey_GamepadR1);
    Check(GImGui->NavWindow && std::string(GImGui->NavWindow->Name).find("ClothingWornPanel")!=std::string::npos && Gallery::editRequests==requestCount,"RB enters equipment without changing clothing");
    press(ImGuiKey_GamepadR1);
    Check(GImGui->NavWindow==editor && GImGui->NavId==Find("Reset outfit").id && Gallery::editRequests==requestCount,"RB returns to the exact upper control that opened the panel");
    press(ImGuiKey_GamepadR1);press(ImGuiKey_GamepadL1);
    Check(GImGui->NavWindow==editor && GImGui->NavId==Find("Apply this appearance").id,"LB returns from equipment to upper controls");
    io.AddKeyEvent(ImGuiKey_GamepadR1,true);io.AddKeyEvent(ImGuiKey_GamepadFaceDown,true);Gallery::padEvents={ImGuiKey_GamepadR1,ImGuiKey_GamepadFaceDown};Frame();
    Check(Gallery::editRequests==requestCount,"RB plus A cannot execute the previously focused commit button");
    io.AddKeyEvent(ImGuiKey_GamepadR1,false);io.AddKeyEvent(ImGuiKey_GamepadFaceDown,false);Frame();Frame();
    Check(Gallery::editRequests==requestCount && GImGui->NavWindow && std::string(GImGui->NavWindow->Name).find("ClothingWornPanel")!=std::string::npos,"RB plus A enters equipment without toggling a row");
    press(ImGuiKey_GamepadFaceRight);
    focus("##editAccessoryIcon",editor);press(ImGuiKey_GamepadL1);Check(GImGui->NavId==Find("##editHeadIcon").id,"LB follows the current upper control");

    focus("[32] Top A",rowsWindow);requestCount=Gallery::editRequests;
    io.AddKeyEvent(ImGuiKey_GamepadL1,true);io.AddKeyEvent(ImGuiKey_GamepadFaceDown,true);Gallery::padEvents={ImGuiKey_GamepadL1,ImGuiKey_GamepadFaceDown};Frame();
    Check(Gallery::editRequests==requestCount,"LB plus A cannot toggle old row or execute commit on transition");
    io.AddKeyEvent(ImGuiKey_GamepadL1,false);io.AddKeyEvent(ImGuiKey_GamepadFaceDown,false);Frame();Frame();
    press(ImGuiKey_GamepadFaceDown);Check(Gallery::editRequests==requestCount+1 && Gallery::operation==5,"Separate A explicitly executes focused commit");
    for(auto key:{ImGuiKey_GamepadL2,ImGuiKey_GamepadR2}) {
        focus("[32] Top A",rowsWindow);requestCount=Gallery::editRequests;
        press(key);Frame();Find(key==ImGuiKey_GamepadL2?"Saved headgear":"Saved accessories");
        Check(Gallery::editRequests==requestCount,"Trigger opens partial photo scope without applying a set");
        press(ImGuiKey_GamepadFaceRight);Check(Gallery::editRequests==requestCount,"B from trigger-opened photos returns without action");
    }
    focus("[32] Top A",rowsWindow);requestCount=Gallery::editRequests;
    io.AddKeyEvent(ImGuiKey_GamepadL2,true);io.AddKeyEvent(ImGuiKey_GamepadFaceDown,true);Gallery::padEvents={ImGuiKey_GamepadL2,ImGuiKey_GamepadFaceDown};Frame();
    Check(Gallery::editRequests==requestCount,"LT opening A cannot also choose photo or toggle row");
    io.AddKeyEvent(ImGuiKey_GamepadL2,false);io.AddKeyEvent(ImGuiKey_GamepadFaceDown,false);Frame();Frame();press(ImGuiKey_GamepadFaceRight);
    // Several rows: horizontal navigation in view must not center the selected row.
    Gallery::presets.clear();
    for(int n=0;n<60;++n){auto card=preset;card.name="Grid"+std::to_string(n);card.photo="grid"+std::to_string(n)+".png";Gallery::presets.push_back(card);}
    Gallery::editorShowNames=true;Gallery::presetNameLines=0;
    focus("Outfit sets",editor);press(ImGuiKey_GamepadFaceDown);Frame();
    ImGuiWindow* photos=nullptr;
    for(auto* window:GImGui->Windows)if(window->Active && std::string(window->Name).find("ClothingPickerPhotos")!=std::string::npos)photos=window;
    Check(photos && photos->Scroll.y==0,"New photo scope starts at top");
    press(ImGuiKey_GamepadDpadRight);
    Check(photos->Scroll.y==0,"Moving across visible first row does not recenter gallery");
    for(int n=0;n<3;++n)press(ImGuiKey_GamepadDpadDown);
    Check(photos->Scroll.y>0,"Moving beyond viewport reveals lower card rows");
    const auto scrollBefore=photos->Scroll.y;
    press(ImGuiKey_GamepadDpadRight);
    Check(std::abs(photos->Scroll.y-scrollBefore)<1.f,"Horizontal movement on visible lower row keeps scroll position");
    auto selectedCard=Find("Grid20");
    Check(selectedCard.rect.Min.y>=photos->Pos.y && selectedCard.rect.Max.y<=photos->Pos.y+photos->Size.y,"Selected lower photo is fully visible at viewport edge");
    press(ImGuiKey_GamepadFaceRight);
    requestCount=Gallery::editRequests;press(ImGuiKey_GamepadFaceRight);
    Check(Gallery::editRequests==requestCount && GImGui->NavId==Find("Cancel and close").id,"B at controls focuses Cancel without discarding edit");
    press(ImGuiKey_GamepadFaceRight);
    Check(Gallery::editRequests==requestCount,"Repeated B still requires explicit cancel confirmation");
    press(ImGuiKey_GamepadFaceDown);
    Check(Gallery::editRequests==requestCount+1 && Gallery::operation==4,"A on focused Cancel confirms cancellation");
    Gallery::clothingEditorKeyboardBackRequested=true;Frame();
    Check(Gallery::editRequests==requestCount+2 && Gallery::operation==4,"Keyboard Escape keeps direct cancellation");

    // Optional character preview is OFF by default and driven only by the
    // existing command bridge after a dwell; hover never edits confirmed state.
    Gallery::tryOnCustomVisible=false;Frame();Gallery::tryOnCustomVisible=true;
    s=shortState;s.error.clear();s.hoverPreview.reset();s.hoverRow.reset();
    Gallery::simulatePending=false;Gallery::tryOnCustomPending=false;Gallery::command=0;
    io.DisplaySize={1920,1080};io.AddMousePosEvent(-100,-100);Frame();Frame();
    auto previewItem=Find("[32] Top A");io.AddMousePosEvent(previewItem.rect.GetCenter().x,previewItem.rect.GetCenter().y);
    auto previewRequests=Gallery::editRequests;for(int n=0;n<40;++n)Frame();
    Check(Gallery::editRequests==previewRequests,"Selection preview starts OFF");
    const auto previewConfirmed=s.history.current.selected;const auto previewUndo=s.history.undo.size();
    Click("Hover preview");
    previewItem=Find("[32] Top A");io.AddMousePosEvent(previewItem.rect.GetCenter().x,previewItem.rect.GetCenter().y);
    for(int n=0;n<12;++n)Frame();Check(Gallery::editRequests==previewRequests,"Brief mouse hover does not request a character rebuild");
    for(int n=0;n<20;++n)Frame();
    Check(Gallery::editRequests==previewRequests+1 && Gallery::operation==10 && Gallery::action==0,"Stable mouse hover requests one temporary appearance after dwell");
    for(int n=0;n<40;++n)Frame();
    Check(Gallery::editRequests==previewRequests+1 && s.history.current.selected==previewConfirmed && s.history.undo.size()==previewUndo,"Same hover is not resent and never changes confirmed selection or Undo");
    s.hoverPreview=s.current;s.hoverRow=0;
    // Mouse input takes over from a different, dormant controller cursor.
    io.AddMousePosEvent(-100,-100);Frame();focus("[Worn] [32] Top B",rowsWindow);press(ImGuiKey_GamepadDpadDown);
    previewItem=Find("[32] Top A");io.AddMousePosEvent(previewItem.rect.GetCenter().x+1,previewItem.rect.GetCenter().y);Frame();Frame();
    io.AddMousePosEvent(rowsWindow->Pos.x+rowsWindow->Size.x*.8f,rowsWindow->Pos.y+rowsWindow->Size.y*.5f);for(int n=0;n<3;++n)Frame();
    Check(!hasWorn() && Gallery::editRequests==previewRequests+1,"Brief passage across history neither opens it nor restores temporary clothing");
    io.AddMousePosEvent(io.DisplaySize.x-20,100);for(int n=0;n<30;++n)Frame();
    Check(!hasWorn() && Gallery::editRequests==previewRequests+1,"Camera-side movement cancels pending history opening and keeps temporary appearance");
    Gallery::simulatePending=true;Click("Hover preview");
    Check(Gallery::editRequests==previewRequests+2 && Gallery::operation==11,"Turning preview OFF requests confirmed appearance restoration");
    s.hoverPreview.reset();s.hoverRow.reset();Gallery::tryOnCustomPending=false;Gallery::command=0;Gallery::simulatePending=false;Frame();Frame();
    // Deliberately remaining over history or outside the left window restores once.
    Click("Hover preview");Gallery::simulatePending=true;
    previewItem=Find("[32] Top A");io.AddMousePosEvent(previewItem.rect.GetCenter().x,previewItem.rect.GetCenter().y);for(int n=0;n<26;++n)Frame();
    Check(Gallery::operation==10,"Returning to the list previews again after the shorter dwell");
    s.hoverPreview=s.current;s.hoverRow=0;Gallery::tryOnCustomPending=false;Gallery::command=0;Frame();Frame();
    auto restoreRequests=Gallery::editRequests;
    io.AddMousePosEvent(rowsWindow->Pos.x+rowsWindow->Size.x*.8f,rowsWindow->Pos.y+rowsWindow->Size.y*.5f);for(int n=0;n<5;++n)Frame();
    Check(!hasWorn() && Gallery::editRequests==restoreRequests,"History waits briefly before opening or restoring");
    for(int n=0;n<5;++n)Frame();
    Check(!hasWorn() && Gallery::editRequests==restoreRequests,"History still waits beyond the old 0.15-second threshold");
    for(int n=0;n<5;++n)Frame();
    Check(hasWorn() && Gallery::editRequests==restoreRequests+1 && Gallery::operation==11,"Dwelling over history opens the panel and restores confirmed appearance once");
    s.hoverPreview.reset();s.hoverRow.reset();Gallery::tryOnCustomPending=false;Gallery::command=0;
    previewItem=Find("[32] Top A");io.AddMousePosEvent(previewItem.rect.GetCenter().x,previewItem.rect.GetCenter().y);for(int n=0;n<26;++n)Frame();
    Check(Gallery::operation==10,"History restoration clears preview suppression so the same part can be previewed again");
    s.hoverPreview=s.current;s.hoverRow=0;Gallery::tryOnCustomPending=false;Gallery::command=0;Frame();Frame();
    restoreRequests=Gallery::editRequests;io.AddMousePosEvent(editor->Pos.x-2,editor->Pos.y+editor->Size.y*.5f);
    for(int n=0;n<5;++n)Frame();Check(Gallery::editRequests==restoreRequests,"Outside-left restore has a brief delay");
    for(int n=0;n<8;++n)Frame();Check(Gallery::editRequests==restoreRequests+1 && Gallery::operation==11,"Remaining outside the left editor restores the confirmed appearance once");
    s.hoverPreview.reset();s.hoverRow.reset();Gallery::tryOnCustomPending=false;Gallery::command=0;Gallery::simulatePending=false;Frame();Frame();
    Click("Hover preview"); // back to OFF before the existing controller test
    Click("Hover preview");io.AddMousePosEvent(-100,-100);Frame();Frame();
    previewRequests=Gallery::editRequests;Gallery::simulatePending=true;
    focus("[32] Top A",rowsWindow);press(ImGuiKey_GamepadDpadUp);for(int n=0;n<32;++n)Frame();
    Check(Gallery::editRequests==previewRequests+1 && Gallery::operation==10 && Gallery::action==0,"Controller focus uses the same dwell before temporary preview");
    for(int n=0;n<30;++n)Frame();Check(Gallery::editRequests==previewRequests+1,"An in-flight preview never queues additional requests");
    s.hoverPreview=s.current;s.hoverRow=0;Gallery::tryOnCustomPending=false;Gallery::command=0;Frame();Frame();
    press(ImGuiKey_GamepadFaceDown);
    Check(Gallery::editRequests==previewRequests+2 && Gallery::operation==0 && Gallery::action==0,"Separate controller A confirms through the normal selection transaction");
    s.history.Toggle(0);s.hoverPreview.reset();s.hoverRow.reset();++s.revision;
    Gallery::tryOnCustomPending=false;Gallery::command=0;Gallery::simulatePending=false;
    Gallery::tryOnCustomVisible=false;Frame();Gallery::tryOnCustomVisible=true;Frame();Frame();
    previewRequests=Gallery::editRequests;io.AddMousePosEvent(-100,-100);focus("[Worn] [32] Top A",rowsWindow);
    for(int n=0;n<40;++n)Frame();Check(Gallery::editRequests==previewRequests,"Reopening the editor resets preview to OFF");

    // R3 is an editor-only toggle, preserving the equipment cursor through
    // restoration pending frames and leaving reserved bindings untouched.
    Gallery::previewShortcutReserved=true;previewRequests=Gallery::editRequests;
    press(ImGuiKey_GamepadR3);for(int n=0;n<30;++n)Frame();
    Check(Gallery::editRequests==previewRequests,"Reserved R3 never enables automatic preview");
    Gallery::previewShortcutReserved=false;
    const auto toggleCursor=GImGui->NavId;const auto toggleWindow=GImGui->NavWindow;
    press(ImGuiKey_GamepadR3);
    Check(GImGui->NavId==toggleCursor && GImGui->NavWindow==toggleWindow,"R3 ON leaves the equipment cursor in place");
    focus("[Worn] [32] Top A",rowsWindow);press(ImGuiKey_GamepadDpadDown);Gallery::simulatePending=true;
    for(int n=0;n<30;++n)Frame();
    Check(Gallery::operation==10 && Gallery::action==1,"R3 enables automatic preview for the newly focused equipment");
    s.hoverPreview=s.current;s.hoverRow=1;Gallery::tryOnCustomPending=false;Gallery::command=0;Frame();Frame();
    const auto offCursor=GImGui->NavId;previewRequests=Gallery::editRequests;
    press(ImGuiKey_GamepadR3);
    Check(Gallery::editRequests==previewRequests+1 && Gallery::operation==11,"R3 OFF restores confirmed appearance without a selection transaction");
    for(int n=0;n<10;++n)Frame();
    s.hoverPreview.reset();s.hoverRow.reset();Gallery::tryOnCustomPending=false;Gallery::command=0;Gallery::simulatePending=false;Frame();Frame();Frame();
    Check(GImGui->NavWindow==rowsWindow && GImGui->NavId==offCursor,"Equipment cursor survives R3 restoration and pending disable");
    previewRequests=Gallery::editRequests;for(int n=0;n<30;++n)Frame();Check(Gallery::editRequests==previewRequests,"R3 OFF prevents further automatic requests");
    Click("Favorite plugins");Frame();press(ImGuiKey_GamepadR3);press(ImGuiKey_GamepadFaceRight);
    io.AddMousePosEvent(-100,-100);focus("[32] Top B",rowsWindow);press(ImGuiKey_GamepadDpadDown);
    previewRequests=Gallery::editRequests;for(int n=0;n<30;++n)Frame();Check(Gallery::editRequests==previewRequests,"Popup R3 does not toggle the editor behind it");
    Gallery::presets={preset,head,accessory};
    Click("##editHeadIcon");Frame();press(ImGuiKey_GamepadR3);Find("Saved headgear");press(ImGuiKey_GamepadFaceRight);
    io.AddMousePosEvent(-100,-100);focus("[32] Top B",rowsWindow);press(ImGuiKey_GamepadDpadDown);
    previewRequests=Gallery::editRequests;for(int n=0;n<30;++n)Frame();Check(Gallery::editRequests==previewRequests,"Photo-picker R3 does not toggle automatic preview");

    // Use actual ImageButton rendering (not the missing-image fallback), and
    // deliberately large theme padding to reproduce the reported shifted frame.
    Gallery::tryOnCustomVisible=false;Frame();Gallery::tryOnCustomVisible=true;
    Gallery::simulatePending=false;Gallery::tryOnCustomPending=false;Gallery::command=0;
    s=shortState;s.history.current.selected={true,false};s.photoRows.clear();
    auto frameA=head,frameB=head;frameA.name="Frame A";frameA.photo="frame-a.png";frameB.name="Frame B";frameB.photo="frame-b.png";
    Gallery::presets={frameA,frameB};s.photoRows[frameA.photo]={0};s.photoRows[frameB.photo]={1};Gallery::photoTextureTest=true;
    const auto savedPadding=ImGui::GetStyle().FramePadding;ImGui::GetStyle().FramePadding={18,12};
    const auto savedNav=ImGui::GetStyle().Colors[ImGuiCol_NavHighlight];ImGui::GetStyle().Colors[ImGuiCol_NavHighlight]={1.f,.125f,.75f,1.f};
    io.DisplaySize={1920,1080};io.AddMousePosEvent(-100,-100);Frame();Frame();Click("##editHeadIcon");Frame();Frame();
    const auto images=[&]{std::vector<Record> list;for(const auto& item:controls)if(item.label=="Image photo")list.push_back(item);return list;};
    const auto clickImage=[&](std::size_t n){auto item=images().at(n);io.AddMousePosEvent(item.rect.GetCenter().x,item.rect.GetCenter().y);Frame();io.AddMouseButtonEvent(0,true);Frame();io.AddMouseButtonEvent(0,false);Frame();};
    Check(images().size()==2,"Real photo texture path renders both image buttons");
    Check(std::abs(images()[0].rect.GetWidth()-images()[0].fieldWidth-6.f)<.1f,"Photo padding stays 3px even under a large theme");
    const auto frameCount=[&](ImU32 c){return std::count_if(photoRectCalls.begin(),photoRectCalls.end(),[&](const auto& r){return r.colour==c;});};
    clickImage(0);
    Check(frameCount(0xFF70C6E8)==1 && frameCount(0xFFFFB030)==0,"Cursor plus worn state draws yellow only, never overlapping blue");
    auto imageBounds=images()[0].rect;
    const auto matchingFrame=std::find_if(photoRectCalls.begin(),photoRectCalls.end(),[](const auto& r){return r.colour==0xFF70C6E8;});
    Check(matchingFrame!=photoRectCalls.end() && std::abs(matchingFrame->minimum.x-imageBounds.Min.x-3.f)<.1f && std::abs(imageBounds.Max.x-matchingFrame->maximum.x-3.f)<.1f,"Cursor frame follows the image bounds with matching main-gallery inset");
    clickImage(1);Check(frameCount(0xFF70C6E8)==1 && frameCount(0xFFFFB030)==1,"Unfocused worn photo stays blue while cursor is yellow elsewhere");
    clickImage(0);Check(frameCount(0xFF70C6E8)==1 && frameCount(0xFFFFB030)==0,"A mouse click moves the sole cursor in the same frame");
    ImGuiWindow* frameWindow=nullptr;for(auto* window:GImGui->Windows)if(window->Active && std::string(window->Name).find("ClothingPickerPhotos")!=std::string::npos)frameWindow=window;
    auto image=images()[0];ImGui::FocusWindow(frameWindow);ImRect relative=image.rect;relative.Translate({-frameWindow->Pos.x,-frameWindow->Pos.y});ImGui::SetNavID(image.id,ImGuiNavLayer_Main,frameWindow->ID,relative);GImGui->NavDisableHighlight=false;
    Frame();Frame();const auto unwantedNativeColour=ImGui::ColorConvertFloat4ToU32(ImGui::GetStyle().Colors[ImGuiCol_NavHighlight]);bool nativeColourFound=false;
    for(int n=0;n<ImGui::GetDrawData()->CmdListsCount;++n)for(const auto& vertex:ImGui::GetDrawData()->CmdLists[n]->VtxBuffer)nativeColourFound|=vertex.col==unwantedNativeColour;
    Check(!nativeColourFound,"Native focus outline cannot overlay the picker's own frame");
    Check(ImGui::GetStyle().Colors[ImGuiCol_NavHighlight].w==1.f && ImGui::GetStyle().FramePadding.x==18.f,"Picker restores the surrounding theme styles");
    Gallery::uiTestScale=1.5f;Frame();Frame();
    Check(std::abs(images()[0].rect.GetWidth()-images()[0].fieldWidth-9.f)<.1f,"Zoomed photo padding and layout scale together");
    const auto scaledFrame=std::find_if(photoRectCalls.begin(),photoRectCalls.end(),[](const auto& r){return r.colour==0xFF70C6E8;});
    Check(scaledFrame!=photoRectCalls.end() && std::abs(scaledFrame->minimum.x-images()[0].rect.Min.x-4.5f)<.1f,"Zoomed cursor keeps its image-aligned inset");
    Gallery::uiTestScale=1.f;
    ImGui::GetStyle().FramePadding=savedPadding;ImGui::GetStyle().Colors[ImGuiCol_NavHighlight]=savedNav;

    // Exercise the same release/timing/binding implementation as the main gallery.
    io.AddMousePosEvent(-100,-100);Frame();Frame();
    const auto tapView=[&]{Gallery::physicalPadHeld=32;Gallery::rawPadEdges=32;Frame();Gallery::physicalPadHeld=0;Frame();Frame();};
    const auto columnRequests=Gallery::editRequests;const auto columnSelection=s.history.current.selected;
    auto columnSaves=Gallery::saves;const auto imageWidth=images()[0].rect.GetWidth();
    Gallery::physicalPadHeld=32;Gallery::rawPadEdges=32;Frame();
    Check(Gallery::testColumns==4 && Gallery::saves==columnSaves,"View changes photo size only after release");
    Gallery::physicalPadHeld=0;Frame();Frame();
    Check(Gallery::testColumns==5 && UI::lastColumns==Gallery::ThumbnailColumns(5,true) && Gallery::saves==columnSaves+1,"Editor photo View tap updates the same gallery columns and saves once");
    Check(images()[0].rect.GetWidth()!=imageWidth,"Shared column setting changes actual photo size");
    tapView();Check(Gallery::testColumns==6,"View cycles to the existing maximum size index");
    tapView();Check(Gallery::testColumns==2,"View wraps the same 6-to-2 cycle as main gallery");
    tapView();tapView();Check(Gallery::testColumns==4,"Repeated View taps cycle back to the original shared setting");
    for(int idle=0;idle<5;++idle)Frame();
    Check(Gallery::editRequests==columnRequests && s.history.current.selected==columnSelection,"Resizing never equips, toggles a photo or changes confirmed parts");
    columnSaves=Gallery::saves;Gallery::physicalPadHeld=32;Gallery::rawPadEdges=32;Frame();Gallery::columnClock+=900;Frame();Gallery::physicalPadHeld=0;Frame();Frame();
    Check(Gallery::testColumns==4 && Gallery::saves==columnSaves,"Held open/close shortcut cannot also resize editor photos");
    Gallery::capturePads[1]=32;tapView();Gallery::capturePads[1]=16384;
    Gallery::autoGamepad=32;tapView();Gallery::autoGamepad=0;
    Gallery::padHoldSeconds=0;tapView();Gallery::padHoldSeconds=.8f;
    Check(Gallery::testColumns==4 && Gallery::saves==columnSaves,"Capture, auto-toggle and immediate-close bindings keep their main-gallery priority");
    Gallery::tryOnCustomPending=true;tapView();Gallery::tryOnCustomPending=false;Frame();Frame();
    Check(Gallery::testColumns==4,"Pending equipment transaction blocks resizing");
    Click("Favorite plugins");Frame();tapView();Check(Gallery::testColumns==4,"Popup owns View and blocks photo resizing");press(ImGuiKey_GamepadFaceRight);Frame();
    press(ImGuiKey_GamepadFaceRight);Frame();Find("[Worn] [32] Top A");tapView();
    Check(Gallery::testColumns==4 && Gallery::saves==columnSaves,"Equipment text list does not consume the photo size shortcut");
    Click("##editAccessoryIcon");Frame();tapView();Check(Gallery::testColumns==5,"Accessory photo chooser shares the same shortcut");press(ImGuiKey_GamepadFaceRight);Frame();
    Click("Outfit sets");Frame();tapView();Check(Gallery::testColumns==6,"Full outfit photo chooser shares the same shortcut");press(ImGuiKey_GamepadFaceRight);Frame();
    // Main and editor call the identical policy, without an editor-only setting.
    PadInputPolicy::ShortPress mainColumnTap;Gallery::rawPadEdges=32;Gallery::physicalPadHeld=32;
    Check(!Gallery::CycleGalleryColumnsWithView(mainColumnTap,true),"Main gallery View also waits for release");
    Gallery::rawPadEdges=0;Gallery::physicalPadHeld=0;Gallery::columnClock+=32;
    Check(Gallery::CycleGalleryColumnsWithView(mainColumnTap,true) && Gallery::testColumns==2,"Returning to main gallery cycles the shared value");
    Gallery::testColumns=4;

    Gallery::photoTextureTest=false;
    // Native pad Left locks the focused candidate and cannot navigate away.
    Gallery::tryOnCustomVisible=false;Frame();Gallery::tryOnCustomVisible=true;s=shortState;
    s.history.current.selected={false,true};s.locked.clear();Gallery::simulatePending=false;Gallery::tryOnCustomPending=false;Gallery::command=0;
    io.AddMousePosEvent(-100,-100);Frame();Frame();const auto lockRowId=focus("[Worn] [32] Top B",rowsWindow);
    Gallery::simulatePending=true;
    const auto beforePadLockRequests=Gallery::editRequests;press(ImGuiKey_GamepadDpadLeft);
    Check(Gallery::editRequests==beforePadLockRequests+1 && Gallery::operation==12 && Gallery::action==1,"Pad Left in candidate list requests lock only");
    Gallery::ToggleClothingPartLock(s.locked,s.history.current.selected,1);Frame();Frame();
    Gallery::tryOnCustomPending=false;Gallery::command=0;Gallery::simulatePending=false;Frame();Frame();
    Check(GImGui->NavWindow==rowsWindow && GImGui->NavId==lockRowId && Find("[Locked] [Worn] [32] Top B").id==lockRowId,"Locked marker preserves candidate native ID and cursor");
    press(ImGuiKey_GamepadDpadLeft);Check(Gallery::operation==12 && Gallery::action==1,"Second Left requests unlock on the same row");Gallery::ToggleClothingPartLock(s.locked,s.history.current.selected,1);Frame();Frame();
    Check(GImGui->NavId==lockRowId,"Unlock keeps candidate cursor");
    press(ImGuiKey_GamepadDpadRight);const auto beforeRightPanelLeft=Gallery::editRequests;press(ImGuiKey_GamepadDpadLeft);
    Check(Gallery::editRequests==beforeRightPanelLeft && GImGui->NavWindow==rowsWindow,"Left in current/history panel still returns to candidate list");

    // Actual right-pane checkbox dispatch with a non-empty opening alternative.
    Gallery::tryOnCustomVisible=false;Frame();Gallery::tryOnCustomVisible=true;
    Gallery::simulatePending=false;Gallery::tryOnCustomPending=false;Gallery::command=0;
    s=shortState;s.history.current.selected={true,false};s.history.Normalize(s.history.current);s.history.opening=s.history.current;
    s.history.Toggle(1);s.wearingSeen={true,true};s.visibleRows={0,1};
    io.AddMousePosEvent(rowsWindow->Pos.x+10,rowsWindow->Pos.y+10);Frame();Frame();
    io.AddMousePosEvent(rowsWindow->Pos.x+rowsWindow->Size.x*.8f,rowsWindow->Pos.y+rowsWindow->Size.y*.2f);for(int settle=0;settle<15;++settle)Frame();
    const auto directRow=Find("[32] Top B##wornPart");const auto directRequests=Gallery::editRequests;
    Click("[32] Top B##wornPart");Check(Gallery::editRequests==directRequests+1 && Gallery::operation==8 && Gallery::action==1 && !Gallery::requestedChecked,"Current-equipment checkbox dispatches literal OFF");
    s.history.SetEnabled(Gallery::action,Gallery::requestedChecked);Frame();Frame();
    Check(!s.history.current.selected[0] && !s.history.current.selected[1],"Current-equipment OFF leaves slot empty instead of restoring opening Top A");
    Check(!Find("[32] Top B##wornPart").checked && Find("[32] Top B##wornPart").rect.Min.y==directRow.rect.Min.y,"Direct OFF retains frozen row and unchecked state");
    Click("[32] Top B##wornPart");Check(Gallery::requestedChecked,"Same current row can request ON again");s.history.SetEnabled(1,true);Frame();Frame();
    Check(s.history.current.selected[1] && !s.history.current.selected[0] && Find("[32] Top B##wornPart").checked,"ON restores only the explicitly checked item");

    // Footer help stays immediately left of Undo, including when Undo is disabled.
    io.AddMousePosEvent(-100,-100);Frame();Frame();
    s.history.undo.clear();s.history.redo.clear();Frame();Frame();
    const auto editorHelpButton=Find("?##editorHelp");auto* helpEditor=ImGui::FindWindowByName("Edit outfit###tryOnCustom");
    const auto beforeHelpField=Find("Filter###editPluginSearch");const auto helpRequests=Gallery::editRequests;const auto helpSelected=s.history.current.selected;
    Check(editorHelpButton.rect.Max.x<Find("Undo").rect.Min.x && std::abs(editorHelpButton.rect.Min.y-Find("Undo").rect.Min.y)<1 && editorHelpButton.rect.Min.y>helpEditor->Pos.y+helpEditor->TitleBarHeight,"Question-mark button is on the footer immediately before Undo");
    Check(editorHelpButton.enabled && !Find("Undo").enabled,"Help remains available with empty Undo history");
    tooltipLabels.clear();io.AddMousePosEvent(Find("[Worn] [32] Top B").rect.GetCenter().x,Find("[Worn] [32] Top B").rect.GetCenter().y);Frame();Frame();
    Check(std::none_of(tooltipLabels.begin(),tooltipLabels.end(),[](const auto& t){return t.find("toggle lock")!=std::string::npos;}),"Worn-row lock instructions no longer follow the mouse");
    Click("?##editorHelp");Frame();Frame();
    ImGuiWindow* helpWindow=nullptr;for(auto* window:GImGui->Windows)if(window->Active && std::string(window->Name).find("###clothingEditorHelp")!=std::string::npos)helpWindow=window;
    Check(helpWindow && (helpWindow->Flags&ImGuiWindowFlags_Modal),"Editor question mark opens its own modal help");
    Check(std::abs(helpWindow->Pos.x+helpWindow->Size.x*.5f-io.DisplaySize.x*.5f)<2 && std::abs(helpWindow->Pos.y+helpWindow->Size.y*.5f-io.DisplaySize.y*.5f)<2,"Help window is centered on screen");
    Check(std::find(textLabels.begin(),textLabels.end(),"Controls")!=textLabels.end() && std::find(textLabels.begin(),textLabels.end(),"Features")!=textLabels.end() && std::find(textLabels.begin(),textLabels.end(),"Current equipment / history")!=textLabels.end(),"Help contains only the requested compact sections");
    Gallery::padEvents={ImGuiKey_GamepadStart,ImGuiKey_GamepadR3,ImGuiKey_GamepadDpadLeft};Frame();Frame();
    Check(Gallery::editRequests==helpRequests && s.history.current.selected==helpSelected,"Help blocks background editor shortcuts and equipment changes");
    io.DisplaySize={1280,720};Frame();Frame();
    Check(helpWindow->Pos.x>=0 && helpWindow->Pos.y>=0 && helpWindow->Pos.x+helpWindow->Size.x<=1280 && helpWindow->Pos.y+helpWindow->Size.y<=720,"Help remains inside shorter display");
    io.DisplaySize={1920,1080};Frame();Frame();Click("Close##editorHelpClose");Frame();Frame();
    Check(!helpWindow->Active && Gallery::tryOnCustomVisible && Gallery::editRequests==helpRequests,"Close dismisses help without cancelling the editor");
    Check(Find("Filter###editPluginSearch").rect.Min.y==beforeHelpField.rect.Min.y && Find("Filter###editPluginSearch").fieldWidth==beforeHelpField.fieldWidth,"Footer help control preserves plugin-field layout");
    for(auto display:{ImVec2{1280,720},ImVec2{1920,1080}}) {
        io.DisplaySize=display;Frame();Frame();
        const auto help=Find("?##editorHelp"),undoButton=Find("Undo"),redoButton=Find("Redo");
        Check(Find("Name order").rect.Max.x<help.rect.Min.x && help.rect.Max.x<undoButton.rect.Min.x && undoButton.rect.Max.x<redoButton.rect.Min.x,"Sort, help, Undo and Redo never overlap on short screens");
        Check(std::abs(help.rect.Min.y-undoButton.rect.Min.y)<1 && redoButton.rect.Max.x<helpEditor->Pos.x+helpEditor->Size.x,"Footer help shares the Undo row and stays inside editor");
    }
    Click("?##editorHelp");Frame();Gallery::clothingEditorBackRequested=true;Frame();Frame();
    Check(!helpWindow->Active && Gallery::tryOnCustomVisible && Gallery::editRequests==helpRequests,"Gamepad B closes only help");
    Click("##editHeadIcon");Frame();Click("?##editorHelp");Frame();Gallery::clothingEditorBackRequested=true;Frame();Frame();Find("Frame A");
    Check(Gallery::editRequests==helpRequests,"Help can open over photo picker and B preserves that picker");

    firstUseTest=true;io.DisplaySize={1920,1080};Frame();Frame();
    auto guide=Find("Setup image");
    Check(std::abs(guide.rect.GetWidth()/guide.rect.GetHeight()-1162.f/717.f)<.001f,"Settings example keeps full aspect ratio");
    Check(!guide.enabled && guide.rect.Max.x<io.DisplaySize.x*.53f && guide.rect.Max.y<=io.DisplaySize.y,"Settings image fits remaining space and adds no action");
    io.DisplaySize={1280,720};Frame();Frame();
    for(const auto& control:controls)if(control.label=="Setup image")Check(control.rect.Max.y<=720,"Settings image cannot overflow shorter screen");
    io.DisplaySize={1920,1080};Frame();Frame();
    const auto priorSaves=Gallery::saves;
    Click("日本語###firstUseJapanese");
    Check(Gallery::language==1 && Gallery::saves==priorSaves+1,"Japanese language is saved immediately");
    Check(Gallery::upgradeAnswers==0 && Gallery::needsUpgradePrompt,"Language click must not confirm equipment reproduction");
    Click("English###firstUseEnglish");Check(Gallery::language==0,"English can be selected again");
    Gallery::padEvents={ImGuiKey_GamepadDpadUp};Frame(); // default answer -> skip
    Gallery::padEvents={ImGuiKey_GamepadDpadUp};Frame(); // skip -> Japanese
    Gallery::padEvents={ImGuiKey_GamepadFaceDown};Frame();
    Check(Gallery::language==1 && Gallery::upgradeAnswers==0,"Gamepad language selection leaves the choice pending");
    Click("Reproduce outfits only");Check(Gallery::upgradeAnswers==1,"Explicit answer is still required");
    firstUseTest=false;Gallery::language=0;io.DisplaySize={2560,1440};
    ++Gallery::studioOpenSerial;s={};s.session=Gallery::studioOpenSerial;s.ready=true;s.appearanceOnly=true;
    s.rows={{"A.esp",1,"Top A","armor"},{"A.esp",2,"Top B","armor"}};
    s.history.slots={4,4};s.history.current.selected={true,false};s.history.Normalize(s.history.current);s.visibleRows={0,1};
    Gallery::tryOnCustomVisible=true;Gallery::clothingEditorInput=true;Gallery::tryOnCustomPending=false;Gallery::command=0;Gallery::editorShowNames=false;Gallery::editorRaceOnly=true;
    Frame();Frame();Click("Equipment name search");Find("All plugins");
    Click("Search equipment###editSearch");io.AddInputCharactersUTF8("tOP b");Frame();Frame();Find("[32] Top B");
    Check(std::none_of(controls.begin(),controls.end(),[](const auto& r){return r.label=="[Worn] [32] Top A";}),"Name search hides unrelated equipped candidates without changing equipment");
    Check(s.history.current.selected[0],"Filtering does not unequip the worn part");
    Click("Equipment name search");Frame();Find("[Worn] [32] Top A");
    Click("Equipment name search");Frame();Find("[32] Top B");
    Check(std::none_of(controls.begin(),controls.end(),[](const auto& r){return r.label=="[Worn] [32] Top A";}),"OFF/ON retains the search text");
    Click("All plugins");for(int n=0;n<20;++n)Frame();
    Check(Gallery::operation==13 && s.nameSearchQuery=="tOP b","All-plugins search publishes the entered text after debounce");
    s.operation=13;Gallery::tryOnCustomPending=true;Gallery::command=39;Frame();
    Check(Find("Search equipment###editSearch").enabled,"Search input stays editable while name results are loading");
    Gallery::tryOnCustomPending=false;Gallery::command=0;
    s.nameBrowseRows={0,1};s.nameSearchActive=true;s.rows.push_back({"B.esp",3,"Top B Silver","armor"});s.history.slots.push_back(4);s.history.Normalize(s.history.current);s.visibleRows={1,2};s.nameSearchMatches=2;
    Frame();Frame();Find("[32] Top B Silver");
    Click("All plugins");Frame();Find("[32] Top B");
    Check(std::none_of(controls.begin(),controls.end(),[](const auto& r){return r.label=="[32] Top B Silver";}),"Leaving global scope immediately restores the previous plugin catalog");
    Check(s.history.current.selected[0] && !s.history.current.selected[2],"Search result catalog never toggles selected equipment");
    Click("Equipment name search");Frame();Click("Model images");Frame();Frame();
    Check(Gallery::editorModelImages,"Model images checkbox updates the stored preference");
    ++Gallery::studioOpenSerial;s.session=Gallery::studioOpenSerial;Frame();Frame();
    Check(Find("Model images").checked,"Model image mode survives a new Gallery session");
    Check(!Find("Equipment panel").checked,"Model grid defaults the broad overlay OFF");
    Check(Gallery::WorldModelThumbnails::statisticsReads==0,"Normal model grid does not render a statistics row");
    Check(Gallery::WorldModelThumbnails::pumps>0 && Gallery::WorldModelThumbnails::visibleCount>0,"Only visible grid rows are queued");
    Check(Find("##modelThumb").enabled,"Grid placeholders remain usable equipment choices");
    const auto wornFrameCount=[&](){return std::count_if(photoRectCalls.begin(),photoRectCalls.end(),[](const auto& rect){return rect.colour==0xFF2699FF && rect.thickness==3.f;});};
    const auto wornBadgeCount=[&](){return std::count_if(modelLineCalls.begin(),modelLineCalls.end(),[](const auto& line){return line.colour==0xFF101010;})/2;};
    const auto lockedBadgeCount=[&](){return std::count_if(modelFillCalls.begin(),modelFillCalls.end(),[](const auto& rect){return rect.colour==0xFF101010;});};
    Gallery::editorModelNameLines=1;io.AddMousePosEvent(-100,-100);Frame();Frame();
    Check(wornFrameCount()==1 && wornBadgeCount()==1,"Only the worn model has a thick orange frame and a Worn badge");
    Check(std::find(captionColours.begin(),captionColours.end(),std::pair<std::string,ImU32>{"Top A",0xFF2699FF})!=captionColours.end(),"Worn model caption uses orange like the text list");
    const auto wornCard=Find("##modelThumb");
    const auto badgeFill=std::find_if(modelFillCalls.begin(),modelFillCalls.end(),[](const auto& rect){return rect.colour==0xFF2699FF;});
    Check(badgeFill!=modelFillCalls.end() && std::abs(badgeFill->maximum.x-wornCard.rect.Max.x+4.f)<1 && std::abs(badgeFill->maximum.y-wornCard.rect.Max.y+4.f)<1,"Equipment badge is anchored inside the card bottom-right corner");
    Check(std::abs((badgeFill->maximum.x-badgeFill->minimum.x)-(badgeFill->maximum.y-badgeFill->minimum.y))<.01f,"Equipment marker is square");
    Check(std::find(drawnModelText.begin(),drawnModelText.end(),"[Worn] ")==drawnModelText.end(),"Worn status uses a symbol rather than text on the image");
    io.AddMousePosEvent(wornCard.rect.GetCenter().x,wornCard.rect.GetCenter().y);Frame();Frame();
    Check(wornFrameCount()==1 && wornBadgeCount()==1,"Mouse hover does not replace worn status with a white-only frame");
    io.AddMouseButtonEvent(0,true);Frame();Check(wornFrameCount()==1 && wornBadgeCount()==1,"Pressed model retains its equipment indicator");
    io.AddMouseButtonEvent(0,false);Frame();
    s.locked.assign(s.rows.size(),false);s.locked[0]=true;Frame();
    Check(wornFrameCount()==1 && wornBadgeCount()==0 && lockedBadgeCount()==1,"Locked worn equipment shows Locked instead of Worn without losing its orange frame");
    s.history.current.selected[0]=false;Frame();
    Check(wornFrameCount()==0 && lockedBadgeCount()==0,"A stale lock on an unequipped item cannot show an equipment badge");
    s.locked[0]=false;
    s.history.current.selected={false,true,false};io.AddMousePosEvent(-100,-100);Frame();
    Check(wornFrameCount()==1 && wornBadgeCount()==1,"Equipment indicator follows the updated committed selection");
    Check(std::find(captionColours.begin(),captionColours.end(),std::pair<std::string,ImU32>{"Top B",0xFF2699FF})!=captionColours.end(),"Replacing worn equipment changes the orange name");
    s.history.current.selected={true,false,false};Frame();

    const auto gridRequests=Gallery::editRequests;Click("##modelThumb");Check(Gallery::editRequests==gridRequests+1 && Gallery::operation==0,"Grid click uses existing single-row edit request");
    // Independent model-size cycling uses the same reserved short-press rules.
    const auto photoColumns=Gallery::GalleryColumns();const auto modelColumns=Gallery::editorModelColumns;
    tapView();Check(Gallery::editorModelColumns==(modelColumns==8?3:modelColumns+1) && Gallery::GalleryColumns()==photoColumns,"Wait changes model columns without changing photo columns");
    Frame();Check(UI::lastColumns==Gallery::editorModelColumns,"Model table renders the saved column count");
    io.AddMousePosEvent(-100,-100);for(int n=0;n<35;++n)Frame();
    const auto statisticsBefore=Gallery::WorldModelThumbnails::statisticsReads;
    Click("...##modelDisplaySettings");Frame();Find("Equipment name lines");
    Check(Gallery::WorldModelThumbnails::statisticsReads>statisticsBefore,"Model display popup renders live thumbnail statistics");
    Click("Equipment name lines");Frame();Click("None");Frame();
    Check(Gallery::editorModelNameLines==-1,"Model name visibility is independent and editable");
    Check(wornFrameCount()==1 && wornBadgeCount()==1,"Hiding equipment names retains the orange frame and Worn badge");
    Gallery::clothingEditorBackRequested=true;Frame();Frame();
    const auto panelShowing=[&](){textLabels.clear();Frame();return std::find(textLabels.begin(),textLabels.end(),"Current equipment ON/OFF")!=textLabels.end();};
    const auto panelTrigger=Find("Equipment panel");io.AddMousePosEvent(panelTrigger.rect.GetCenter().x,panelTrigger.rect.GetCenter().y);
    for(int n=0;n<20;++n)Frame();
    Check(panelShowing(),"Hovering the named entry opens the equipment panel");
    const auto wornControl=Find("[32] Top A##wornPart");io.AddMousePosEvent(wornControl.rect.GetCenter().x,wornControl.rect.GetCenter().y);Frame();Frame();
    Check(panelShowing(),"Pointer can enter the panel after opening it from the toolbar");
    io.AddMousePosEvent(-100,-100);for(int n=0;n<35;++n)Frame();
    Check(!panelShowing(),"Unpinned equipment panel closes after pointer leaves");
    const auto panelRequests=Gallery::editRequests;
    Gallery::tryOnCustomPending=true;press(ImGuiKey_GamepadR1);
    Check(!panelShowing() && Gallery::editRequests==panelRequests,"Pending operation blocks RB panel access");
    Gallery::tryOnCustomPending=false;Frame();Frame();
    press(ImGuiKey_GamepadR1);
    Check(panelShowing() && !Find("Equipment panel").checked && Gallery::editRequests==panelRequests,"RB opens an unpinned model-mode panel without equipping");
    Check(GImGui->NavWindow && std::string(GImGui->NavWindow->Name).find("ClothingWornPanel")!=std::string::npos,"RB directly focuses the model-mode panel contents");
    for(int n=0;n<40;++n)Frame();Check(panelShowing(),"Pad-owned unpinned panel does not expire on mouse hover timeout");
    press(ImGuiKey_GamepadR1);
    Check(!panelShowing() && !Find("Equipment panel").checked && GImGui->NavWindow==editor && Gallery::editRequests==panelRequests,"Second RB closes temporary panel without changing equipment");
    press(ImGuiKey_GamepadR1);Check(panelShowing(),"RB opens it again after closing");
    press(ImGuiKey_GamepadFaceDown);
    Check(Gallery::editRequests==panelRequests+1 && Gallery::operation==8,"A inside model-mode panel changes only the focused equipment checkbox");
    press(ImGuiKey_GamepadFaceRight);for(int n=0;n<35;++n)Frame();
    Check(!panelShowing() && !Find("Equipment panel").checked && GImGui->NavWindow==editor,"B closes temporary equipment panel and returns to controls");
    Click("Equipment panel");io.AddMousePosEvent(-100,-100);for(int n=0;n<35;++n)Frame();
    Check(Find("Equipment panel").checked && panelShowing(),"Click pins the panel open independently of hover");
    // Select the actual native child frame, then enter it with A.
    ImGuiWindow* panelChild=nullptr;for(auto* w:GImGui->Windows)if(std::string(w->Name).find("ClothingWornPanel")!=std::string::npos && w->Active)panelChild=w;
    Check(panelChild!=nullptr,"Pinned equipment child exists");
    ImGui::FocusWindow(editor);ImRect panelRect{panelChild->Pos,{panelChild->Pos.x+panelChild->Size.x,panelChild->Pos.y+panelChild->Size.y}};panelRect.Translate({-editor->Pos.x,-editor->Pos.y});
    ImGui::SetNavID(panelChild->ChildId,ImGuiNavLayer_Main,editor->ID,panelRect);GImGui->NavDisableHighlight=false;GImGui->NavDisableMouseHover=true;
    const auto entryRequests=Gallery::editRequests;press(ImGuiKey_GamepadFaceDown);
    Check(GImGui->NavWindow==panelChild && Gallery::editRequests==entryRequests,"A enters pinned blue panel frame without toggling first equipment");
    press(ImGuiKey_GamepadDpadDown);
    Check(GImGui->NavWindow==panelChild && Gallery::editRequests==entryRequests,"Native navigation works inside the pinned model panel");
    press(ImGuiKey_GamepadFaceDown);
    Check(Gallery::editRequests==entryRequests+1 && Gallery::operation==8,"Separate A after frame entry toggles exactly one pinned-panel item");
    press(ImGuiKey_GamepadFaceRight);Frame();
    Check(!panelShowing() && !Find("Equipment panel").checked && GImGui->NavWindow==editor,"B closes a checkbox-opened panel and clears the checkbox");
    Check(Gallery::tryOnCustomVisible && Gallery::editRequests==entryRequests+1,"B out of pinned panel does not cancel the outfit or change equipment");
    Click("Equipment panel");Frame();Check(Find("Equipment panel").checked,"Checkbox can open the panel again");
    press(ImGuiKey_GamepadR1);
    Check(!panelShowing() && !Find("Equipment panel").checked && Gallery::editRequests==entryRequests+1,"RB also closes and unchecks a checkbox-opened panel");
    Click("Equipment panel");Frame();
    press(ImGuiKey_GamepadFaceRight);
    Check(!panelShowing() && !Find("Equipment panel").checked && Gallery::editRequests==entryRequests+1,"B also dismisses a checkbox-opened panel before entering its rows");
    io.AddMousePosEvent(-100,-100);for(int n=0;n<35;++n)Frame();
    Gallery::editorShowNames=true;io.FontGlobalScale=2.4f;
    for(bool japanese:{false,true}) {
        testJapaneseLabels=japanese;Frame();Frame();
        const auto plugin=Find(japanese?"装備プラグイン###editPlugin":"Plugin###editPlugin");
        const auto names=Find(japanese?"装備名検索":"Equipment name search");
        const auto filter=Find(japanese?"プラグイン名###editPluginSearch":"Filter###editPluginSearch");
        Check(std::abs(names.rect.Min.y-plugin.rect.Min.y)<2,"English and Japanese keep plugin and name-search controls on one row at game-sized font");
        Check(std::abs(filter.fieldWidth-plugin.fieldWidth)<.1f,"The two plugin fields keep matching widths");
        const auto model=Find(japanese?"モデル画像":"Model images"),hover=Find(japanese?"オートプレビュー":"Hover preview"),panel=Find(japanese?"現在装備パネル":"Equipment panel"),settings=Find("...##modelDisplaySettings");
        Check(std::abs(model.rect.Min.y-hover.rect.Min.y)<2 && std::abs(model.rect.Min.y-panel.rect.Min.y)<2,"Model and hover preview share the toolbar with equipment panel");
        Check(model.rect.Max.x<hover.rect.Min.x && hover.rect.Max.x<panel.rect.Min.x && panel.rect.Max.x<settings.rect.Min.x,"Toolbar controls have gaps and do not overlap");
    }
    testJapaneseLabels=false;io.FontGlobalScale=1;Gallery::editorShowNames=false;Frame();Frame();
    Click("Model images");Frame();Find("[Worn] [32] Top A");
    // A separate session exercises real model-grid navigation and scrolling.
    ++Gallery::studioOpenSerial;s={};s.session=Gallery::studioOpenSerial;s.ready=true;s.appearanceOnly=true;
    for(unsigned n=0;n<36;++n){s.rows.push_back({"Grid.esp",n+1,"Grid part "+std::to_string(n),"armor"});s.history.slots.push_back(4);s.visibleRows.push_back(n);}
    s.history.Normalize(s.history.current);Gallery::tryOnCustomVisible=true;Gallery::tryOnCustomPending=false;Gallery::command=0;
    Gallery::editorModelColumns=4;Gallery::editorModelNameLines=1;Gallery::editorShowNames=false;
    io.AddMousePosEvent(-100,-100);Frame();Frame();Click("Model images");io.AddMousePosEvent(-100,-100);Frame();Frame();
    { // Borderline fit at FHD must not oscillate as a scrollbar appears/disappears.
        const auto savedState=s;const auto savedDisplay=io.DisplaySize;const auto savedScale=io.FontGlobalScale;
        s.rows.resize(13);s.history.slots.resize(13);s.history.current.selected.resize(13);s.visibleRows.resize(13);
        for(unsigned n=0;n<13;++n)s.visibleRows[n]=n;
        io.DisplaySize={1920,1080};Gallery::editorModelColumns=5;Gallery::editorModelNameLines=1;
        for(int columns=3;columns<=8;++columns)for(int size=20;size<=48;++size) {
            Gallery::editorModelColumns=columns;
            io.FontGlobalScale=size*.05f;
            for(int frame=0;frame<12;++frame)Frame();
            std::vector<ImRect> expected;for(const auto& control:controls)if(control.label=="##modelThumb")expected.push_back(control.rect);
            for(int frame=0;frame<20;++frame) {
                Frame();std::size_t card=0;
                for(const auto& control:controls)if(control.label=="##modelThumb") {
                    const auto actual=control.rect;const auto reference=expected.at(card++);
                    if(std::abs(actual.Min.x-reference.Min.x)>.01f || std::abs(actual.Min.y-reference.Min.y)>.01f || std::abs(actual.Max.x-reference.Max.x)>.01f || std::abs(actual.Max.y-reference.Max.y)>.01f)
                        throw std::runtime_error("FHD grid oscillates at font scale "+std::to_string(io.FontGlobalScale));
                }
            }
        }
        s=savedState;io.DisplaySize=savedDisplay;io.FontGlobalScale=savedScale;Gallery::editorModelColumns=4;Frame();Frame();
    }
    const auto focusedGrid=[&]()->int{int row=0;for(const auto& control:controls)if(control.label=="##modelThumb"){if(control.id==GImGui->NavId)return row;++row;}return -1;};
    const auto moveGrid=[&](ImGuiKey key){Gallery::padEvents={key};Frame();Frame();};
    const auto navRequests=Gallery::editRequests;
    moveGrid(ImGuiKey_GamepadDpadDown);Check(focusedGrid()==-1,"Down alone no longer forces entry into model cards");
    const auto enterGrid=[&](){
        ImGuiWindow* child=nullptr;for(auto* window:GImGui->Windows)if(window->Active && std::string(window->Name).find("EditClothingRows")!=std::string::npos)child=window;
        Check(child && child->ParentWindow,"Model list has a native navigation container");
        auto* parent=child->ParentWindow;ImGui::FocusWindow(parent);
        ImRect rect{{child->Pos.x-parent->Pos.x,child->Pos.y-parent->Pos.y},{child->Pos.x-parent->Pos.x+child->Size.x,child->Pos.y-parent->Pos.y+child->Size.y}};
        ImGui::SetNavID(child->ChildId,ImGuiNavLayer_Main,parent->ID,rect);
        GImGui->NavDisableHighlight=false;GImGui->NavDisableMouseHover=true;
        Frame();Frame();press(ImGuiKey_GamepadFaceDown);
    };
    focus("Model images",editor);press(ImGuiKey_GamepadFaceDown);
    Check(GImGui->NavId==Find("[32] Grid part 0").id && Gallery::editRequests==navRequests,"Pad model-image OFF goes directly into the text list without equipping");
    focus("Model images",editor);press(ImGuiKey_GamepadFaceDown);
    Check(focusedGrid()==0 && Gallery::editRequests==navRequests,"Pad model-image ON goes directly into model cards without equipping");
    Gallery::clothingEditorBackRequested=true;Frame();Frame();
    focus("Apply this appearance",editor);press(ImGuiKey_GamepadDpadDown);
    Check(GImGui->NavId==Find("Model images").id,"Native Down from upper actions reaches the model toolbar rather than skipping it");
    press(ImGuiKey_GamepadDpadDown);Check(focusedGrid()==-1,"Native Down focuses the list frame without entering its cards");
    press(ImGuiKey_GamepadFaceDown);Check(focusedGrid()==0 && Gallery::editRequests==navRequests,"A enters the model list without equipping the first item");
    ImGuiWindow* scrollGrid=nullptr;for(auto* w:GImGui->Windows)if(w->Active && std::string(w->Name).find("EditClothingRows")!=std::string::npos)scrollGrid=w;
    Check(scrollGrid!=nullptr,"Active model scroll window exists");
    const float initialGridScroll=scrollGrid->Scroll.y;
    moveGrid(ImGuiKey_GamepadDpadDown);Check(focusedGrid()==4,"Down reaches the next visible model row");
    Check(std::abs(scrollGrid->Scroll.y-initialGridScroll)<1.f,"Moving to a fully visible row does not scroll toward the center");
    moveGrid(ImGuiKey_GamepadDpadUp);Check(focusedGrid()==0,"Up returns to the first visible model row");
    moveGrid(ImGuiKey_GamepadDpadRight);Check(focusedGrid()==1,"D-pad right moves by one model card");
    const auto originCardId=GImGui->NavId;const auto originCardScroll=scrollGrid->Scroll.y;
    press(ImGuiKey_GamepadR1);press(ImGuiKey_GamepadR1);
    Check(focusedGrid()==1 && GImGui->NavId==originCardId && std::abs(scrollGrid->Scroll.y-originCardScroll)<1.f && Gallery::editRequests==navRequests,"RB round-trip restores the same model card and scroll position");
    moveGrid(ImGuiKey_GamepadDpadLeft);Check(focusedGrid()==0,"D-pad left moves back without locking");
    moveGrid(ImGuiKey_GamepadLStickRight);Check(focusedGrid()==1,"Left stick also moves horizontally");
    s.history.current.selected[1]=true;Frame();
    const auto focusedCard=std::find_if(controls.begin(),controls.end(),[](const auto& control){return control.label=="##modelThumb" && control.id==GImGui->NavId;});
    Check(focusedCard!=controls.end(),"Worn focused card remains navigable");
    bool innerBlue=false;for(const auto& rect:photoRectCalls)if(rect.colour==0xFFFFA040 && std::abs(rect.minimum.x-focusedCard->rect.Min.x-6.f)<1 && std::abs(rect.minimum.y-focusedCard->rect.Min.y-6.f)<1)innerBlue=true;
    Check(wornFrameCount()==1 && wornBadgeCount()==1 && innerBlue,"Pad focus retains orange equipment status and adds a separate blue inner border");
    moveGrid(ImGuiKey_GamepadDpadDown);Check(focusedGrid()==5,"Down keeps the grid column");
    moveGrid(ImGuiKey_GamepadDpadUp);Check(focusedGrid()==1,"Up returns to the preceding grid row");
    Check(Gallery::editRequests==navRequests,"Navigation alone neither equips nor locks a model");
    moveGrid(ImGuiKey_GamepadFaceDown);Check(Gallery::editRequests==navRequests+1 && Gallery::operation==0 && Gallery::action==1,"A equips the highlighted model exactly once");
    moveGrid(ImGuiKey_GamepadDpadUp);Check(focusedGrid()==1,"Up from the first grid row stays within the list");
    bool listBorder=false;for(const auto& rect:photoRectCalls)if(rect.colour==0xFFFFA040 && rect.maximum.y-rect.minimum.y>300)listBorder=true;
    Check(listBorder,"Model candidate area has a blue list border during pad navigation");
    Gallery::clothingEditorBackRequested=true;Frame();Frame();Check(focusedGrid()==-1,"Cancel returns to upper controls without closing the editor");
    Check(Gallery::tryOnCustomVisible && Gallery::editRequests==navRequests+1,"Cancel out of grid does not cancel the outfit or equip anything");
    enterGrid();Check(focusedGrid()==1,"A reenters the grid retaining the selected item");
    for(int n=0;n<7;++n)moveGrid(ImGuiKey_GamepadDpadDown);
    Check(focusedGrid()==29,"Navigation reaches off-screen grid rows");
    bool scrolled=false;for(auto* window:GImGui->Windows)if(std::string(window->Name).find("EditClothingRows")!=std::string::npos && window->Scroll.y>0)scrolled=true;
    Check(scrolled,"Off-screen navigation scrolls the grid into view");
    const auto edgeCard=std::find_if(controls.begin(),controls.end(),[](const auto& c){return c.label=="##modelThumb" && c.id==GImGui->NavId;});
    Check(edgeCard!=controls.end() && edgeCard->rect.Min.y>scrollGrid->Pos.y+scrollGrid->Size.y*.5f,"Downward navigation keeps the focused card near the bottom instead of centering it");
    const float edgeScroll=scrollGrid->Scroll.y;
    moveGrid(ImGuiKey_GamepadDpadUp);
    Check(scrollGrid->Scroll.y<=edgeScroll+.5f,"Up navigation does not scroll further down");
    moveGrid(ImGuiKey_GamepadDpadDown);
    Check(Gallery::WorldModelThumbnails::nearbyCount>0 && Gallery::WorldModelThumbnails::nearbyCount<=16,"Grid supplies a bounded two-row neighborhood in each direction for prefetch");
    Gallery::editorModelColumns=8;Frame();Frame();Check(UI::lastColumns==8,"Eight model columns are supported");
    moveGrid(ImGuiKey_GamepadDpadRight);Check(focusedGrid()==30,"Changing columns keeps the selected item and horizontal navigation");
    const auto photosBeforeWrap=Gallery::GalleryColumns();tapView();Check(Gallery::editorModelColumns==3 && Gallery::GalleryColumns()==photosBeforeWrap,"Model wait shortcut wraps from eight to three without changing photo columns");
    const auto beforeHold=Gallery::editRequests;
    Gallery::confirmHeld=true;io.AddKeyEvent(ImGuiKey_GamepadFaceDown,true);Gallery::padEvents={ImGuiKey_GamepadFaceDown};Frame();
    const auto modelHoldStart=Gallery::columnClock;
    Gallery::columnClock=modelHoldStart+599-16;Frame();Check(Gallery::editRequests==beforeHold,"A hold does not perform a short trial before 0.6 seconds");
    Gallery::columnClock=modelHoldStart+600-16;Frame();Check(Gallery::editRequests==beforeHold+1 && Gallery::operation==14,"A 0.6-second hold sends one equip-and-lock operation");
    Gallery::columnClock+=3000;Frame();Gallery::confirmHeld=false;io.AddKeyEvent(ImGuiKey_GamepadFaceDown,false);Frame();
    Check(Gallery::editRequests==beforeHold+1,"Held A does not repeat or produce a short action on release");
    // No background grid action is allowed behind model settings.
    Click("...##modelDisplaySettings");Frame();const auto popupRequests=Gallery::editRequests;
    Gallery::padEvents={ImGuiKey_GamepadDpadRight,ImGuiKey_GamepadFaceDown};Frame();Frame();
    Check(Gallery::editRequests==popupRequests,"Settings popup blocks background grid movement/confirmation");
    Gallery::clothingEditorBackRequested=true;Frame();Frame();
    Click("Model images");Frame();Frame();focus("[32] Grid part 0",rowsWindow);
    const auto textHoldRequests=Gallery::editRequests;
    Gallery::confirmHeld=true;io.AddKeyEvent(ImGuiKey_GamepadFaceDown,true);Gallery::padEvents={ImGuiKey_GamepadFaceDown};Frame();
    Check(Gallery::editRequests==textHoldRequests,"Text-list A hold does not activate the native selectable early");
    Gallery::columnClock+=600;Frame();
    Check(Gallery::editRequests==textHoldRequests+1 && Gallery::operation==14 && Gallery::action==0,"Text list also supports the 0.6-second equip-and-lock gesture");
    Gallery::confirmHeld=false;io.AddKeyEvent(ImGuiKey_GamepadFaceDown,false);Frame();
    Gallery::confirmHeld=true;io.AddKeyEvent(ImGuiKey_GamepadFaceDown,true);Gallery::padEvents={ImGuiKey_GamepadFaceDown};Frame();
    Gallery::clothingEditorBackRequested=true;Frame();
    Gallery::confirmHeld=false;io.AddKeyEvent(ImGuiKey_GamepadFaceDown,false);Frame();
    Check(Gallery::editRequests==textHoldRequests+1,"Cancel during a hold never emits a short trial or lock on release");
    const auto cacheClears=Gallery::WorldModelThumbnails::clears;
    Gallery::tryOnCustomVisible=false;Frame();
    Check(Gallery::WorldModelThumbnails::clears>cacheClears,"Closing the editor releases model image cache");
    ImGui::DestroyContext();std::cout<<"Outfit editor controls, search and model-grid layout passed\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
