#include "PoseRandom.h"
#include <cassert>
int main(){
 using namespace Gallery::PosePresets;
 auto parse=[](const char* line,const char* source){return *ParseBasic(line,"poses",source);};
 const auto a=parse("b poseA a.hkx","poses/FNIS_A_List.txt"),b=parse("b poseB b.hkx","poses/FNIS_A_List.txt"),c=parse("b poseC c.hkx","poses/FNIS_B_List.txt");
 auto pools=BuildRandomPools(std::vector<Entry>{a,b,c,a},[](const Entry&){return true;});
 assert(pools.size()==2 && pools.at(a.source).size()==2 && pools.at(c.source).size()==1);
 std::mt19937_64 engine{12345};std::optional<Entry> previous;
 for(int i=0;i<100;++i){auto next=PickRandom(pools,a.source,previous,engine);assert(next.source==a.source);assert(!previous || !SamePose(next,*previous));previous=next;}
 assert(SamePose(PickRandom(pools,c.source,c,engine),c));
 try{PickRandom(pools,"unknown",{},engine);assert(false);}catch(const std::exception&){}
 auto missing=BuildRandomPools(std::vector<Entry>{a,b,c},[&](const Entry& e){return e.path!=b.path;});assert(missing.at(a.source).size()==1);
 auto conflict=a;conflict.path="poses/other.hkx";auto blocked=BuildRandomPools(std::vector<Entry>{a,conflict,b},[](const Entry&){return true;});assert(blocked.at(a.source).size()==1 && blocked.at(a.source)[0]==b);
 conflict=a;conflict.source=c.source;blocked=BuildRandomPools(std::vector<Entry>{a,conflict,b},[](const Entry&){return true;});assert(blocked.size()==1 && blocked.at(a.source).size()==1);
 conflict=a;conflict.event="otherEvent";blocked=BuildRandomPools(std::vector<Entry>{a,conflict,b},[](const Entry&){return true;});assert(blocked.at(a.source).size()==1);
 assert(!ParseBasic("o prop prop.hkx object", "poses",a.source));
 auto original=std::vector<Entry>{a,b,c};auto copy=original;BuildRandomPools(original,[](const Entry&){return false;});assert(original==copy);
 // Empty selection includes every source, uniformly over individual entries.
 auto all=BrowseRows(pools,"");assert(all.size()==3 && SamePose(*all[0],a) && SamePose(*all[1],b) && SamePose(*all[2],c));
 std::set<std::string> seen;previous.reset();
 for(int i=0;i<100;++i){auto next=PickRandom(pools,"",previous,engine);assert(!previous || !SamePose(next,*previous));seen.insert(next.source);previous=next;}
 assert(seen.size()==2);
 // Mod-local and all-source sequential traversal, wrap and absent cursor.
 assert(SamePose(PickSequential(pools,a.source,{},1),a));
 assert(SamePose(PickSequential(pools,a.source,{},-1),b));
 assert(SamePose(PickSequential(pools,a.source,a,1),b));
 assert(SamePose(PickSequential(pools,a.source,b,1),a));
 assert(SamePose(PickSequential(pools,a.source,a,-1),b));
 assert(SamePose(PickSequential(pools,a.source,c,1),a));
 assert(SamePose(PickSequential(pools,"",b,1),c));
 assert(SamePose(PickSequential(pools,"",c,1),a));
 assert(SamePose(PickSequential(pools,"",a,-1),c));
 assert(SamePose(PickSequential(pools,c.source,c,-1),c));
 try{PickSequential({},"",{},1);assert(false);}catch(const std::exception&){}
 try{PickSequential(pools,"unknown",{},1);assert(false);}catch(const std::exception&){}
 try{PickSequential(pools,"",{},0);assert(false);}catch(const std::exception&){}
}
