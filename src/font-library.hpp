#pragma once
#include "native-font.hpp"
#include <fstream>
#include <stdexcept>

namespace kt {
namespace fs=std::filesystem;
inline std::string utf8(fs::path const& path) {
    auto s=path.u8string();
    return {reinterpret_cast<char const*>(s.data()),s.size()};
}
inline bool fontName(std::string_view name) {
    if (name.size()<5 || name.size()>255 || name.front()=='.' ||
        name.find_first_of("/\\:\r\n\0",0,6)!=std::string_view::npos) return false;
    std::string ext(name.substr(name.size()-4));
    for(auto& c:ext) if(c>='A' && c<='Z') c+='a'-'A';
    return ext==".ttf" || ext==".otf";
}
inline bool regularFont(fs::path const& path) {
    std::error_code ec;
    return fs::is_regular_file(fs::symlink_status(path,ec)) && fs::file_size(path,ec)<=64*1024*1024;
}
inline Choice resolve(std::string_view key,std::string_view custom,fs::path const& dir) {
    if (key.starts_with("system:")) return select("Custom",key.substr(7));
    if (key.starts_with("file:") && fontName(key.substr(5))) {
        try {
            auto path=dir/fs::path(std::u8string_view(reinterpret_cast<char8_t const*>(key.data()+5),key.size()-5));
            std::error_code ec;
            if (fs::is_directory(fs::symlink_status(dir,ec)) && regularFont(path))
                return {"",false,path};
        } catch (std::exception const&) {}
    }
    return select(key,custom);
}
inline std::string displayName(std::string_view key) {
    if (key.starts_with("file:")) key.remove_prefix(5);
    if (key.starts_with("system:")) key.remove_prefix(7);
    return std::string(key);
}
inline std::vector<std::string> imported(fs::path const& dir) {
    std::vector<std::string> result;
    std::error_code ec;
    if (!fs::is_directory(fs::symlink_status(dir,ec))) return result;
    for(fs::directory_iterator i(dir,ec),end;i!=end && !ec;i.increment(ec)) {
        auto name=utf8(i->path().filename());
        if (fontName(name) && regularFont(i->path())) result.push_back("file:"+name);
    }
    std::sort(result.begin(),result.end());
    return result;
}
inline bool sameFile(fs::path const& a,fs::path const& b) {
    if (fs::file_size(a)!=fs::file_size(b)) return false;
    std::ifstream x(a,std::ios::binary),y(b,std::ios::binary);
    std::array<char,16384> left,right;
    while (x && y) {
        x.read(left.data(),left.size());
        y.read(right.data(),right.size());
        if (x.gcount()!=y.gcount() || !std::equal(left.begin(),left.begin()+x.gcount(),right.begin())) return false;
    }
    return x.eof() && y.eof();
}
inline void copyNew(fs::path const& source,fs::path const& dest) {
#ifdef _WIN32
    if (!CopyFileW(source.c_str(),dest.c_str(),TRUE))
        throw fs::filesystem_error("Copy font",source,dest,std::error_code(GetLastError(),std::system_category()));
#else
    fs::copy_file(source,dest,fs::copy_options::none);
#endif
}
// Keep selections relative to the active profile. Never replace an earlier import.
inline std::string importFile(fs::path const& source,fs::path const& dir) {
    if (!fontName(utf8(source.filename())) || !regularFont(source))
        throw std::runtime_error("Choose a TTF or OTF file up to 64 MB.");
    std::ifstream input(source,std::ios::binary);
    std::array<unsigned char,4> tag{};
    input.read(reinterpret_cast<char*>(tag.data()),4);
    if (!input || (tag!=decltype(tag){0,1,0,0} && tag!=decltype(tag){'O','T','T','O'} &&
                   tag!=decltype(tag){'t','r','u','e'}))
        throw std::runtime_error("This file is not a supported TTF or OTF font.");
    if (!supportsKorean({"",false,source}))
        throw std::runtime_error("Cannot load this font. Choose a font with Korean characters.");
    fs::create_directories(dir);
    if (!fs::is_directory(fs::symlink_status(dir))) throw std::runtime_error("Invalid fonts folder.");
    for(int i=1;i<=999;++i) {
        auto name=source.filename();
        if (i>1) {
            name=source.stem();
            name+=" ("+std::to_string(i)+")";
            name+=source.extension();
        }
        auto dest=dir/name;
        if (!fontName(utf8(name))) break;
        if (!fs::exists(fs::symlink_status(dest))) {
            copyNew(source,dest);
        } else if (!regularFont(dest) || !sameFile(source,dest)) continue;
        return "file:"+utf8(name);
    }
    throw std::runtime_error("Please rename the font file and try again.");
}
}
