#include "GallerySearch.h"
#include <stdexcept>
#include <iostream>
using Gallery::ContainsAsciiCaseInsensitive;
void check(bool b){if(!b)throw std::runtime_error("Gallery name search regression");}
int main(){
    check(ContainsAsciiCaseInsensitive("DX Bikini Collection","dx BIKINI"));
    check(ContainsAsciiCaseInsensitive("My Renamed Set","RENAMED set"));
    check(ContainsAsciiCaseInsensitive("衣装セットA","セットa"));
    check(!ContainsAsciiCaseInsensitive("衣装セットA","衣裳"));
    check(!ContainsAsciiCaseInsensitive("abc","abcd"));
    check(!ContainsAsciiCaseInsensitive("Armor","weapon"));
    check(ContainsAsciiCaseInsensitive("","") && ContainsAsciiCaseInsensitive("Armor",""));
    check(ContainsAsciiCaseInsensitive("A","a"));
    std::cout<<"PASS: mixed-case, renamed and UTF-8 outfit search\n";
}
