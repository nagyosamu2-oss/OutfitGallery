#pragma once
#include <string_view>
namespace Gallery {
// Fold English letters without locale-dependent changes to UTF-8 bytes.
inline bool ContainsAsciiCaseInsensitive(std::string_view text,std::string_view query) {
    if(query.size()>text.size())return false;
    const auto fold=[](unsigned char c){return c>='A' && c<='Z'?static_cast<unsigned char>(c+('a'-'A')):c;};
    for(std::size_t start=0;start<=text.size()-query.size();++start) {
        std::size_t n=0;
        for(;n<query.size() && fold(text[start+n])==fold(query[n]);++n){}
        if(n==query.size())return true;
    }
    return false;
}
}
