#pragma once
#include "Smithing.h"
#include <string>
namespace Gallery {
struct SmithingDisplayName {
    std::string stored;
    int owner{-1};
    unsigned customLength{};
    float temper{1.f};
    bool message{},quest{};
};
// Only a tracked, unchanged reproduction can use this exception. Compare with
// a separate engine-generated default cache, never localized suffix heuristics.
inline bool IsDefaultSmithingName(bool reproduction,float initial,float current,bool expectedValid,
    const SmithingDisplayName& actual,const SmithingDisplayName& expected) {
    return reproduction && ValidSmithing(initial) && current==initial && expectedValid &&
        actual.owner==-1 && expected.owner==-1 && !actual.customLength && !expected.customLength &&
        !actual.message && !actual.quest && !expected.message && !expected.quest &&
        std::isfinite(actual.temper) && std::isfinite(expected.temper) &&
        actual.temper==expected.temper && actual.stored==expected.stored;
}
}
