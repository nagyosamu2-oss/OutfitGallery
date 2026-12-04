#pragma once
#include <algorithm>
#include <string>
#include <string_view>
namespace Gallery {
inline std::size_t NameCharacterEnd(std::string_view text,std::size_t start) {
    auto next=start+1;
    while(next<text.size() && (static_cast<unsigned char>(text[next])&0xC0)==0x80)++next;
    return next;
}
// Measure is supplied by the current UI font. Never cut a UTF-8 code point.
template<class Measure> std::string FitPresetName(std::string_view text,float width,int lines,Measure measure) {
    if(text.empty() || width<=0 || lines<=0)return {};
    std::string result;std::size_t pos{};
    for(int line=0;line<lines && pos<text.size();++line) {
        auto end=pos;
        while(end<text.size() && text[end]!='\n') {
            const auto next=NameCharacterEnd(text,end);
            if(measure(std::string(text.substr(pos,next-pos)))>width)break;
            end=next;
        }
        const bool more=end<text.size();
        if(line==lines-1 && more) {
            while(end>pos && measure(std::string(text.substr(pos,end-pos))+"...")>width) {
                auto last=end-1;while(last>pos && (static_cast<unsigned char>(text[last])&0xC0)==0x80)--last;end=last;
            }
            if(measure(std::string("..."))<=width)result+=std::string(text.substr(pos,end-pos))+"...";
            break;
        }
        if(end==pos && end<text.size() && text[end]!='\n') {
            // A single glyph wider than the cell cannot fit; consume it safely.
            end=NameCharacterEnd(text,pos);
        }
        auto next=end;
        if(end<text.size() && text[end]!='\n') {
            const auto space=text.substr(pos,end-pos).find_last_of(" \t");
            if(space!=std::string_view::npos && space>0)end=pos+space;
            next=end;
        }
        result+=text.substr(pos,end-pos);
        while(next<text.size() && (text[next]==' ' || text[next]=='\t'))++next;
        if(next<text.size() && text[next]=='\n')++next;
        pos=next;
        if(pos<text.size() && line+1<lines)result+='\n';
    }
    return result;
}
}
