#pragma once
namespace Gallery::WorldModelMenu {
void Update(bool needed); // game-thread only, outside the model mutex
bool Requested();
}
