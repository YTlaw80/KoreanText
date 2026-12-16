#pragma once

#include "font-library.hpp"

namespace kt::eclipse {
inline constexpr char modID[]="eclipse.eclipse-menu";

// Eclipse ImGui reads the first face of each file. Use only a system
// Hangul face, independently of the font selected for Geode labels.
inline bool usableSystemFont(fs::path const& path) {
    if(path.empty() || !path.is_absolute() || !regularFont(path)) return false;
    std::array<unsigned char,4> tag{};
    std::ifstream file(path,std::ios::binary);
    if(!file.read(reinterpret_cast<char*>(tag.data()),4)) return false;
    if(tag!=decltype(tag){0,1,0,0} && tag!=decltype(tag){'t','r','u','e'} &&
       tag!=decltype(tag){'t','t','c','f'}) return false;
    return supportsKorean({"",false,path});
}

inline fs::path systemFont() {
#if defined(__APPLE__)
    for(auto name:{"SD Gothic","Apple Gothic"}) {
        auto face=loadFace(select(name));
        if(!face) continue;
        auto url=static_cast<CFURLRef>(CTFontCopyAttribute(face,kCTFontURLAttribute));
        CFRelease(face);
        if(!url) continue;
        std::array<UInt8,4096> buf{};
        bool ok=CFURLGetFileSystemRepresentation(url,true,buf.data(),buf.size());
        CFRelease(url);
        if(!ok) continue;
        fs::path file(reinterpret_cast<char const*>(buf.data()));
        if(usableSystemFont(file)) return file;
    }
#elif defined(_WIN32)
    std::array<wchar_t,MAX_PATH+1> root{};
    auto count=GetWindowsDirectoryW(root.data(),static_cast<UINT>(root.size()));
    if(count && count<root.size()) {
        auto fonts=fs::path(root.data())/L"Fonts";
        for(auto name:{L"malgun.ttf",L"malgunbd.ttf"}) {
            auto file=fonts/name;
            if(usableSystemFont(file)) return file;
        }
    }
#elif defined(__ANDROID__)
    for(auto name:{"NotoSansKR-Regular.ttf","NotoSansCJK-Regular.ttc","NanumGothic.ttf"}) {
        auto file=fs::path("/system/fonts")/name;
        if(usableSystemFont(file)) return file;
    }
#endif
    return {};
}

// Eclipse discovers lowercase .ttf names. The link points to the original
// system file (TTF or TTC). Never copy, extract, or replace the font.
inline std::string linkSystemFont(fs::path const& source,fs::path const& configDir) {
    if(source.empty() || !source.is_absolute() || !regularFont(source))
        throw std::runtime_error("No readable system Hangul font was found. Check the installed language fonts.");
    if(configDir.empty() || !fs::is_directory(fs::symlink_status(configDir)))
        throw std::runtime_error("The Eclipse config folder is unavailable.");
    auto dir=configDir/"fonts";
    fs::create_directory(dir);
    if(!fs::is_directory(fs::symlink_status(dir)))
        throw std::runtime_error("Use a regular Eclipse fonts folder.");
    for(int i=1;i<=999;++i) {
        std::string name="KoreanText-System";
        if(i>1) name+="-"+std::to_string(i);
        auto dest=dir/(name+".ttf");
        auto status=fs::symlink_status(dest);
        if(fs::is_symlink(status)) {
            if(fs::read_symlink(dest)==source) return name;
            continue;
        }
        if(fs::exists(status)) continue;
        std::error_code error;
        fs::create_symlink(source,dest,error);
        if(error==std::errc::file_exists) continue;
        if(error || !fs::is_symlink(fs::symlink_status(dest)) || fs::read_symlink(dest)!=source)
            throw std::runtime_error("This device or folder does not allow font links. No font was copied.");
        return name;
    }
    throw std::runtime_error("No free Eclipse font link name was found.");
}
}
