#include "RandomTryOnNames.h"
#include "RandomTryOnColors.h"
#include "TryOnHeadPolicy.h"
#include "TryOnCustomization.h"
#include <cassert>
#include <set>
#include "MixPaletteFixture.h"

static void CheckReportedOutfitPalettes() {
    using namespace Gallery::RandomTryOn;
    struct Item {std::string name;};
    struct Part {Item item;std::uint32_t slots;bool torso;};
    std::vector<Part> records;
    for(const auto& record:MixPaletteRecords)records.push_back({{std::string(record.name)},record.slots,(record.slots&4u)!=0});
    std::vector<const Part*> pool;for(const auto& record:records)pool.push_back(&record);
    const auto get=[&](std::string_view name) {
        const auto it=std::find_if(pool.begin(),pool.end(),[&](const auto* p){return p->item.name==name;});
        assert(it!=pool.end());return *it;
    };
    for(bool royal:{false,true}) {
        const auto* body=get(royal?"Shattered Royal Armor Golden Cuirass":"Corsican Raider Crop Top 4");
        const auto* a=get(royal?"Shattered Royal Armor Golden Cape":"Corsican Raider Boots 4");
        const auto* b=get(royal?"Shattered Royal Armor Golden Wristguard":"Corsican Raider Jacket 4");
        std::set<std::string> seenA,seenB;bool independentlyMixed=false;
        for(unsigned seed=0;seed<128;++seed) {
            std::mt19937 rng(seed);
            std::vector<const Part*> selected{body,a,b};
            MixColorVariantParts(selected,pool,rng,true);
            assert(selected[0]==body && selected[1]->slots==a->slots && selected[2]->slots==b->slots);
            assert(ColorVariantStem(selected[1]->item.name)==ColorVariantStem(a->item.name));
            assert(ColorVariantStem(selected[2]->item.name)==ColorVariantStem(b->item.name));
            seenA.insert(selected[1]->item.name);seenB.insert(selected[2]->item.name);
            independentlyMixed|=(selected[1]==a)!=(selected[2]==b);
        }
        assert(seenA.size()==(royal?3u:5u));
        assert(seenB.size()==(royal?3u:5u));
        assert(independentlyMixed);
        // Inferred outfits use the same transformed catalog names for ranking.
        const auto torso=MixedOutfitName(ParseOutfitName(body->item.name));
        const auto anchor=MixedOutfitName(ParseOutfitName(a->item.name));
        const auto baseline=FillMatch(ParseFillName(torso),ParseFillName(anchor),{},true);
        for(const auto& name:seenA) {
            const auto part=MixedOutfitName(ParseOutfitName(name));
            assert(NumberMatch(torso.number,part.number)==0);
            assert(FillMatch(ParseFillName(torso),ParseFillName(part),{},true)==baseline);
        }
    }
    assert(MixedOutfitName(ParseOutfitName("Corsican Raider Boots 4")).number.empty());
    assert(ParseOutfitName("Corsican Raider Boots 4").number=="4");
    assert(MixedOutfitName(ParseOutfitName("Collection Series 2 Boots Blue")).family!=
           MixedOutfitName(ParseOutfitName("Collection Series 20 Boots Red")).family);
    assert(ColorVariantStem("Collection Series2 Boots Blue 4")!=ColorVariantStem("Collection Series20 Boots Red 2"));
    assert(ColorVariantStem("Corsican Raider Boots 4")!=ColorVariantStem("Corsican Raider Boots 4 Damaged"));
    assert(ColorVariantStem("Corsican Raider Boots B")!=ColorVariantStem("Corsican Raider Boots A"));
    assert(MixNameWords("Dark Mist Red",false)=="dark mist");
    assert(MixNameWords("Dark Plum Mist",false)=="mist");
}

static void CheckRandomHeads() {
    using namespace Gallery::RandomTryOn;
    std::mt19937 rng(17),original=rng;
    for(int n=0;n<100;++n)assert(IncludeHeadEquipment(false,rng));
    assert(rng==original); // OFF preserves the old random sequence
    bool included=false,omitted=false;
    for(int n=0;n<128;++n){const bool head=IncludeHeadEquipment(true,rng);included|=head;omitted|=!head;}
    assert(included && omitted);
    for(unsigned slot:{0u,1u,11u,12u}) {
        const auto head=1u<<slot;
        assert(!KeepHeadEquipment(head,false) && KeepHeadEquipment(head,true));
        assert(KeepHeadEquipment(head|4u,false)); // integrated torso remains
        assert(!KeepHeadEquipment(head|0x10000u,false)); // multi-slot head part is removed as a unit
    }
    for(auto other:{0u,4u,8u,0x80u,0x1000'0000u})assert(KeepHeadEquipment(other,false));
}
int main() {
    CheckRandomHeads();
    CheckReportedOutfitPalettes();
    using namespace Gallery::RandomTryOn;
    for (const auto* style : {"Gothic", "Casual", "Tactical"}) {
        const auto shorts = ParseOutfitName(std::string(style) + " Volkihar Shorts");
        const auto top = ParseOutfitName(std::string(style) + " Volkihar Crop Top");
        const auto other = ParseOutfitName(std::string(style == std::string_view("Casual") ? "Gothic" : "Casual") + " Volkihar Crop Top");
        const auto shared = CommonSeriesPrefix(ParseFillName(shorts).series, ParseFillName(top).series);
        assert(shared == shorts.family);
        assert(HasSeriesPrefix(ParseFillName(top).series, shared));
        assert(!HasSeriesPrefix(ParseFillName(other).series, shared));
    }
    const auto nurse = ParseOutfitName("AE PinkyNurse Body B");
    assert(nurse.family == "ae pinky nurse" && nurse.number == "b");
    for (const auto* text : {"AE PinkyNurse Hat B", "AE PinkyNurse Skirt B", "AE PinkyNurse Top B",
                             "AE PinkyNurse Glove B", "AE PinkyNurse St B"}) {
        const auto part = ParseOutfitName(text);
        assert(part.family == nurse.family && part.number == "b");
    }
    for (const auto* text : {"AE PinkyNurse Feet A", "AE PinkyNurse ID Card", "AE PinkyNurse EyeACC"}) {
        const auto part = ParseOutfitName(text);
        assert(part.family == nurse.family);
        assert(HasSeriesPrefix(ParseFillName(part).series, ParseFillName(nurse).series));
    }
    assert(NumberMatch(nurse.number, ParseOutfitName("AE PinkyNurse Glove B").number) <
           NumberMatch(nurse.number, ParseOutfitName("AE PinkyNurse Glove A").number));
    assert(NumberMatch(nurse.number, ParseOutfitName("AE PinkyNurse ID Card").number) <
           NumberMatch(nurse.number, ParseOutfitName("AE PinkyNurse Feet A").number));
    assert(ParseOutfitName("AE PinkyNurse Feet A").part == "footwear");
    assert(ParseOutfitName("AE PinkyNurse Glove B").part == "gloves");
    assert(ParseOutfitName("AE PinkyNurse St B").part == "stockings");
    assert(ParseOutfitName("St Mary Dress").family == "st mary");
    assert(ParseOutfitName("Collection B Dress").family == "collection b");
    assert(ParseOutfitName("AE PinkyNurse Body B").family != ParseOutfitName("AE OtherNurse Body B").family);
    const std::vector<std::uint32_t> customSlots{1, 2, 4, 3};
    auto custom = CustomizeSelection(customSlots, {true,true,true,false}, 3, true);
    assert(!custom[0] && !custom[1] && custom[2] && custom[3]);
    custom = CustomizeSelection(customSlots, custom, 3, false);
    assert(!custom[0] && !custom[1] && custom[2] && !custom[3]);
    custom = CustomizeSelection(customSlots, custom, 0, true);
    assert(custom[0] && custom[2]);
    custom = CustomizeSelection(customSlots, custom, 0, false);
    custom = CustomizeSelection(customSlots, custom, 2, false);
    assert(std::none_of(custom.begin(), custom.end(), [](bool chosen) {return chosen;}));
    bool invalid = false;
    try { CustomizeSelection(customSlots, custom, 4, true); } catch (const std::runtime_error&) {invalid=true;}
    assert(invalid);
    assert(SeparateOutfitWords("WereHuntTop") == "Were Hunt Top");
    assert(SeparateOutfitWords("UBEBody") == "UBE Body");
    assert(SeparateOutfitWords("WereHunt FUR") == "Were Hunt FUR");
    assert(SeparateOutfitWords("Series2Top") == "Series2 Top");
    assert(SeparateOutfitWords("H2135 6th") == "H2135 6th");
    const auto were = ParseOutfitName("WereHuntTop");
    assert(were.family == "were hunt");
    for (const auto* text : {"WereHuntBoots", "WereHuntJacket", "WereHuntPants",
                             "WereHuntBelt", "WereHuntNeck", "WereHunt FUR"}) {
        const auto part = ParseOutfitName(text);
        assert(CommonSeriesPrefix(ParseFillName(were).series, ParseFillName(part).series) == "were hunt");
    }
    const auto were2 = ParseOutfitName("WereHunt2Top");
    const auto were3 = ParseOutfitName("WereHunt3Pants");
    assert(CommonSeriesPrefix(were2.family, were3.family).empty());
    const auto doll = ParseOutfitName("Broken Doll Body");
    for (const auto* text : {"Broken Doll Feet", "Broken Doll Hand", "Broken Doll St",
                             "Broken Doll Neck", "Broken Doll Leotard", "Broken Doll Hat"}) {
        const auto part = ParseOutfitName(text);
        assert(CommonSeriesPrefix(ParseFillName(doll).series, ParseFillName(part).series) == "broken doll");
    }
    assert(CommonSeriesPrefix("broken doll", "broken sword") == "broken");
    const auto barbarian = ParseOutfitName("Barbarian Harness");
    const auto barbarianSkirt = ParseOutfitName("Barbarian Skirt");
    assert(CommonSeriesPrefix(barbarian.family, barbarianSkirt.family) == "barbarian");
    assert(CommonSeriesPrefix("barbarian harness", "barbarian greaves") == "barbarian");
    assert(CommonSeriesPrefix("barbarian harness", "warrior skirt").empty());
    assert(!HasSeriesPrefix("barbarians", "barbarian"));
    assert(CommonSeriesPrefix("collection set2 harness", "collection set20 skirt").empty());
    assert(CommonSeriesPrefix("gunslinger 6th", "gunslinger 7th").empty());
    assert(CommonSeriesPrefix("collection set2", "collection set20").empty());
    assert(CommonSeriesPrefix("masquerade", "masquerade unknownpiece") == "masquerade");
    assert(CommonSeriesPrefix("broken doll special", "broken doll neck") == "broken doll");
    assert(HasSeriesPrefix("broken doll st", "broken doll"));
    assert(!HasSeriesPrefix("broken dolly", "broken doll"));
    assert(!HasSeriesPrefix("anything", ""));
    const auto mistTop = ParseOutfitName("Dark Mist Top - Red & Pale Plum");
    const auto mistPants = ParseOutfitName("Dark Mist Pants - Red & Pale Plum with Silver");
    const auto mistOtherPants = ParseOutfitName("Dark Mist Pants - Red & Dark Plum with Gold");
    const auto mistSkirt = ParseOutfitName("Dark Mist Skirt - Plum");
    const auto mist = ParseFillName(mistTop);
    assert(mist.series == "dark mist" && mist.color == "red pale plum");
    assert(WithoutMetalFinish(mistPants.family) == mistTop.family);
    assert(WithoutMetalFinish(mistOtherPants.family) != mistTop.family);
    assert(FillMatch(mist, ParseFillName(mistPants), mist.color) == 0);
    assert(FillMatch(mist, ParseFillName(mistOtherPants), mist.color) < 0);
    assert(FillMatch(mist, ParseFillName(mistOtherPants), mist.color,true)==
           FillMatch(mist, ParseFillName(mistPants), mist.color,true));
    assert(FillMatch(mist, ParseFillName(mistSkirt), mist.color,true)>=0);
    const auto unrelatedBlue=ParseOutfitName("Other Collection Pants Blue");
    assert(FillMatch(mist,ParseFillName(unrelatedBlue),mist.color,true)<0);
    const auto numberedSeries=ParseOutfitName("Collection Series2 Body Red");
    const auto otherSeries=ParseOutfitName("Collection Series20 Boots Blue");
    assert(FillMatch(ParseFillName(numberedSeries),ParseFillName(otherSeries),"red",true)<0);
    const auto relatedTail=ParseOutfitName("Dark Mist Tail Blue");
    assert(FillMatch(mist,ParseFillName(relatedTail),mist.color,true)>=0);
    // Authored outfit replacements preserve model/part identity and exact slots.
    assert(ColorVariantStem("Dark Mist Boots Red 01")==ColorVariantStem("Dark Mist Boots [Blue] 01"));
    assert(ColorVariantStem("Dark Mist Boots Red 01")!=ColorVariantStem("Dark Mist Heels Blue 01"));
    assert(ColorVariantStem("Dark Mist Boots Red 01")==ColorVariantStem("Dark Mist Boots Blue 02"));
    assert(ColorVariantStem("Dark Mist Boots Red")!=ColorVariantStem("Dark Mist Boots Blue Damaged"));
    assert(ColorVariantStem("Dark Mist Boots Red with Silver")==ColorVariantStem("Dark Mist Boots Blue with Gold"));
    assert(ColorVariantStem("Dark Mist Boots Red Normal")!=ColorVariantStem("Dark Mist Boots Blue Loose"));
    assert(ColorVariantStem("Dark Mist Pants Red & Pale Plum with Silver")==
           ColorVariantStem("Dark Mist Pants [Blue] with Silver"));
    assert(ColorVariantStem("Red Armor").empty());
    assert(ColorVariantStem("Dark Mist Boots Crimson")!=ColorVariantStem("Dark Mist Boots Blue"));
    struct MockItem {std::string name;};
    struct MockPart {MockItem item;std::uint32_t slots;bool torso{};};
    const MockPart colorBody{{"Dark Mist Top Red"},4,true};
    const MockPart redBoots{{"Dark Mist Boots Red 01"},128};
    const MockPart blueBoots{{"Dark Mist Boots Blue 01"},128};
    const MockPart wrongSlots{{"Dark Mist Boots Blue 01"},256};
    const MockPart otherBoots{{"Other Collection Boots Blue 01"},128};
    const MockPart tornBoots{{"Dark Mist Boots Blue 01 Damaged"},128};
    const MockPart otherNumber{{"Dark Mist Boots Blue 02"},128};
    const MockPart redGloves{{"Dark Mist Gloves Red"},8};
    const MockPart blueGloves{{"Dark Mist Gloves Blue"},8};
    const std::vector<const MockPart*> authored{&colorBody,&redBoots,&redGloves};
    const std::vector<const MockPart*> colorPool{&colorBody,&redBoots,&blueBoots,&wrongSlots,
        &otherBoots,&tornBoots,&otherNumber,&redGloves,&blueGloves,&blueBoots};
    std::mt19937 offRng(42),untouchedRng(42);
    auto offParts=authored;
    MixColorVariantParts(offParts,colorPool,offRng,false);
    assert(offParts==authored && offRng()==untouchedRng());
    bool sawMixed=false,sawBlueBoots=false,sawRedBoots=false;
    for(unsigned seed=0;seed<128;++seed) {
        std::mt19937 rng(seed);auto mixed=authored;
        MixColorVariantParts(mixed,colorPool,rng,true);
        assert(mixed[0]==&colorBody);
        assert(mixed[1]==&redBoots || mixed[1]==&blueBoots || mixed[1]==&otherNumber);
        assert(mixed[2]==&redGloves || mixed[2]==&blueGloves);
        assert(mixed[1]->slots==128 && mixed[2]->slots==8);
        sawBlueBoots|=mixed[1]==&blueBoots;sawRedBoots|=mixed[1]==&redBoots;
        sawMixed|=(mixed[1]==&redBoots)!=(mixed[2]==&redGloves);
    }
    assert(sawMixed && sawBlueBoots && sawRedBoots);
    assert(authored[1]==&redBoots && authored[2]==&redGloves);
    assert(FillMatch(mist, ParseFillName(mistSkirt), mist.color) < 0);
    const auto stripeName = ParseOutfitName("H2135's P.Series2 Top Black Stripe");
    const auto blackPants = ParseOutfitName("H2135's P.Series2 Pants [Black]");
    const auto damagedPants = ParseOutfitName("H2135's P.Series2 Pants [Black] Damaged");
    const auto bluePants = ParseOutfitName("H2135's P.Series2 Pants [Blue]");
    const auto blackSkirt = ParseOutfitName("H2135's P.Series2 Skirt [Black]");
    const auto plainPants = ParseOutfitName("H2135's P.Series2 Pants");
    const auto stripe = ParseFillName(stripeName);
    assert(stripe.color == "black");
    assert(FillMatch(stripe, ParseFillName(blackPants), stripe.color) == 0);
    assert(FillMatch(stripe, ParseFillName(damagedPants), stripe.color) == 0);
    assert(FillMatch(stripe, ParseFillName(plainPants), stripe.color) > 0);
    assert(FillMatch(stripe, ParseFillName(bluePants), stripe.color) < 0);
    assert(FillRole(blackPants.part) == FillRole(blackSkirt.part));
    for (const auto* name : {"Gunslinger 6th Main", "Gunslinger 6th Boots", "Gunslinger 6th Coat"})
        assert(ParseOutfitName(name).family == "gunslinger 6th");
    assert(ParseOutfitName("Main Street Boots").family == "main street");
    assert(ParseOutfitName("Gunslinger 7th Coat").family != ParseOutfitName("Gunslinger 6th Main").family);
    for (const auto* name : {"Masquerade Jacket", "Masquerade Pants", "Masquerade Shoes",
                             "Masquerade Mask", "Masquerade Collar"})
        assert(ParseOutfitName(name).family == "masquerade");

    for (const auto* name : {"Pure White Upper", "Pure White Upper (Bra)", "Pure White Necktie",
                             "Pure White Choker", "Pure White Necklace", "Pure White Calf",
                             "Pure White Thigh", "Pure White High Heels 2", "Pure White Underwear 3"})
        assert(ParseOutfitName(name).family == "pure white");

    assert(ParseOutfitName("Pure White Underwear 1").part == ParseOutfitName("Pure White Underwear 3").part);
    assert(ParseOutfitName("Pure White Heels").part == ParseOutfitName("Pure White High Heels 2").part);
    assert(ParseOutfitName("Pure White Jacket 2").family == ParseOutfitName("Pure White Jacket 1").family);
    assert(ParseOutfitName("Pure White Jacket 2").number != ParseOutfitName("Pure White Jacket 1").number);
    const auto bunny = ParseOutfitName("VRC Succubus Bunny Body 01");
    assert(bunny.family == "vrc succubus bunny" && bunny.number == "1");
    for (const auto* name : {"VRC Succubus Bunny Ear 01", "VRC Succubus Bunny Feet 01",
                            "VRC Succubus Bunny Neck 01", "VRC Succubus Bunny St 01", "VRC Succubus Bunny Tail 01"}) {
        const auto piece = ParseOutfitName(name);
        assert(CommonSeriesPrefix(bunny.family, piece.family) == bunny.family);
        assert(NumberMatch(bunny.number, piece.number) == 0);
        auto alternatives = std::vector{ParseOutfitName("VRC Succubus Bunny Neck 03"),
            ParseOutfitName("VRC Succubus Bunny Neck"), piece};
        std::stable_sort(alternatives.begin(), alternatives.end(), [&](const auto& a, const auto& b) {
            return NumberMatch(bunny.number, a.number) < NumberMatch(bunny.number, b.number);
        });
        assert(alternatives.front().number == "1");
    }
    assert(NumberMatch("1", "1") < NumberMatch("1", ""));
    assert(NumberMatch("1", "") < NumberMatch("1", "2"));
    assert(ParseOutfitName("Gunslinger 6th Main").number.empty());
    assert(ParseOutfitName("Collection Set 2").family == "collection set 2");
    assert(ParseOutfitName("Collection Series 20").number.empty());
    assert(ParseOutfitName("Gunslinger 6").family == "gunslinger 6");
    assert(ParseOutfitName("Pure Black Stockings").family != ParseOutfitName("Pure White Upper").family);
    assert(ParseOutfitName("Masquerade 2 Jacket").family != ParseOutfitName("Masquerade 3 Pants").family);
    using Gallery::RandomTryOn::MatchVariant;
    using Gallery::RandomTryOn::VariantMatch;
    const auto loose = ParseOutfitName("Osmanthus Wine Dress Loose");
    const auto boots = ParseOutfitName("Osmanthus Wine Boots Normal");
    const auto panty = ParseOutfitName("Osmanthus Wine Panty Normal");
    const auto arm = ParseOutfitName("Osmanthus Wine Arm Acc");
    const auto head = ParseOutfitName("Osmanthus Wine Head Acc");
    for (const auto* part : {&loose, &boots, &panty, &arm, &head})
        assert(part->family == "osmanthus wine");
    assert(loose.variant == "loose");
    assert(panty.part == "underwear");
    assert(arm.part != head.part);
    assert(MatchVariant(loose.variant, boots.variant) == VariantMatch::Normal);
    assert(MatchVariant(loose.variant, panty.variant) == VariantMatch::Normal);
    assert(MatchVariant(loose.variant, arm.variant) == VariantMatch::Shared);
    assert(MatchVariant("loose", "loose") < MatchVariant("loose", "normal"));
    for (const auto* name : {"Osmanthus Wine Panty Slutty", "Osmanthus Wine Panty Lewd"}) {
        const auto variant = ParseOutfitName(name);
        assert(variant.family == loose.family);
        assert(MatchVariant(loose.variant, variant.variant) == VariantMatch::Incompatible);
    }
    assert(ParseOutfitName("Osmanthus Blue Dress Loose").family != loose.family);
    assert(Gallery::RandomTryOn::LowerAscii("Obi's Masquerade UBE patch.esp").find("ube") != std::string::npos);
}
