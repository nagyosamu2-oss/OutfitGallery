#define NOMINMAX
#include "imgui.h"
#include "imgui_internal.h"
#include "GalleryToolbarNavigation.h"
#include <iostream>
#include <stdexcept>
#include <string>
namespace UI {using namespace ImGui;using ::ImGuiWindowFlags_NoNavInputs;using ::ImGuiWindowFlags_NavFlattened;using ::ImGuiItemFlags_NoNav;}
namespace Gallery {
GalleryToolbarNavigation galleryToolbar;
#include "GalleryToolbarUI.inc"
}
void Check(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
unsigned equipment{},draws{},photoApplies{},categoryChanges{},photoIndex=2,closed{};
ImGuiID equipmentID{},drawID{},headerID{},optionsID{},optionValueID{};ImRect headerRect;ImGuiWindow* content{};bool expanded{},optionsOpen{},optionValue{};
int extraOptions{};ImGuiID lastExtraID{};ImRect lastExtraRect;
void Frame(){
 ImGui::NewFrame();auto& nav=Gallery::galleryToolbar;
 unsigned edges{};
 if(ImGui::IsKeyPressed(ImGuiKey_GamepadFaceDown,false))edges|=4096;
 if(ImGui::IsKeyPressed(ImGuiKey_GamepadL1,false))edges|=256;
 if(ImGui::IsKeyPressed(ImGuiKey_GamepadFaceRight,false))edges|=8192;
 const bool popup=ImGui::IsPopupOpen(nullptr,ImGuiPopupFlags_AnyPopupId);
 nav.Update(1,true,!popup && !nav.popupOpen,ImGui::IsKeyPressed(ImGuiKey_GamepadR3,false),(edges&nav.Shoulders)!=0,(edges&8192)!=0);
 edges=nav.PhotoFrame(edges);
 if(nav.transition)ImGui::ClearActiveID();
 ImGui::SetNextWindowPos({0,0});ImGui::SetNextWindowSize({700,700});
 ImGui::Begin("Gallery",nullptr,Gallery::GalleryToolbarWindowFlags(ImGuiWindowFlags_NoSavedSettings));
 Gallery::BeginGalleryToolbarControls();
 Gallery::FocusGalleryToolbarEntry(true);
 if(ImGui::Button("Equipment"))++equipment;equipmentID=ImGui::GetItemID();
 ImGui::SameLine();ImGui::Button("Edit outfit");
 Gallery::EndGalleryToolbarControls();
 ImGui::BeginChild("Contents",{0,0},false,Gallery::GalleryToolbarWindowFlags(0,true));content=ImGui::GetCurrentWindow();
 Gallery::BeginGalleryToolbarControls();
 expanded=ImGui::CollapsingHeader("Equipment & random try-on");headerID=ImGui::GetItemID();headerRect={ImGui::GetItemRectMin(),ImGui::GetItemRectMax()};
 if(expanded){if(ImGui::Button("Draw and try on"))++draws;drawID=ImGui::GetItemID();}
 Gallery::EndGalleryToolbarControls();
 {Gallery::GalleryToolbarControlsScope upperControls;
 optionsOpen=ImGui::CollapsingHeader("Options");optionsID=ImGui::GetItemID();
 if(optionsOpen){ImGui::Checkbox("Option value",&optionValue);optionValueID=ImGui::GetItemID();}
 if(optionsOpen)for(int n=0;n<extraOptions;++n){bool value=false;ImGui::Checkbox(("Long option "+std::to_string(n)).c_str(),&value);lastExtraID=ImGui::GetItemID();lastExtraRect={ImGui::GetItemRectMin(),ImGui::GetItemRectMax()};}
 }
 {Gallery::GalleryPhotoNavScope photoNav;
 ImGui::BeginChild("Photos",{0,250},false,ImGuiWindowFlags_NoNavInputs);
 for(int n=0;n<4;++n)ImGui::Button(("Photo "+std::to_string(n)).c_str(),{100,30});
 ImGui::EndChild();}
 if(nav.PhotosEnabled()){
  if(edges&4096)++photoApplies;
  if(edges&256)++categoryChanges;
  if(edges&8192)++closed;
  if(ImGui::IsKeyPressed(ImGuiKey_GamepadDpadUp,false) && photoIndex) --photoIndex;
 }
 ImGui::EndChild();ImGui::End();nav.popupOpen=ImGui::IsPopupOpen(nullptr,ImGuiPopupFlags_AnyPopupId);ImGui::Render();
}
void Press(ImGuiKey key){auto& io=ImGui::GetIO();io.AddKeyEvent(key,true);Frame();io.AddKeyEvent(key,false);Frame();Frame();}
int main(){try{
 using Gallery::GalleryToolbarNavigation;
 {GalleryToolbarNavigation n;
  n.Update(1,true,true,true,false);Check(n.toolbar && n.entered && n.transition,"R3 explicitly enters toolbar");
  Check(!n.PhotosEnabled() && !n.PhotoFrame(4096|128),"Entry cannot also apply a photo");
  n.Update(1,true,false,true,true);Check(n.toolbar && !n.transition,"Popup/busy keeps ownership and ignores switch");
  n.Update(1,true,false,false,false,true);Check(n.toolbar && !n.transition,"Popup-owned B does not leave toolbar");
  n.Update(1,true,true,false,false,true);Check(!n.toolbar && n.returned && !n.shoulderReturn && n.PhotoFrame(8192)==0 && !n.PhotosEnabled(),"B returns and cannot also close photos");
  n.Update(1,true,true,true,false);
  n.Update(1,true,true,false,true);Check(!n.toolbar && n.returned && n.shoulderReturn && n.PhotosEnabled(),"Shoulder returns to photos");
  Check(n.PhotoFrame(4096|256|0x10000)==(256|0x10000),"Shoulder return retains category keys and drops A");
  n.Update(1,true,true,true,false);n.Update(1,true,true,true,false);Check(n.returned && !n.shoulderReturn && !n.PhotosEnabled(),"R3 return frame cannot apply anything");
  n.Update(1,true,true,true,false);n.Update(1,false,true,true,false);Check(!n.toolbar && n.returned,"Editor/modal owner ends main toolbar mode");
  n.Update(2,true,true,false,false);Check(!n.toolbar && !n.takeFocus && n.session==2,"New session starts in photo mode");
 }
 ImGui::CreateContext();auto& io=ImGui::GetIO();io.IniFilename=nullptr;io.DisplaySize={1280,720};io.DeltaTime=1.f/60;
 io.ConfigFlags|=ImGuiConfigFlags_NavEnableGamepad;io.BackendFlags|=ImGuiBackendFlags_HasGamepad;
 unsigned char* pixels;int w,h;io.Fonts->GetTexDataAsRGBA32(&pixels,&w,&h);Frame();Frame();
 Press(ImGuiKey_GamepadDpadUp);Press(ImGuiKey_GamepadDpadUp);Press(ImGuiKey_GamepadDpadUp);
 Check(photoIndex==0 && !Gallery::galleryToolbar.toolbar && equipment==0,"Photo Up clamps without entering header");
 photoIndex=2;Press(ImGuiKey_GamepadR3);
 Check(Gallery::galleryToolbar.toolbar && GImGui->NavId==equipmentID && equipment==0 && photoApplies==0,"R3 focuses Equipment without executing it");
 Press(ImGuiKey_GamepadFaceDown);if(equipment!=1 || photoApplies!=0)std::cerr<<"equipment="<<equipment<<" photos="<<photoApplies<<" mode="<<Gallery::galleryToolbar.toolbar<<" nav="<<GImGui->NavId<<" expected="<<equipmentID<<"\n";Check(equipment==1 && photoApplies==0,"A executes only focused toolbar button");
 Press(ImGuiKey_GamepadDpadDown);
 Check(GImGui->NavId==headerID && GImGui->NavId!=content->ChildId,"Down enters the random header directly, without focusing the content region");
 Press(ImGuiKey_GamepadFaceDown);
 Check(expanded,"Upper random try-on header can be opened by native A");
 Press(ImGuiKey_GamepadDpadDown);Check(GImGui->NavId==drawID,"Down reaches expanded random try-on controls");
 Press(ImGuiKey_GamepadFaceDown);Check(draws==1 && photoApplies==0,"Random control A does not also equip a photo");
 Press(ImGuiKey_GamepadDpadDown);Check(GImGui->NavId==optionsID,"Down reaches Options within upper mode");
 Press(ImGuiKey_GamepadFaceDown);Check(optionsOpen,"Options opens with native A");
 Press(ImGuiKey_GamepadDpadDown);Check(GImGui->NavId==optionValueID,"Options contents remain reachable");
 Press(ImGuiKey_GamepadFaceDown);Check(optionValue && photoApplies==0,"Option checkbox A does not apply a photo");
 for(int n=0;n<3;++n)Press(ImGuiKey_GamepadDpadDown);
 Check(GImGui->NavId==optionValueID,"Bottom of upper controls never enters photo region");
 for(int n=0;n<4;++n)Press(ImGuiKey_GamepadDpadUp);
 Check(GImGui->NavId==equipmentID,"Up crosses content boundary back to title controls directly");
 for(int n=0;n<4;++n)Press(ImGuiKey_GamepadDpadDown);
 Check(GImGui->NavId==optionValueID,"Down reaches the option checkbox without a region stop");
 io.AddKeyEvent(ImGuiKey_GamepadR3,true);io.AddKeyEvent(ImGuiKey_GamepadFaceDown,true);Frame();
 if(Gallery::galleryToolbar.toolbar || draws!=1 || photoApplies!=0)std::cerr<<"return mode="<<Gallery::galleryToolbar.toolbar<<" transition="<<Gallery::galleryToolbar.transition<<" draws="<<draws<<" photos="<<photoApplies<<" r3="<<ImGui::IsKeyDown(ImGuiKey_GamepadR3)<<"\n";
 Check(!Gallery::galleryToolbar.toolbar && draws==1 && photoApplies==0,"R3 plus A on return cannot execute either side");
 Check(optionValue,"R3 plus A cannot toggle the previously focused option");
 io.AddKeyEvent(ImGuiKey_GamepadR3,false);io.AddKeyEvent(ImGuiKey_GamepadFaceDown,false);Frame();Frame();
 Check(photoIndex==2,"R3 return preserves photo position");
 Press(ImGuiKey_GamepadFaceDown);Check(photoApplies==1 && draws==1 && equipment==1,"A after returning applies only the retained photo");
 Press(ImGuiKey_GamepadR3);const auto oldEquipment=equipment;
 io.AddKeyEvent(ImGuiKey_GamepadL1,true);io.AddKeyEvent(ImGuiKey_GamepadFaceDown,true);Frame();
 Check(!Gallery::galleryToolbar.toolbar && categoryChanges==1 && equipment==oldEquipment && photoApplies==1,"Shoulder return switches category without executing A");
 io.AddKeyEvent(ImGuiKey_GamepadL1,false);io.AddKeyEvent(ImGuiKey_GamepadFaceDown,false);Frame();Frame();
 Press(ImGuiKey_GamepadR3);Press(ImGuiKey_GamepadFaceRight);
 Check(!Gallery::galleryToolbar.toolbar && closed==0 && photoIndex==2,"B in upper mode returns to retained photo without closing tool");
 Press(ImGuiKey_GamepadFaceRight);Check(closed==1,"Next B in photo mode retains normal close behavior");
 extraOptions=32;Press(ImGuiKey_GamepadR3);Frame();Frame();
 for(int n=0;n<40;++n)Press(ImGuiKey_GamepadDpadDown);
 Check(GImGui->NavId==lastExtraID && content->Scroll.y>0,"Flattened upper controls still scroll to long option lists");
 Check(lastExtraRect.Min.y>=content->Pos.y && lastExtraRect.Max.y<=content->Pos.y+content->Size.y,"Focused lower option is visible after native scrolling");
 ImGui::DestroyContext();std::cout<<"Main toolbar mode and native gamepad navigation passed\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
