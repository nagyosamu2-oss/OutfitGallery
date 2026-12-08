#pragma once
#include "Presets.h"
#include "ClothingEditHistory.h"
#include "ClothingEditLocks.h"
#include "ClothingEditTarget.h"
namespace Gallery {
struct TryOnCustomState {
    unsigned session{};
    std::uint32_t actorID{}; // fixed for the entire editor session
    bool ready{}, closeRequested{}, appearanceOnly{}, addMissing{};
    int operation{}; // 0 toggle, 1 undo, 2 redo, 3 reset, 4 cancel, 5 commit, 6 catalog, 7 toggle head/accessory photo, 8 set checked, 9 current outfit source plugins, 10 temporary hover appearance, 11 restore confirmed appearance, 12 toggle selected-part lock, 13 all-plugin name search
    std::size_t action{};
    bool enabled{},includeWigs{},sameSourceCandidates{},excludeOfficial{};
    std::uint32_t wigSlots{0x802};
    std::vector<bool> wearingSeen,compatibleRows,locked; // transient editor-session locks, never serialized
    std::string plugin, error;
    std::vector<Item> rows, candidates;
    std::optional<Preset> candidatePreset;
    std::vector<std::size_t> visibleRows;
    bool nameSearchActive{},nameSearchRaceOnly{};
    std::string nameSearchQuery;
    std::size_t nameSearchMatches{};
    std::vector<std::size_t> nameBrowseRows; // IDs remain stable; catalog changes never alter equipped selections
    std::map<std::string,std::vector<std::size_t>> photoRows;
    ClothingEditHistory history;
    Preset current;
    std::optional<Preset> hoverPreview;std::optional<std::size_t> hoverRow;unsigned revision{};
    std::vector<std::string> plugins,sourcePlugins;
};
}
