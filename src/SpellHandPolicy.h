#pragma once
namespace Gallery::SpellHandPolicy {
constexpr bool Clear(bool enabled,bool hasTarget,bool coveredByTwoHandSpell){return enabled && !hasTarget && !coveredByTwoHandSpell;}
}
