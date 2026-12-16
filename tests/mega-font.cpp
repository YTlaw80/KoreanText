#include "../src/mega-font.hpp"
#include <iostream>
#include <dlfcn.h>
#define check(value) do { if(!(value)) { std::cerr << "Failed: " #value << "\n"; return 2; } } while(0)
int main(int argc,char** argv) {
    using namespace kt;
    if(argc!=3) return 1;
    auto probe=dlopen(argv[1],RTLD_NOW|RTLD_LOCAL);
    check(probe);
    auto read=reinterpret_cast<CFTypeRef(*)(CTFontRef,CFStringRef)>(dlsym(probe,"readFont"));
    check(read);
    auto face=loadFace(select("SD Gothic"));
    auto other=loadFace({"Helvetica"});
    auto original=CTFontCopyAttribute(face,kCTFontURLAttribute);
    auto path=mega::fontFile({argv[2]});
    if(path.empty()) {
        auto selected=loadFace({argv[2]});
        if(selected) {
            auto ps=CTFontCopyPostScriptName(selected);
            auto url=CTFontCopyAttribute(selected,kCTFontURLAttribute);
            if(ps) { CFShow(ps); CFRelease(ps); }
            if(url) { CFShow(url); CFRelease(url); }
            CFRelease(selected);
        }
    }
    check(!path.empty() && mega::fontFile({"",false,path})==path);
    check(mega::fontFile({"NotAFont-Missing"}).empty());
    check(mega::fontFile({"",false,"bad.ttf"}).empty());
    mega::selectFile(path);
    check(mega::connect());
    auto file=read(face,kCTFontURLAttribute);
    auto direct=CTFontCopyAttribute(face,kCTFontURLAttribute);
    auto expected=CFURLCreateFromFileSystemRepresentation(nullptr,(UInt8 const*)path.c_str(),path.native().size(),false);
    auto latin=read(other,kCTFontURLAttribute);
    auto latinOriginal=CTFontCopyAttribute(other,kCTFontURLAttribute);
    check(CFEqual(file,expected) && !CFEqual(file,original) && CFEqual(original,direct) && CFEqual(latin,latinOriginal));
    check(mega::selection().used);
    mega::selectFile({});
    auto normal=read(face,kCTFontURLAttribute);
    check(CFEqual(normal,original));
    for(auto ref:{file,direct,latin,latinOriginal,normal,original}) CFRelease(ref);
    CFRelease(expected); CFRelease(face); CFRelease(other);
    std::cout<<"Verified Korean system and imported font, original fallback and image isolation: "<<path<<"\n";
}
