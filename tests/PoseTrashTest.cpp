#include "PoseTrash.h"
#include <cassert>
int main(){
 using namespace Gallery::PosePresets;
 Entry a{"A","A","poses/a.hkx","poses/FNIS_list.txt","portrait-1.png"},b{"B","B","poses/b.hkx","poses/FNIS_list.txt","portrait-2.png"},c{"C","C","poses/c.hkx","poses/FNIS_list.txt","portrait-2.png"};
 const std::vector<Entry> saved{a,b,c};
 auto plan=PlanDelete(saved,{b});assert((plan.saved==std::vector<Entry>{a,c}) && plan.photos.empty());
 plan=PlanDelete(saved,{b,c});assert((plan.saved==std::vector<Entry>{a}) && (plan.photos==std::vector<std::string>{"portrait-2.png"}));
 auto changed=b;changed.photo="portrait-99.png";plan=PlanDelete(saved,{changed});assert(plan.saved==saved && plan.photos.empty());
 plan=PlanDelete(saved,{});assert(plan.saved==saved && plan.photos.empty());
 plan=PlanDelete({a,a},{a});assert(plan.saved.size()==1 && plan.photos.empty());
 auto more=saved;more.push_back(changed);plan=PlanDelete(more,{b,c});assert((plan.saved==std::vector<Entry>{a,changed}));
 assert(saved.size()==3 && saved[1]==b);
}
