#include "PhotoScenePresets.h"
#include <cassert>
#include <limits>
int main(){
 using namespace Gallery;using namespace ScenePresets;
 const auto root=std::filesystem::path("scene-presets-test-output");std::filesystem::create_directories(root);
 auto lights=DefaultLights();assert(lights.slots[0].settings->strength==2.3f && lights.slots[1].settings->height==1.2f && !lights.slots[5].settings);
 PhotoBackdrop::LightSettings light;light.enabled=true;light.strength=4.75f;light.range=2.5f;light.horizontal=-.8f;light.height=2.1f;light.colour=PhotoBackdrop::LightColour::Custom;light.customTint={.1f,.3f,.9f};
 for(unsigned i=0;i<6;++i){lights.slots[i].name="Light "+std::to_string(i);lights.slots[i].settings=Codec<LightSettings>::Decode(Codec<LightSettings>::Encode(light));}
 const auto lightFile=root/"BackdropLightPresets.json",backdropFile=root/"BackdropPresets.json";
 Write(lightFile,lights);assert((Read<LightSettings,6>(lightFile)==lights));
 auto renamed=lights;renamed.slots[5].name="青の輪郭";Write(lightFile,renamed);assert((Read<LightSettings,6>(lightFile).slots[5].name=="青の輪郭"));
 auto current=PhotoBackdrop::LightSettings{};Apply(current,*renamed.slots[5].settings);assert(current.enabled && current.strength==light.strength && current.customTint==light.customTint);
 current.enabled=true;Apply(current,*renamed.slots[0].settings);assert(current.enabled);
 BackdropBank backgrounds;Settings scene;scene.enabled=true;scene.floor=false;scene.size=1.7f;scene.depth=3.5f;scene.horizontal=.9f;scene.height=-.5f;scene.colour=PhotoBackdrop::Colour::Custom;scene.customColour={.15f,.25f,.35f};scene.light=light;
 for(unsigned i=0;i<9;++i){backgrounds.slots[i].name="Scene "+std::to_string(i);backgrounds.slots[i].settings=CaptureBackdrop(scene);}
 Write(backdropFile,backgrounds);assert((Read<BackdropSettings,9>(backdropFile)==backgrounds));assert((Read<LightSettings,6>(lightFile)==renamed));
 Settings applied;applied.light.enabled=true;Apply(applied,*backgrounds.slots[8].settings);assert(applied.enabled && applied.light==light && applied.colour==scene.colour && !applied.floor && applied.customColour==scene.customColour && applied.size==scene.size && applied.depth==scene.depth && applied.height==scene.height);
 auto malformed=Encode(renamed);malformed["slots"][0]["settings"]["rgb"]={1,2,3};try{Decode<LightSettings,6>(malformed);assert(false);}catch(const std::exception&){}
 malformed=Encode(renamed);malformed["slots"][0]["settings"]["colour"]=4294967297ull;try{Decode<LightSettings,6>(malformed);assert(false);}catch(const std::exception&){}
 malformed=Encode(backgrounds);malformed["slots"].erase(8);try{Decode<BackdropSettings,9>(malformed);assert(false);}catch(const std::exception&){}
 auto invalid=renamed;invalid.slots[0].settings->strength=std::numeric_limits<float>::infinity();try{Write(lightFile,invalid);assert(false);}catch(const std::exception&){}assert((Read<LightSettings,6>(lightFile)==renamed));
 invalid=renamed;invalid.slots[0].name="\n";try{Write(lightFile,invalid);assert(false);}catch(const std::exception&){}assert((Read<LightSettings,6>(lightFile)==renamed));
 const auto invalidFile=root/"invalid.json";{std::ofstream out(invalidFile);out<<"{broken";}
 try{Read<Settings,7>(invalidFile);assert(false);}catch(const std::exception&){}std::ifstream in(invalidFile);std::string content;std::getline(in,content);assert(content=="{broken");
 // Old seven-slot backdrop-only banks keep names/settings and do not invent a light.
 Bank<Settings,7> legacy;legacy.slots[6]={"Old seven",Codec<Settings>::Decode(Codec<Settings>::Encode(scene))};
 const auto oldFile=root/"legacy.json";Write(oldFile,legacy);
 auto migrated=Read<BackdropSettings,9>(oldFile);assert(migrated.slots[6].name=="Old seven" && migrated.slots[6].settings && !migrated.slots[6].settings->light && !migrated.slots[7].settings && !migrated.slots[8].settings);
 Settings oldApplied;oldApplied.light=light;Apply(oldApplied,*migrated.slots[6].settings);assert(oldApplied.light==light && oldApplied.customColour==scene.customColour);
 std::ifstream oldInput(oldFile);nlohmann::json oldJson;oldInput>>oldJson;assert(oldJson["schema"]==1 && oldJson["slots"].size()==7);oldInput.close();
 migrated.slots[8]={"Combined",CaptureBackdrop(scene)};Write(oldFile,migrated);assert((Read<BackdropSettings,9>(oldFile)==migrated));
 Settings combined;combined.enabled=false;combined.light.enabled=false;Apply(combined,*migrated.slots[8].settings);assert(combined.enabled && combined.light.enabled && combined.light.strength==light.strength && combined.light.customTint==light.customTint);
 assert((Read<LightSettings,6>(lightFile)==renamed));
 // A legacy backdrop has no light payload. Its UI carrier must not invent one
 // from the live state and accidentally switch that unrelated light on.
 Settings lightOff;lightOff.light=light;lightOff.light.enabled=false;
 auto carrier=CaptureBackdrop(lightOff);Apply(carrier,*migrated.slots[6].settings);assert(!carrier.light);
 Apply(lightOff,carrier);assert(lightOff.enabled && !lightOff.light.enabled && lightOff.light.strength==light.strength);
 // A light-only recall changes no background settings.
 Settings onlyLight;onlyLight.size=1.8f;Apply(onlyLight.light,*renamed.slots[5].settings);assert(!onlyLight.enabled && onlyLight.light.enabled && onlyLight.size==1.8f);
}
