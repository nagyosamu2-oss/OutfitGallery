#pragma once
#include "Presets.h"
#include "WorldModelThumbnailTypes.h"
namespace Gallery::WorldModel {
// Requests contain identifiers only; all forms and scene changes stay on Tick.
void Request(const Item&, unsigned session);
void ClearRequest();
void Prime(const std::vector<Item>&, unsigned session); // game-thread; at most one mesh is warmed
bool Due(); // keep game-thread cleanup alive after the gallery closes
void Tick(bool editorActive, unsigned session, bool hostVisible=true);
void BeforeRender(); // native IMenu::PostDisplay only; never SMF before-render
void BeforeLoad();
void* View(); // render-thread only; borrowed until the next BeforeRender
ModelThumbnailOutcome ReadThumbnail(const Item&,unsigned session,ModelThumbnailImage&); // render-thread; verifies captured item/session
float Aspect();
std::string Message();
}
