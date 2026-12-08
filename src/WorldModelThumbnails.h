#pragma once
#include "Presets.h"
#include <vector>
namespace Gallery::WorldModelThumbnails {
struct Stats {std::size_t ready{},skipped{},bytes{};unsigned lastMs{};};
void Begin(unsigned session); // render/UI thread only
void* View(const Item&);float Aspect(const Item&);bool Skipped(const Item&);
void Pump(const std::vector<Item>& visible,unsigned session,const std::vector<Item>& nearby={});
void Pause();void Clear();Stats Statistics();
}
