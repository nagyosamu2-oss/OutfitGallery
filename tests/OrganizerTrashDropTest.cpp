// Exercise the actual drop handler with Dear ImGui mouse events, without Skyrim.
#include "imgui.h"
#include "imgui_internal.h"
#include "GalleryOrganize.h"
#include <cstring>
#include <stdexcept>
#include <iostream>
namespace UI {
using ImGui::GetDragDropPayload;using ImGui::BeginDragDropTarget;
using ImGui::AcceptDragDropPayload;using ImGui::EndDragDropTarget;
using ImGui::SetTooltip;using ::ImGuiDragDropFlags_AcceptBeforeDelivery;
}
namespace Gallery {
const char* Tr(const char* text){return text;}
#include "OrganizerTrashDrop.inc"
}
ImVec2 source,target;
bool enabled=true;
const char* payloadType="OUTFIT_ORGANIZE";
std::set<std::string> selection={"a","b","hidden"};
std::vector<std::string> delivered;
void Check(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
void Frame() {
    ImGui::NewFrame();
    ImGui::SetNextWindowPos({0,0});ImGui::SetNextWindowSize({600,400});
    ImGui::Begin("Organizer drop test",nullptr,ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoResize);
    ImGui::Button("Photo",{100,100});source=ImGui::GetItemRectMin();source.x+=40;source.y+=40;
    if(ImGui::BeginDragDropSource()) {
        const int token=1;ImGui::SetDragDropPayload(payloadType,&token,sizeof(token));
        ImGui::TextUnformatted("Selection");ImGui::EndDragDropSource();
    }
    ImGui::SameLine();ImGui::Button("Trash",{100,100});target=ImGui::GetItemRectMin();target.x+=40;target.y+=40;
    std::vector<std::string> queued;
    Gallery::OrganizerTrashDropTarget(enabled,{"a","b","c"},selection,queued);
    if(!queued.empty())delivered=queued;
    ImGui::End();ImGui::Render();
}
void Drag(bool releaseOverTrash=true) {
    auto& io=ImGui::GetIO();
    io.AddMousePosEvent(source.x,source.y);Frame();io.AddMouseButtonEvent(0,true);Frame();
    io.AddMousePosEvent(source.x+30,source.y+30);Frame();
    io.AddMousePosEvent(target.x,target.y);Frame();Frame();
    Check(delivered.empty(),"hovering must not trash photos");
    if(!releaseOverTrash){io.AddMousePosEvent(500,300);Frame();}
    io.AddMouseButtonEvent(0,false);Frame();Frame();
}
int main(){try {
    ImGui::CreateContext();auto& io=ImGui::GetIO();
    io.IniFilename=nullptr;io.LogFilename=nullptr;io.DisplaySize={800,600};io.DeltaTime=1.f/60;
    unsigned char* pixels;int width,height;io.Fonts->GetTexDataAsRGBA32(&pixels,&width,&height);
    Frame();Frame();Drag();
    Check(delivered==std::vector<std::string>({"a","b"}),"drop includes visible selection only");
    delivered.clear();enabled=false;Drag();Check(delivered.empty(),"read-only or Trash view refuses drops");
    enabled=true;payloadType="OG_ORGANIZER_TAB";Drag();Check(delivered.empty(),"tab drag must not trash photos");
    payloadType="OUTFIT_ORGANIZE";selection.clear();Drag();Check(delivered.empty(),"empty selection cannot trash");
    selection={"b"};Drag(false);Check(delivered.empty(),"release outside Trash cancels");
    Drag();Check(delivered==std::vector<std::string>({"b"}),"single-photo drop works after cancelled drag");
    ImGui::DestroyContext();std::cout<<"Organizer Trash drag/drop passed\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
