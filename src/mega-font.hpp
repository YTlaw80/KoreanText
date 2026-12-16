#pragma once
#include "font-library.hpp"
#include "../third_party/fishhook/fishhook.h"
#include <mach-o/dyld.h>
#include <mutex>

namespace kt::mega {
inline constexpr char modID[]="absolllute.megahack";
inline constexpr char settingID[]="megahack-font";

// Mega Hack 9.3 for Mac resolves Korean system faces to a file. A collection
// needs the original face name/index, so only substitute single-face files.
inline fs::path fontFile(Choice const& choice) {
    auto file=choice.file;
    if(file.empty()) {
        auto face=loadFace(choice);
        if(!face) return {};
        auto name=CTFontCopyPostScriptName(face);
        auto url=static_cast<CFURLRef>(CTFontCopyAttribute(face,kCTFontURLAttribute));
        CFRelease(face);
        std::array<char,1024> ps{};
        std::array<UInt8,4096> path{};
        bool ok=name && CFStringGetCString(name,ps.data(),ps.size(),kCFStringEncodingUTF8) &&
                choice.name==ps.data() && url && CFURLGetFileSystemRepresentation(url,true,path.data(),path.size());
        if(name) CFRelease(name);
        if(url) CFRelease(url);
        if(!ok) return {};
        file=std::string(reinterpret_cast<char const*>(path.data()));
    }
    if(!file.is_absolute() || !regularFont(file) || !fontName(utf8(file.filename()))) return {};
    std::array<unsigned char,4> header{};
    std::ifstream input(file,std::ios::binary);
    if(!input.read(reinterpret_cast<char*>(header.data()),4) ||
       (header!=decltype(header){0,1,0,0} && header!=decltype(header){'t','r','u','e'} &&
        header!=decltype(header){'O','T','T','O'})) return {};
    if(!supportsKorean({"",false,file})) return {};
    return file;
}

struct Selection {
    std::mutex lock;
    fs::path file;
    bool used=false;
};
inline Selection& selection() {
    static auto* state=new Selection;
    return *state;
}
inline void selectFile(fs::path path) {
    auto& state=selection();
    std::lock_guard guard(state.lock);
    state.file=std::move(path);
    state.used=false;
}
inline bool koreanFace(CTFontRef face) {
    auto name=CTFontCopyPostScriptName(face);
    if(!name) return false;
    bool match=CFEqual(name,CFSTR("AppleSDGothicNeo-Regular")) ||
               CFEqual(name,CFSTR("AppleSDGothicNeo-Bold")) || CFEqual(name,CFSTR("AppleGothic"));
    CFRelease(name);
    return match;
}
// Preserve Core Foundation's Copy ownership rule and avoid Geode calls on
// Mega Hack's font-loading thread. All other attributes and scripts pass through.
inline CFTypeRef fontAttribute(CTFontRef face,CFStringRef key) {
    if(key && face && CFEqual(key,kCTFontURLAttribute) && koreanFace(face)) {
        auto& state=selection();
        std::lock_guard guard(state.lock);
        std::error_code ec;
        if(!state.file.empty() && fs::is_regular_file(fs::symlink_status(state.file,ec))) {
            auto path=state.file.c_str();
            auto url=CFURLCreateFromFileSystemRepresentation(nullptr,
                reinterpret_cast<UInt8 const*>(path),state.file.native().size(),false);
            if(url) {state.used=true; return url;}
        }
    }
    return CTFontCopyAttribute(face,key);
}

// Limit the font lookup to the already loaded Mega Hack image. Never rebind
// CoreText in Geometry Dash, Korean Text API or any other Geode mod.
inline bool connect() {
    for(uint32_t i=0,n=_dyld_image_count();i<n;++i) {
        auto path=_dyld_get_image_name(i);
        if(!path || fs::path(path).filename()!="absolllute.megahack.dylib") continue;
        auto image=_dyld_get_image_header(i);
        if(!image) return false;
        void* previous=nullptr;
        rebinding font{"CTFontCopyAttribute",reinterpret_cast<void*>(&fontAttribute),&previous};
        return rebind_symbols_image(const_cast<mach_header*>(image),_dyld_get_image_vmaddr_slide(i),&font,1)==0
            && previous!=nullptr;
    }
    return false;
}
}
