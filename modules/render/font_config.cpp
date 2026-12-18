#include "font_config.h"
#if defined(_WIN32)
#include <windows.h>
#else
#include <cstdlib>
#endif
#include <charconv>
#include <cmath>
#include <fstream>
#include <string>
#include <string_view>
#include <utility>

namespace urwcn::render {
namespace {
std::string_view trim(std::string_view value) {
    constexpr auto space=" \t\r";
    const auto begin=value.find_first_not_of(space);
    if(begin==value.npos) return {};
    return value.substr(begin,value.find_last_not_of(space)-begin+1);
}
template<class T> bool number(std::string_view value,T& result) {
    if(value.empty()) return false;
    const auto end=value.data()+value.size();
    const auto parsed=std::from_chars(value.data(),end,result);
    return parsed.ec==std::errc{} && parsed.ptr==end && result>=0;
}
}

Status FontConfig::load(const HostApi& host) {
    namespace fs=std::filesystem;
    const fs::path package(host.package_path);
    const auto root=package.parent_path();
    const auto ini=root/"urwcn_config.ini";
    // Only the template is part of release.json. User settings survive updates.
    std::error_code error;
    fs::copy_file(package/"urwcn_config.default.ini",ini,fs::copy_options::skip_existing,error);
    if(error) return Status::failed;
    std::ifstream stream(ini,std::ios::binary);
    if(!stream) return Status::unavailable;

    FontConfig next;
    std::string line;
    bool explicit_face=false;
    for(unsigned row=1;std::getline(stream,line);++row) {
        std::string_view text=line;
        if(row==1 && text.starts_with("\xef\xbb\xbf")) text.remove_prefix(3);
        text=trim(text);
        if(text.empty() || text.front()=='#' || text.front()==';') continue;
        const auto split=text.find('=');
        if(split==text.npos) return Status::invalid;
        const auto key=trim(text.substr(0,split));
        const auto value=trim(text.substr(split+1));
        bool valid=true;
        if(key=="font") {
            next.file=value.empty() ? fs::path{} : root/fs::path(std::u8string(value.begin(),value.end()));
        } else if(key=="font_index") {
            explicit_face=!value.empty();
            if(explicit_face) valid=number(value,next.face);
            else next.face=0;
        } else if(key=="font_pixels") valid=number(value,next.pixels);
        else if(key=="font_scale") valid=number(value,next.scale) && std::isfinite(next.scale) && next.scale>0;
        else if(key=="min_font_pixels") valid=number(value,next.min_pixels);
        if(!valid) {
            host.log((L"Invalid font setting in urwcn_config.ini at line "+std::to_wstring(row)).c_str());
            return Status::invalid;
        }
    }
    if(!stream.eof()) return Status::failed;
    if(next.file.empty()) {
#if defined(_WIN32)
        wchar_t directory[MAX_PATH];
        if(!GetWindowsDirectoryW(directory,MAX_PATH)) return Status::failed;
        const bool wine=GetProcAddress(GetModuleHandleW(L"ntdll.dll"),"wine_get_version")!=nullptr;
        next.file=fs::path(directory)/"Fonts"/(wine ? "msyhbd.ttf" : "msyhbd.ttc");
#else
        next.file=std::getenv("URWCN_FONT");
        if(!explicit_face) next.face=22; // Bundled Source Han Sans SC Heavy.
#endif
    }
    *this=std::move(next);
    return Status::ok;
}
}
