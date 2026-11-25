#include "GalleryOrganize.h"
#include <iostream>
#include <stdexcept>
using namespace Gallery::Organize;
void Check(bool ok){if(!ok)throw std::runtime_error("Organizer test failed");}
int main(){try {
    {
        using namespace Gallery;
        Library original;original.categories={{"a","A"},{"acc","Accessories",true},{"b","B"},{"w1","Sword",false,true},{"w2","Bow",false,true}};
        original.order={"photo","hidden"};original.labels["photo"].categories={"a","b"};original.labels["photo"].weaponPhoto="weapon";
        auto draft=original;
        Check(SaveCategory(draft,{"w3","Staff",false,true},true));
        Check(SaveCategory(draft,{"b","Renamed"},false));
        Check(!SaveCategory(draft,{"b","Changed type",true},false));
        Check(!SaveCategory(draft,{"#weapons","Rename builtin",false,true},false));
        Check(!SaveCategory(draft,{"invalid",""},true));
        Check(!SaveCategory(draft,{"bad","Both",true,true},true));
        Check(!SaveCategory(draft,{"b","Duplicate"},true));
        Check(MoveCategory(draft,"b","a",false));
        Check(draft.categories[0].id=="b" && draft.categories[1].id=="acc" && draft.categories[2].id=="a");
        Check(MoveCategory(draft,"w3","w1",false));
        Check(draft.categories[3].id=="w3" && draft.categories[4].id=="w1" && draft.categories[5].id=="w2");
        Check(MoveCategory(draft,"w3","w2",true));
        Check(draft.categories[3].id=="w1" && draft.categories[4].id=="w2" && draft.categories[5].id=="w3");
        Check(!MoveCategory(draft,"w1","b",false) && !MoveCategory(draft,"a","#head",true));
        Check(!MoveCategory(draft,"a","a",false));
        Check(RemoveCategory(draft,"b"));
        Check(draft.labels["photo"].categories==std::vector<std::string>{"a"});
        Check(draft.labels["photo"].weaponPhoto==std::optional<std::string>{"weapon"});
        Check(draft.order==original.order && !draft.labels["photo"].deleted);
        Check(original.categories[0].id=="a" && original.labels["photo"].categories.size()==2); // Cancel leaves original intact
        Check(!RemoveCategory(draft,"#weapons"));
        Library full;for(int n=0;n<64;++n)full.categories.push_back({"tab"+std::to_string(n),"Tab"});
        Check(!SaveCategory(full,{"extra","Extra"},true));
    }
    {
        using namespace Gallery;
        Library draft;draft.order={"plain","hidden","linked","variation","plain2"};
        Preset a;a.photo="plain";
        Preset b;b.photo="linked";b.weaponPhoto="sword";
        Preset c;c.photo="variation";
        Preset d;d.photo="plain2";d.weaponPhoto="old";
        draft.labels[d.photo].weaponPhoto=""; // explicit unlink overrides old embedded link
        draft.variations={{"linked","variation"}};
        const auto unchanged=draft.order;
        Check(RegisteredWeaponsFirst(draft,{a,b,c,d}));
        Check(draft.order==std::vector<std::string>({"linked","hidden","variation","plain","plain2"}));
        Check(unchanged==std::vector<std::string>({"plain","hidden","linked","variation","plain2"}));
        Check(draft.variations==std::vector<std::vector<std::string>>({{"linked","variation"}}));
        Check(!RegisteredWeaponsFirst(draft,{b,c,a,d})); // idempotent with existing order
        Check(draft.labels[d.photo].weaponPhoto==std::optional<std::string>{""});
    }
    const std::vector<std::string> original{"a","hidden1","b","c","hidden2","d","e"};
    const std::vector<std::string> view{"a","b","c","d","e"};
    Check(TrashTargets(view,{"b","d"},"b")==std::vector<std::string>({"b","d"}));
    Check(TrashTargets(view,{"b","d"},"c")==std::vector<std::string>({"c"}));
    Check(TrashTargets(view,{"b","hidden1"})==std::vector<std::string>({"b"}));
    Check(TrashTargets(view,{},"b")==std::vector<std::string>({"b"}));
    Check(TrashTargets(view,{}).empty());
    Check(TrashTargets(view,{"b"},"missing").empty());
    auto order=original;
    Check(Move(order,view,{"b","d"},{},false));
    Check(order==std::vector<std::string>({"b","hidden1","d","a","hidden2","c","e"}));
    order=original;Check(Move(order,view,{"b","d"},{},true));
    Check(order==std::vector<std::string>({"a","hidden1","c","e","hidden2","b","d"}));
    order=original;Check(Move(order,view,{"b","d"},"c",true));
    Check(order==std::vector<std::string>({"a","hidden1","c","b","hidden2","d","e"}));
    order=original;Check(Move(order,view,{"a","e"},"c",false));
    Check(order==std::vector<std::string>({"b","hidden1","a","e","hidden2","c","d"}));
    const auto before=order;Check(!Move(order,view,{"a"},"a"));Check(order==before);
    Check(!Move(order,view,{"a"},"missing"));Check(order==before);
    Check(!Move(order,{"a","a"},{"a"}));Check(order==before);
    Check(!Move(order,{"a","not-present"},{"a"}));Check(order==before);
    Check(!Move(order,view,{}));Check(order==before);
    order=original;Check(!Move(order,view,{"a","b","c","d","e"}));Check(order==original);
    Check(!Move(order,view,{"hidden1"}));Check(order==original);
    // Current order is authoritative, not selection click order or display sorting.
    Check(Move(order,{"e","d","c","b","a"},{"d","b"},{},true));
    Check(order[5]=="b" && order[6]=="d");
    std::set<std::string> selected;SelectRange(selected,view,"d","b");Check(selected==std::set<std::string>({"b","c","d"}));
    SelectRange(selected,view,"gone","e");Check(selected.contains("e"));
    // A draft is independent of the committed order: cancellation leaves it untouched.
    const auto committed=original;auto draft=committed;Move(draft,view,{"e"});Check(committed==original && draft!=committed);
    // Large multi-selection preserves every hidden slot and the full permutation.
    std::vector<std::string> large,subset;std::set<std::string> chosen;
    for(int i=0;i<10000;++i){auto id=std::to_string(i);large.push_back(id);if(i%2==0)subset.push_back(id);if(i%6==0)chosen.insert(id);}
    auto largeBefore=large;Check(Move(large,subset,chosen,{},true));
    for(int i=1;i<10000;i+=2)Check(large[i]==largeBefore[i]);
    Check(std::set<std::string>(large.begin(),large.end())==std::set<std::string>(largeBefore.begin(),largeBefore.end()));
    // Fixed grid destination remains the same index regardless of source side.
    const std::vector<std::string> grid{"0","1","2","3","4","5","6","7"};
    auto fixed=grid;Check(Move(fixed,grid,{"0","1"},"4",false,true));
    Check(fixed==std::vector<std::string>({"2","3","4","5","0","1","6","7"}));
    fixed=grid;Check(Move(fixed,grid,{"6","7"},"2",false,true));
    Check(fixed[2]=="6" && fixed[3]=="7");
    fixed=grid;Check(Move(fixed,grid,{"0","7"},"4",false,true));
    Check(fixed[4]=="0" && fixed[5]=="7");
    fixed=grid;Check(Move(fixed,grid,{"0","1"},"7",false,true));
    Check(fixed[6]=="0" && fixed[7]=="1"); // End clamps to fit the entire group.
    fixed=original;Check(Move(fixed,view,{"a","b"},"c",false,true));
    Check(fixed[3]=="a" && fixed[5]=="b" && fixed[1]=="hidden1" && fixed[4]=="hidden2");
    for(const auto chosen: {std::set<std::string>{"0","1"},std::set<std::string>{"6","7"},std::set<std::string>{"0","7"}}) {
        for(const auto& target:grid)if(!chosen.contains(target)) {
            auto result=grid;Move(result,grid,chosen,target,false);
            auto first=std::find(result.begin(),result.end(),target);
            for(const auto& id:chosen)Check(std::find(result.begin(),result.end(),id)<first);
            std::vector<std::string> beforeRemaining,afterRemaining;
            for(const auto& id:grid)if(!chosen.contains(id))beforeRemaining.push_back(id);
            for(const auto& id:result)if(!chosen.contains(id))afterRemaining.push_back(id);
            Check(beforeRemaining==afterRemaining);
        }
    }
    std::cout<<"Organizer subset, batch order, invalid target, range and draft checks passed\n";
    return 0;
}catch(const std::exception& e){std::cerr<<e.what();return 1;}}
