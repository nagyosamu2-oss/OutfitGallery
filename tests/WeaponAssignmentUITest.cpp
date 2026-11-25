// Execute the actual editor against Dear ImGui, without Skyrim, SMF or GPU views.
#define NOMINMAX
#include "imgui.h"
#include "imgui_internal.h"
#include "WeaponAssignment.h"
#include "WeaponAssignmentLayout.h"
#include "WeaponDisplaySettings.h"
#include <cstdio>
#include <cmath>
#include <chrono>
#include <atomic>
#include <mutex>
#include <set>
#include <map>
#include <iostream>
#include <d3d11.h>
#include <wrl/client.h>
std::map<std::string,ImRect> buttons;
std::string testPhoto;
namespace UI {
using namespace ImGui;
using ::ImVec2;
using ::ImGuiCond_Always;
using ::ImGuiCol_Button;
using ::ImGuiStyleVar_FramePadding;
using ::ImGuiWindowFlags_NoScrollbar;using ::ImGuiWindowFlags_NoScrollWithMouse;
using ::ImGuiWindowFlags_NoNavInputs;using ::ImGuiWindowFlags_NoResize;
using ::ImGuiWindowFlags_NoMove;using ::ImGuiWindowFlags_NoCollapse;
using ::ImGuiKey_GamepadL1;using ::ImGuiKey_GamepadR1;
using ::ImGuiKey_GamepadL2;using ::ImGuiKey_GamepadR2;using ::ImGuiKey_GamepadR3;
using ::ImGuiKey_GamepadDpadLeft;using ::ImGuiKey_GamepadDpadRight;
using ::ImGuiKey_GamepadDpadUp;using ::ImGuiKey_GamepadDpadDown;
using ::ImGuiKey_GamepadFaceDown;using ::ImGuiKey_GamepadFaceRight;using ::ImGuiKey_Escape;
ImGuiIO* GetIO(){return &ImGui::GetIO();}
void PushID(const char* id){testPhoto=id;ImGui::PushID(id);}
void PopID(){ImGui::PopID();testPhoto.clear();}
bool Button(const char* label,const ImVec2& size={0,0}) {
    const bool pressed=ImGui::Button(label,size);
    buttons[testPhoto+"|"+label]={ImGui::GetItemRectMin(),ImGui::GetItemRectMax()};
    return pressed;
}
bool Checkbox(const char* label,bool* value) {
    const bool pressed=ImGui::Checkbox(label,value);
    buttons[testPhoto+"|"+label]={ImGui::GetItemRectMin(),ImGui::GetItemRectMax()};
    return pressed;
}
struct ImDrawListManager {
    static void AddImage(ImDrawList* draw,void* texture,ImVec2 a,ImVec2 b,ImVec2 uv0,ImVec2 uv1,unsigned color){draw->AddImage((ImTextureID)texture,a,b,uv0,uv1,color);}
    static void AddRect(ImDrawList* draw,ImVec2 a,ImVec2 b,unsigned color,float rounding,int flags,float thickness){draw->AddRect(a,b,color,rounding,flags,thickness);}
};
}
namespace Gallery {
Library library;
WeaponDisplaySettings weaponDisplay;
std::vector<Preset> presets;
std::mutex presetsMutex;
bool libraryWritable=true,autoPanel{},photoRetakeActive{},studioFollower{},portraitThumbnails{};
std::atomic<unsigned> studioOpenSerial{1};std::atomic<bool> captureAllowed{true};
unsigned framePadEdges{},framePadRepeat{};int gridColumns=3,commits{};
std::set<int> keys;std::set<unsigned> raw;
const char* Tr(const char* value){return value;}
const char* Label(const char* value){return value;}
float UiPx(float value){return value;}
bool PadPressed(int key,bool){return keys.contains(key);}
bool RawPadPressed(unsigned key){return raw.contains(key);}
bool CommitLibrary(Library next){if(!libraryWritable)return false;library=std::move(next);++commits;return true;}
void* LoadPortraitView(const std::string&){return nullptr;}
void DisposePortraitView(const std::string&){}
std::string OutfitPhotoTooltip(const Preset& p,const Library&){return p.name;}
#include "WeaponAssignmentUI.inc"
}
void Check(bool condition,const char* message){if(!condition)throw std::runtime_error(message);}
void Frame() {
    using namespace Gallery;
    WeaponAssignment::NewFrame();buttons.clear();ImGui::NewFrame();
    ImGui::SetNextWindowPos({10,16});ImGui::SetNextWindowSize({980,1040});
    ImGui::Begin("Gallery");ImGui::BeginChild("Contents");
    if(WeaponAssignment::open)WeaponAssignment::Left();
    ImGui::EndChild();ImGui::End();
    if(WeaponAssignment::open)WeaponAssignment::Right({1920,1080});
    ImGui::Render();Gallery::keys.clear();Gallery::raw.clear();
}
void Click(const std::string& id) {
    Frame(); // Settle status text changed by the preceding action.
    const auto it=buttons.find(id);Check(it!=buttons.end(),"button must exist");
    auto& io=ImGui::GetIO();const auto point=it->second.GetCenter();
    io.AddMousePosEvent(point.x,point.y);Frame();io.AddMouseButtonEvent(0,true);Frame();io.AddMouseButtonEvent(0,false);Frame();
}
int main(){try {
    using namespace Gallery;ImGui::CreateContext();auto& io=ImGui::GetIO();
    io.IniFilename=nullptr;io.LogFilename=nullptr;io.DisplaySize={1920,1080};io.DeltaTime=1.f/60;
    unsigned char* pixels;int width,height;io.Fonts->GetTexDataAsRGBA32(&pixels,&width,&height);
    Preset outfit;outfit.name="Outfit";outfit.photo="outfit.png";outfit.weaponPhoto="old.png";
    Preset weapon;weapon.name="Sword";weapon.photo="weapon.png";weapon.weapons=true;
    const auto root=std::filesystem::temp_directory_path()/("OG-Assignment-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    WeaponAssignment::layoutFile=root/"layout.txt";
    const auto defaults=ReadWeaponAssignmentLayout(WeaponAssignment::layoutFile);
    Check(defaults.outfits==5 && defaults.weapons==5 && !defaults.registeredFirst && defaults.showNames,"new settings default to five columns, names and original order");
    std::filesystem::create_directories(root);
    {std::ofstream out(WeaponAssignment::layoutFile);out<<"4 6 1";}
    const auto legacy=ReadWeaponAssignmentLayout(WeaponAssignment::layoutFile);
    Check(legacy.showNames && legacy.registeredFirst && legacy.outfits==4 && legacy.weapons==6,"legacy preferences preserve columns and default to visible names");
    WriteWeaponAssignmentLayout(WeaponAssignment::layoutFile,{3,7});
    auto saved=ReadWeaponAssignmentLayout(WeaponAssignment::layoutFile);
    Check(saved.outfits==3 && saved.weapons==7,"independent layout persistence");
    for(const auto* bad:{"0 7","3 99","7","garbage"}) {
        {std::ofstream f(WeaponAssignment::layoutFile);f<<bad;}
        saved=ReadWeaponAssignmentLayout(WeaponAssignment::layoutFile);
        Check(saved.outfits==5 && saved.weapons==5 && !saved.registeredFirst,"bad/incomplete layout falls back safely");
    }
    {std::ofstream f(WeaponAssignment::layoutFile);f<<"4 6";}
    saved=ReadWeaponAssignmentLayout(WeaponAssignment::layoutFile);
    Check(saved.outfits==4 && saved.weapons==6 && !saved.registeredFirst,"test22 two-column preferences retained without migration");
    bool rejected=false;try{WriteWeaponAssignmentLayout(WeaponAssignment::layoutFile,{1,4});}catch(...){rejected=true;}
    Check(rejected,"invalid display settings cannot be written");
    for(const char* tail:{"", " 2", " x"}) {
        {std::ofstream f(WeaponAssignment::layoutFile);f<<"3 6 1 0 1 0"<<tail;}
        bool modes=false;const auto oldLayout=ReadWeaponAssignmentLayout(WeaponAssignment::layoutFile,&modes);
        Check(modes && oldLayout.outfits==3 && oldLayout.weapons==6 && oldLayout.registeredFirst && !oldLayout.showNames && oldLayout.outfitPortrait && !oldLayout.weaponPortrait && !oldLayout.autoRelated,"missing/invalid auto field preserves six legacy fields and defaults OFF");
    }
    // Newly captured outfits AND weapons must appear before saved-order entries.
    // These cases describe user-visible order, not an implementation comparator.
    {
        const auto originalLibrary=library;
        Preset freshOutfit=outfit;freshOutfit.photo="new-outfit.png";freshOutfit.weaponPhoto.clear();
        Preset freshWeapon=weapon;freshWeapon.photo="new-weapon.png";
        presets={freshOutfit,freshWeapon,weapon,outfit};
        const auto photos=[] {
            std::vector<std::string> result;
            for(const auto& p:WeaponAssignment::Catalog())result.push_back(p.photo);
            return result;
        };
        library.order.clear();
        Check(photos()==std::vector<std::string>{freshOutfit.photo,freshWeapon.photo,weapon.photo,outfit.photo},"no saved order preserves loaded newest-first order");
        library.order={outfit.photo,weapon.photo};
        Check(photos()==std::vector<std::string>{freshOutfit.photo,freshWeapon.photo,outfit.photo,weapon.photo},"new photos precede older saved positions in both collections");
        const auto savedOrder=library.order;
        const auto originalCommits=commits;
        WriteWeaponAssignmentLayout(WeaponAssignment::layoutFile,{4,4});
        WeaponAssignment::Begin();Frame();Frame();
        Check(buttons.at("new-outfit.png|Missing photo").Min.x<buttons.at("outfit.png|Missing photo").Min.x,"newly captured normal outfit is first in the left pane");
        Check(buttons.at("new-weapon.png|Missing photo").Min.x<buttons.at("weapon.png|Missing photo").Min.x,"newly captured weapon is first in the right pane");
        Check(library.order==savedOrder && commits==originalCommits,"browsing order fix never writes saved order or assignments");
        WeaponAssignment::Close();
        library.order={"missing-photo.png",weapon.photo,outfit.photo};
        Check(photos()==std::vector<std::string>{freshOutfit.photo,freshWeapon.photo,weapon.photo,outfit.photo},"stale saved photo IDs do not move new captures to the bottom");
        library.order={weapon.photo,outfit.photo,freshWeapon.photo,freshOutfit.photo};
        Check(photos()==std::vector<std::string>{weapon.photo,outfit.photo,freshWeapon.photo,freshOutfit.photo},"explicitly saved positions remain authoritative");
        library.order={weapon.photo,freshOutfit.photo,outfit.photo,weapon.photo};
        Check(photos()==std::vector<std::string>{freshWeapon.photo,freshOutfit.photo,outfit.photo,weapon.photo},"duplicate saved IDs follow main gallery last-position behavior");
        library=originalLibrary;
    }
    WriteWeaponAssignmentLayout(WeaponAssignment::layoutFile,{4,4});
    presets={outfit,weapon};WeaponAssignment::Begin();Frame();Frame();
    Check(!captureAllowed,"editor must disable capture shortcuts");
    Click("weapon.png|Missing photo");Check(WeaponAssignment::selected==weapon.photo,"weapon click selects");
    Check(commits==0,"selecting weapon never changes metadata");
    Click("outfit.png|Missing photo");Check(commits==1,"outfit click must assign once");
    Check(WeaponAssignmentPolicy::Linked(outfit,library)==weapon.photo,"assigned weapon");
    Click("outfit.png|X##unlink");Check(commits==2,"X only removes once, without underlying card action");
    Check(WeaponAssignmentPolicy::Linked(outfit,library).empty(),"explicit unlink suppresses embedded link");
    keys.insert(ImGuiKey_GamepadR1);Frame();keys.insert(ImGuiKey_GamepadFaceDown);Frame();
    Check(!WeaponAssignment::rightFocus,"pad select moves to outfit pane");
    keys.insert(ImGuiKey_GamepadFaceDown);Frame();Check(commits==3,"pad assigns once");
    raw.insert(16384);Frame();Check(commits==4 && WeaponAssignmentPolicy::Linked(outfit,library).empty(),"pad X unlinks");
    libraryWritable=false;keys.insert(ImGuiKey_GamepadFaceDown);Frame();
    Check(commits==4,"read-only library must reject pad writes");libraryWritable=true;
    Frame();
    const auto source=buttons.at("weapon.png|Missing photo").GetCenter();
    const auto target=buttons.at("outfit.png|Missing photo").GetCenter();
    io.AddMousePosEvent(source.x,source.y);Frame();io.AddMouseButtonEvent(0,true);Frame();
    io.AddMousePosEvent(source.x+20,source.y+20);Frame();
    io.AddMousePosEvent(target.x,target.y);Frame();Frame();
    io.AddMouseButtonEvent(0,false);Frame();Frame();
    Check(commits==5 && WeaponAssignmentPolicy::Linked(outfit,library)==weapon.photo,"drag from right onto outfit assigns once");
    for(bool portrait:{false,true}) {portraitThumbnails=portrait;for(int n=0;n<30;++n)Frame();}
    portraitThumbnails=false;Frame();
    const float oldOutfitWidth=buttons.at("outfit.png|Missing photo").GetWidth();
    const float oldWeaponWidth=buttons.at("weapon.png|Missing photo").GetWidth();
    Click("|Photos: 4 columns##weaponColumns");Frame();
    Check(WeaponAssignment::layoutSettings.weapons==5 && WeaponAssignment::layoutSettings.outfits==4,"right size button only changes right pane");
    Check(buttons.at("weapon.png|Missing photo").GetWidth()<oldWeaponWidth,"more columns make weapon photos smaller");
    Check(buttons.at("outfit.png|Missing photo").GetWidth()==oldOutfitWidth,"left photo size unchanged");
    keys.insert(ImGuiKey_GamepadL1);Frame();keys.insert(ImGuiKey_GamepadR2);Frame();
    Check(WeaponAssignment::layoutSettings.outfits==5 && WeaponAssignment::layoutSettings.weapons==5,"RT adjusts focused left pane");
    keys.insert(ImGuiKey_GamepadR1);Frame();keys.insert(ImGuiKey_GamepadL2);Frame();
    Check(WeaponAssignment::layoutSettings.weapons==4,"LT increases photo size");
    for(int count:{2,8})for(bool portrait:{false,true}) {
        WeaponAssignment::ChangeColumns(false,count);WeaponAssignment::ChangeColumns(true,count);portraitThumbnails=portrait;
        Frame();Frame();Check(commits==5,"display controls never change weapon links");
    }
    Click("|Photos: 8 columns##weaponColumns");Frame();
    Check(WeaponAssignment::layoutSettings.weapons==2,"column cycle wraps after eight");
    saved=ReadWeaponAssignmentLayout(WeaponAssignment::layoutFile);
    Check(saved.outfits==8 && saved.weapons==2,"last pane preferences saved");
    portraitThumbnails=false;
    WeaponAssignment::ChangeColumns(false,5);WeaponAssignment::ChangeColumns(true,5);
    Preset plain;plain.name="No weapons";plain.photo="plain.png";
    Preset other=outfit;other.name="Other linked";other.photo="other.png";
    other.weaponPhoto=weapon.photo;
    presets={plain,outfit,other,weapon};Frame();Frame();
    const auto beforeOrder=library.order;
    Check(buttons.at("plain.png|Missing photo").Min.x<buttons.at("outfit.png|Missing photo").Min.x,"original left order");
    keys.insert(ImGuiKey_GamepadL1);Frame();keys.insert(ImGuiKey_GamepadR3);Frame();Frame();
    Check(WeaponAssignment::layoutSettings.registeredFirst,"R3 enables registered-first order");
    Check(buttons.at("outfit.png|Missing photo").Min.x<buttons.at("other.png|Missing photo").Min.x &&
          buttons.at("other.png|Missing photo").Min.x<buttons.at("plain.png|Missing photo").Min.x,"linked outfits first with stable group order");
    Click("outfit.png|X##unlink");Frame();
    Check(WeaponAssignmentPolicy::Linked(outfit,library).empty(),"unlink while sorted");
    Check(buttons.at("other.png|Missing photo").Min.x<buttons.at("plain.png|Missing photo").Min.x &&
          buttons.at("plain.png|Missing photo").Min.x<buttons.at("outfit.png|Missing photo").Min.x,"unlinked outfit moves into original-order unlinked group");
    Check(library.order==beforeOrder && commits==6,"sorting never edits saved gallery order or extra links");
    saved=ReadWeaponAssignmentLayout(WeaponAssignment::layoutFile);
    Check(saved.outfits==5 && saved.weapons==5 && saved.registeredFirst,"sorting preference persisted with sizes");
    keys.insert(ImGuiKey_GamepadFaceRight);Frame();Check(!WeaponAssignment::open,"B returns from editor");
    WeaponAssignment::Begin();Frame();Check(WeaponAssignment::layoutSettings.outfits==5 && WeaponAssignment::layoutSettings.weapons==5 && WeaponAssignment::layoutSettings.registeredFirst,"sizes and sorting retained on reopening");
    keys.insert(ImGuiKey_GamepadL1);Frame();keys.insert(ImGuiKey_GamepadR3);Frame();Frame();
    Check(!WeaponAssignment::layoutSettings.registeredFirst && buttons.at("plain.png|Missing photo").Min.x<buttons.at("outfit.png|Missing photo").Min.x,"turning sort off restores original order");
    Item sourceItem;sourceItem.plugin="Pack.esp";sourceItem.kind="weapon";weapon.items={sourceItem};
    Preset matching=outfit;matching.photo="matching.png";sourceItem.kind="armor";matching.items={sourceItem};
    presets={plain,matching,weapon};WeaponAssignment::Begin();Frame();Frame();
    Check(buttons.at("plain.png|Missing photo").Min.x<buttons.at("matching.png|Missing photo").Min.x,"source search initially preserves order");
    Click("weapon.png|Missing photo");Frame();Click("|Find outfits");Frame();
    Check(buttons.at("matching.png|Missing photo").Min.x<buttons.at("plain.png|Missing photo").Min.x,"find button raises related outfit");
    Check(WeaponAssignment::relatedPhoto==weapon.photo && commits==6 && library.order==beforeOrder,"find does not write assignments or saved order");
    Click("|Reset search order");Frame();
    Check(buttons.at("plain.png|Missing photo").Min.x<buttons.at("matching.png|Missing photo").Min.x,"reset returns to original order");
    // Auto following uses the same source metadata as the manual button.
    Preset weapon2=weapon;weapon2.photo="weapon2.png";weapon2.name="Other weapon";
    weapon2.items[0].plugin="OtherPack.esp";
    Preset matching2=matching;matching2.photo="matching2.png";matching2.items[0].plugin="OtherPack.esp";
    presets={plain,matching,matching2,weapon,weapon2};WeaponAssignment::Begin();Frame();Frame();
    Check(!WeaponAssignment::layoutSettings.autoRelated,"auto search defaults off for legacy preferences");
    Check(buttons.at("|Portrait##assignmentOutfitMode").Max.x>900 && buttons.at("|Portrait##assignmentOutfitMode").Max.x<995,"left modes at header right");
    Check(buttons.at("|Portrait##assignmentWeaponMode").Max.x>1800 && buttons.at("|Portrait##assignmentWeaponMode").Max.x<1902,"right modes at header right");
    Check(buttons.at("|Normal##assignmentOutfitMode").Min.y<buttons.at("|Photos: 5 columns##outfitColumns").Min.y,"left modes above list controls");
    Check(buttons.at("|Normal##assignmentWeaponMode").Min.y<=buttons.at("|Photos: 5 columns##weaponColumns").Min.y,"right modes on top control row");
    Click("weapon.png|Missing photo");Frame();
    Check(WeaponAssignment::relatedPhoto.empty(),"OFF selection leaves manual sort unchanged");
    Click("|Find outfits");Frame();Check(WeaponAssignment::relatedPhoto==weapon.photo,"manual find retained while auto is off");
    Click("|Reset search order");Frame();
    Click("|Auto sort by selected weapon");Frame();
    Check(WeaponAssignment::layoutSettings.autoRelated && WeaponAssignment::relatedPhotos.contains(matching.photo) && !WeaponAssignment::relatedPhotos.contains(matching2.photo),"enabling auto searches current selection");
    Click("weapon2.png|Missing photo");Frame();Frame();
    Check(WeaponAssignment::relatedPhoto==weapon2.photo && WeaponAssignment::relatedPhotos.contains(matching2.photo) && !WeaponAssignment::relatedPhotos.contains(matching.photo),"new weapon selection updates source candidates");
    Check(buttons.at("matching2.png|Missing photo").Min.x<buttons.at("plain.png|Missing photo").Min.x,"auto raises matching outfits");
    Preset newMatch=matching2;newMatch.photo="newmatch.png";presets.insert(presets.begin()+3,newMatch);
    Frame();Frame();Frame();
    Check(!WeaponAssignment::relatedPhotos.contains(newMatch.photo),"unchanged selection does not rerun candidate search each frame");
    Click("|Find outfits");Frame();Check(WeaponAssignment::relatedPhotos.contains(newMatch.photo),"manual button can refresh cached auto candidates");
    Check(commits==6 && library.order==beforeOrder,"auto search does not assign or save gallery order");
    Click("|Auto sort by selected weapon");Frame();
    Check(!WeaponAssignment::layoutSettings.autoRelated && WeaponAssignment::relatedPhoto.empty(),"OFF clears auto candidate order");
    Check(buttons.at("plain.png|Missing photo").Min.x<buttons.at("matching2.png|Missing photo").Min.x,"OFF restores browsing order");
    Click("|Auto sort by selected weapon");Frame();
    Check(ReadWeaponAssignmentLayout(WeaponAssignment::layoutFile).autoRelated,"auto preference persists");
    WeaponAssignment::Close();WeaponAssignment::Begin();Frame();Frame();
    Check(WeaponAssignment::layoutSettings.autoRelated && WeaponAssignment::relatedPhoto.empty(),"reopen retains preference without selecting or assigning a weapon");
    Click("weapon.png|Missing photo");Frame();Frame();
    Check(WeaponAssignment::relatedPhoto==weapon.photo,"stored preference follows the first new selection");
    Click("|Reset search order");Frame();Frame();
    Check(!WeaponAssignment::layoutSettings.autoRelated && WeaponAssignment::relatedPhoto.empty() && !ReadWeaponAssignmentLayout(WeaponAssignment::layoutFile).autoRelated,"reset disables auto and does not immediately reapply");
    Click("|Auto sort by selected weapon");Frame();
    presets={plain,matching,matching2,weapon2};Frame();Frame();
    Check(WeaponAssignment::selected.empty() && WeaponAssignment::relatedPhoto.empty(),"lost weapon selection clears automatic candidates");
    Click("|Auto sort by selected weapon");Frame();
    Check(commits==6 && library.order==beforeOrder,"all display/search controls preserve assignment data");
    const auto fit=FitAssignmentPhoto(200,200,.72f);
    Check(fit[0]>0 && std::abs(fit[1])<.001f && std::abs(fit[2]-144)<.001f && std::abs(fit[3]-200)<.001f,"portrait source contained in normal square without crop");
    const auto wideFit=FitAssignmentPhoto(200,200,2.f);
    Check(wideFit[0]==0 && wideFit[1]==50 && wideFit[2]==200 && wideFit[3]==100,"landscape source contained without crop");
    const auto badgeFit=FitAssignmentPhoto(200,300,1.f,true);
    Check(badgeFit[0]==0 && badgeFit[1]==100 && badgeFit[2]==200 && badgeFit[3]==200,"badge anchors bottom instead of vertical centering");
    const auto narrowBadge=FitAssignmentPhoto(200,200,.5f,true);
    Check(narrowBadge[0]==100 && narrowBadge[1]==0 && narrowBadge[2]==100 && narrowBadge[3]==200,"badge anchors right instead of horizontal centering");
    Click("|Show preset names");Frame();
    Check(!WeaponAssignment::layoutSettings.showNames,"name visibility checkbox works");
    Check(!ReadWeaponAssignmentLayout(WeaponAssignment::layoutFile).showNames,"name visibility persists");
    presets={outfit,weapon};Frame();Frame();
    portraitThumbnails=false;weaponDisplay.portrait=false;Frame();Frame();
    const auto normalWeapon=buttons.at("weapon.png|Missing photo").GetSize();
    portraitThumbnails=true;Frame();Frame();
    Check(buttons.at("weapon.png|Missing photo").GetSize().y==normalWeapon.y,"outfit mode cannot change weapon image height");
    weaponDisplay.portrait=true;Frame();Frame();
    Check(buttons.at("weapon.png|Missing photo").GetSize().y==normalWeapon.y,"main weapon mode cannot change assignment pane");
    const auto normalOutfit=buttons.at("outfit.png|Missing photo").GetSize();
    Click("|Portrait##assignmentWeaponMode");Frame();
    Check(buttons.at("weapon.png|Missing photo").GetSize().y>normalWeapon.y,"right portrait button changes right pane");
    Check(buttons.at("outfit.png|Missing photo").GetSize().y==normalOutfit.y,"right mode leaves left pane unchanged");
    Click("|Portrait##assignmentOutfitMode");Frame();
    Check(buttons.at("outfit.png|Missing photo").GetSize().y>normalOutfit.y,"left portrait button changes left pane");
    Check(portraitThumbnails && weaponDisplay.portrait,"editor buttons never alter main gallery modes");
    Click("|Normal##assignmentWeaponMode");Frame();
    Check(buttons.at("weapon.png|Missing photo").GetSize().y==normalWeapon.y,"right normal button restores right pane");
    saved=ReadWeaponAssignmentLayout(WeaponAssignment::layoutFile);
    Check(saved.outfitPortrait && !saved.weaponPortrait,"independent modes persist with other preferences");
    Check(!saved.showNames && saved.outfits==5 && saved.weapons==5,"mode changes retain name and column preferences");
    WeaponAssignment::Close();portraitThumbnails=false;weaponDisplay.portrait=true;
    WeaponAssignment::Begin();Frame();Frame();
    Check(WeaponAssignment::layoutSettings.outfitPortrait && !WeaponAssignment::layoutSettings.weaponPortrait,"reopen keeps independent modes despite changed main modes");
    const int priorCommits=commits;
    Click("|Normal##assignmentOutfitMode");Frame();
    Check(!portraitThumbnails && weaponDisplay.portrait && commits==priorCommits,"mode controls only write display preferences");
    // An older four-field layout inherits each main mode once, retaining the
    // saved size/sort/name choices. New six-field layout is authoritative.
    {std::ofstream f(WeaponAssignment::layoutFile);f<<"3 6 1 0";}
    WeaponAssignment::Begin();
    bool modesLoaded=false;saved=ReadWeaponAssignmentLayout(WeaponAssignment::layoutFile,&modesLoaded);
    Check(modesLoaded && !saved.outfitPortrait && saved.weaponPortrait,"legacy modes migrate once from main settings");
    Check(saved.outfits==3 && saved.weapons==6 && saved.registeredFirst && !saved.showNames,"migration retains all legacy fields");
    for(const char* tail:{"1","2 0","0 3","x 1"}) {
        {std::ofstream f(WeaponAssignment::layoutFile);f<<"3 6 1 0 "<<tail;}
        modesLoaded=true;saved=ReadWeaponAssignmentLayout(WeaponAssignment::layoutFile,&modesLoaded);
        Check(!modesLoaded && saved.outfits==3 && saved.weapons==6 && saved.registeredFirst && !saved.showNames,"invalid mode pair preserves legacy preferences without partial migration");
    }
    WeaponAssignment::Begin();++studioOpenSerial;Frame();Check(!WeaponAssignment::open,"new session clears editor state");
    Check(presets[0].weaponPhoto=="old.png" && presets[1].weapons,"editor must not rewrite presets");
    std::filesystem::remove_all(root);
    ImGui::DestroyContext();std::cout<<"Actual assignment editor mouse/pad/overlay/read-only/session tests passed\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what();if(ImGui::GetCurrentContext())ImGui::DestroyContext();return 1;}}
