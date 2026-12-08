#include "Presets.h"
#include "ExternalTranslation.h"
#include "TranslationKeys.h"
#include <fstream>
#include <iostream>
#include <regex>
namespace SKSE::log {
template<class... Args> void info(const char*,Args&&...) {}
template<class... Args> void warn(const char*,Args&&...) {}
}
namespace Gallery {
#include "Localization.inc"
}
void Check(bool value,const std::string& message){if(!value)throw std::runtime_error(message);}
int main(int argc,char** argv) {try {
    using namespace Gallery;
    Check(argc==2,"Expected source root");const std::filesystem::path root=argv[1];
    std::ifstream input(root/"translations/Translation.template.json");
    const std::string bytes((std::istreambuf_iterator<char>(input)),{});
    const auto full=Translation::Parse(bytes,Translation::Keys());
    Check(full.rejected==0 && full.strings.size()==Translation::Keys().size(),"Template and DLL key registry differ");
    nlohmann::json translated{{"schema",1},{"strings",nlohmann::json::object()}};
    for(const auto& key:Translation::Keys())translated["strings"][key]="译："+key;
    externalTranslation=Translation::Parse(translated.dump(),Translation::Keys());
    Check(externalTranslation.rejected==0,"Synthetic external pack was rejected");
    const auto spaces=[](const std::string& text,std::size_t& pos){while(pos<text.size() && std::isspace(static_cast<unsigned char>(text[pos])))++pos;};
    const auto literal=[&](const std::string& text,std::size_t& pos,std::string& value){
        spaces(text,pos);if(pos>=text.size() || text[pos]!='"')return false;
        const auto start=pos++;
        while(pos<text.size()) {
            if(text[pos]=='\\'){pos+=2;continue;}
            if(text[pos++]=='"'){value=nlohmann::json::parse(text.substr(start,pos-start)).get<std::string>();return true;}
        }
        throw std::runtime_error("Unterminated UI string literal");
    };
    unsigned checked=0,errors=0;
    for(const auto& entry:std::filesystem::directory_iterator(root/"src")) {
        const auto ext=entry.path().extension();if(ext!=".inc" && ext!=".cpp" && ext!=".h")continue;
        std::ifstream codeFile(entry.path());const std::string code((std::istreambuf_iterator<char>(codeFile)),{});
        std::size_t cursor=0;
        while((cursor=code.find("EquipmentText",cursor))!=std::string::npos) {
            cursor+=13;std::size_t pos=cursor;spaces(code,pos);if(pos>=code.size() || code[pos++]!='(')continue;
            std::string jp,en;if(!literal(code,pos,jp))continue;
            spaces(code,pos);if(pos>=code.size() || code[pos++]!=',')continue;
            if(!literal(code,pos,en))continue;
            cursor=pos;
            const auto split=en.find("##");const auto key=en.substr(0,split);
            Check(Translation::Keys().contains(key),"Unregistered EquipmentText key: "+key+" in "+entry.path().filename().string());
            Check(full.strings.contains(key),"Missing template entry: "+key);
            language=0;Check(EquipmentText(jp.c_str(),en.c_str())==en,"English changed: "+key);
            language=1;Check(EquipmentText(jp.c_str(),en.c_str())==jp,"Built-in Japanese changed: "+key);
            language=2;Check(EquipmentText(jp.c_str(),en.c_str())=="译："+en,"External label/hidden suffix did not translate correctly: "+en);
            ++checked;
        }
    }
    for(const auto& entry:std::filesystem::directory_iterator(root/"src")) {
        const auto name=entry.path().filename().string();
        if(!name.starts_with("ClothingEdit") && name!="TryOnCustomization.inc")continue;
        std::ifstream file(entry.path());const std::string code((std::istreambuf_iterator<char>(file)),{});
        const std::string token="std::runtime_error";std::size_t cursor=0;
        while((cursor=code.find(token,cursor))!=std::string::npos) {
            cursor+=token.size();auto pos=cursor;spaces(code,pos);if(pos>=code.size() || code[pos++]!='(')continue;
            std::string en;if(!literal(code,pos,en))continue;spaces(code,pos);
            if(pos>=code.size() || code[pos]!=')')continue;
            cursor=pos+1;Check(Translation::Keys().contains(en),"Unregistered editor error: "+en);
            language=2;Check(StatusText(en)=="译："+en,"Editor error did not use external translation: "+en);++errors;
        }
    }
    Check(errors>10,"Editor error surface was not scanned");
    Check(checked>100,"Source scan unexpectedly missed equipment UI calls");
    language=2;Check(std::string(EquipmentText("未登録###test","Unknown editor label###test"))=="Unknown editor label###test","Unknown translation fallback or ID changed");
    std::cout<<"Equipment UI external translation coverage passed: "<<checked<<" call sites; "<<errors<<" editor errors; "<<full.strings.size()<<" keys\n";
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
