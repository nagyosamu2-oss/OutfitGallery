extern unsigned libraryRevision;
namespace SpellIconUI {
std::map<std::string,std::array<LauncherSpellIcon,2>> cache;
unsigned presetSerial=~0u,librarySerial=~0u;
const std::array<LauncherSpellIcon,2>& Hands(const Preset& p) {
    if(presetSerial!=presetRevision || librarySerial!=libraryRevision){cache.clear();presetSerial=presetRevision;librarySerial=libraryRevision;}
    const auto found=cache.find(p.photo);if(found!=cache.end())return found->second;
    return cache.emplace(p.photo,LauncherSpellHands(p,ResolveLauncherSpellIcon)).first->second;
}
}
std::vector<std::string> DrawRegisteredHandIcons(const Preset&,UI::ImVec2 a,UI::ImVec2 b,const std::array<LauncherSpellIcon,2>& hands) {
    std::vector<std::string> paths;
    const float size=std::min({UiPx(36.f),(b.x-a.x)*.25f,(b.y-a.y)*.25f});
    const float inset=UiPx(3.f);auto* draw=UI::GetWindowDrawList();
    for(unsigned hand=0;hand<2;++hand) {
        const auto source=PNGIIStandardIconPath(hands[hand],SpellIconAssetExists);if(source.empty())continue;
        auto& path=paths.emplace_back(source);
        auto* texture=LoadPortraitView(path);if(!texture)continue;
        const float x=hand?b.x-inset-size:a.x+inset;
        const UI::ImVec2 lo{x,b.y-inset-size},hi{x+size,b.y-inset};
        UI::ImDrawListManager::AddRectFilled(draw,lo,hi,0xAA000000,0.f,0);
        UI::ImDrawListManager::AddImage(draw,texture,lo,hi,{0,0},{1,1},LauncherSpellIconColor(hands[hand]));
    }
    return paths;
}
// Shared by the gallery and launcher. Returns the cache path even on a retry.
std::string DrawRegisteredVoiceIcon(const Preset& p,UI::ImVec2 a,UI::ImVec2 b) {
    const auto path=PNGIIStandardIconPath(LauncherVoiceIcon(p),SpellIconAssetExists);if(path.empty())return {};
    auto* texture=LoadPortraitView(path);if(!texture)return path;
    const float size=std::min({UiPx(36.f),(b.x-a.x)*.25f,(b.y-a.y)*.25f});
    const float inset=UiPx(3.f);
    const UI::ImVec2 lo{b.x-inset-size,b.y-inset-size*2.f-UiPx(3.f)},hi{b.x-inset,b.y-inset-size-UiPx(3.f)};
    auto* draw=UI::GetWindowDrawList();
    UI::ImDrawListManager::AddRectFilled(draw,lo,hi,0xAA000000,0.f,0);
    UI::ImDrawListManager::AddImage(draw,texture,lo,hi,{0,0},{1,1},0xFFFFFFFF);
    return path;
}
