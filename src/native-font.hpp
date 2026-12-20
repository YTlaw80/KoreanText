#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <vector>
#include <cstdint>
#include <string>
#include <string_view>
#ifdef __APPLE__
#include <TargetConditionals.h>
#include <CoreText/CoreText.h>
#include <CoreGraphics/CoreGraphics.h>
#elif defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <dwrite.h>
#elif defined(__ANDROID__)
#include <Geode/cocos/platform/android/jni/JniHelper.h>
#endif
#include "presets.hpp"

namespace kt {
// A fixed em box keeps the same line height in mixed GD / Korean text.
// Only the characters requested by a label get rasterized.
inline constexpr int width=64, height=80, em=58;
using Mask=std::array<uint8_t,width*height>;
struct Choice {
    std::string name;
    bool bold=false;
    std::filesystem::path file{};
    bool operator==(Choice const&) const = default;
};
inline Choice select(std::string_view preset, std::string_view custom={}) {
    if (preset=="Custom" && !custom.empty() && custom.size()<=256 &&
        custom.find_first_of("\r\n\0",0,3)==std::string_view::npos)
        return {std::string(custom)};
#if defined(__APPLE__)
    if (preset=="SD Gothic Light") return {"AppleSDGothicNeo-Light"};
    if (preset=="SD Gothic Bold") return {"AppleSDGothicNeo-Bold"};
    if (preset=="SD Gothic Heavy") return {"AppleSDGothicNeo-Heavy"};
    if (preset=="Apple Gothic") return {"AppleGothic"};
    if (preset=="Apple Myungjo") return {"AppleMyungjo"};
    return {"AppleSDGothicNeo-Regular"};
#elif defined(_WIN32)
    if (preset=="Gulim" || preset=="Batang" || preset=="Dotum") return {std::string(preset)};
    return {"Malgun Gothic",preset=="Malgun Bold"};
#else
    return {preset.starts_with("Serif") ? "serif" : "sans-serif",preset.ends_with("Bold")};
#endif
}
inline bool visible(Mask const& pixels) {
    return std::any_of(pixels.begin(),pixels.end(),[](uint8_t a){return a!=0;});
}

#if defined(__APPLE__)
inline CTFontRef loadFace(Choice const& choice) {
    if (!choice.file.empty()) {
        auto provider=CGDataProviderCreateWithFilename(choice.file.c_str());
        if (!provider) return nullptr;
        auto cg=CGFontCreateWithDataProvider(provider);
        CGDataProviderRelease(provider);
        if (!cg) return nullptr;
        auto font=CTFontCreateWithGraphicsFont(cg,em,nullptr,nullptr);
        CGFontRelease(cg);
        return font;
    }
    auto name=CFStringCreateWithCString(nullptr,choice.name.c_str(),kCFStringEncodingUTF8);
    if (!name) return nullptr;
    auto font=CTFontCreateWithName(name,em,nullptr);
    CFRelease(name);
    return font;
}
inline bool supportsKorean(Choice const& choice) {
    auto font=loadFace(choice);
    if (!font) return false;
    UniChar sample[]={u'한',u'글'};
    CGGlyph glyphs[2]{};
    bool ok=CTFontGetGlyphsForCharacters(font,sample,glyphs,2) && glyphs[0] && glyphs[1];
    CFRelease(font);
    return ok;
}
inline std::vector<std::string> installed() {
    std::vector<std::string> result;
    auto names=CTFontManagerCopyAvailablePostScriptNames();
    if (!names) return result;
    for (CFIndex i=0;i<CFArrayGetCount(names);++i) {
        auto name=static_cast<CFStringRef>(CFArrayGetValueAtIndex(names,i));
        char buf[257]{};
        if (CFStringGetCString(name,buf,sizeof(buf),kCFStringEncodingUTF8) &&
            buf[0] && buf[0]!='.' && supportsKorean({buf})) result.emplace_back(buf);
    }
    CFRelease(names);
    return result;
}
inline bool drawNative(Choice const& choice,char32_t cp,Mask& pixels) {
    // Reuse one native face for successive glyphs. The file, family and
    // weight all participate in the key, including during font previews.
    struct LastFace {
        Choice key;
        CTFontRef font=nullptr;
        ~LastFace() { if(font) CFRelease(font); }
    };
    static thread_local LastFace cached;
    if(!cached.font || cached.key!=choice) {
        auto next=loadFace(choice);
        if(!next) return false;
        if(cached.font) CFRelease(cached.font);
        cached.font=next;
        cached.key=choice;
    }
    auto font=cached.font;
    CFRetain(font); // The fallback path may release this reference.
    UniChar ch=static_cast<UniChar>(cp);
    CGGlyph glyph=0;
    if (!CTFontGetGlyphsForCharacters(font,&ch,&glyph,1) || !glyph) {
        auto text=CFStringCreateWithCharacters(nullptr,&ch,1);
        auto fallback=CTFontCreateForString(font,text,CFRangeMake(0,1));
        CFRelease(text);
        CFRelease(font);
        font=fallback;
        if (!font) return false;
        if (!CTFontGetGlyphsForCharacters(font,&ch,&glyph,1) || !glyph) {
            CFRelease(font);
            return false;
        }
    }
    CGRect box=CTFontGetBoundingRectsForGlyphs(font,kCTFontOrientationHorizontal,&glyph,nullptr,1);
    auto ctx=CGBitmapContextCreate(pixels.data(),width,height,8,width,nullptr,
                                   static_cast<CGBitmapInfo>(kCGImageAlphaOnly));
    if (!ctx) { CFRelease(font); return false; }
    CGContextSetShouldAntialias(ctx,true);
    CGContextSetShouldSmoothFonts(ctx,false);
    CGContextSetGrayFillColor(ctx,1,1);
    // Use a common baseline for the whole face. Centering each glyph vertically
    // would lift small kana and individual jamo to the wrong height.
    CGFloat base=(height-CTFontGetAscent(font)+CTFontGetDescent(font))/2;
    CGPoint pos=CGPointMake(std::round(width*.5-CGRectGetMidX(box)),std::round(base));
    CTFontDrawGlyphs(font,&glyph,&pos,1,ctx);
    CGContextRelease(ctx);
    CFRelease(font);
    return visible(pixels);
}
#elif defined(_WIN32)
template<typename T> struct Com {
    T* p=nullptr;
    Com()=default;
    Com(Com const&)=delete;
    ~Com() { if(p) p->Release(); }
    T* operator->() const { return p; }
};
inline bool makeFactory(Com<IDWriteFactory>& factory) {
    return SUCCEEDED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED,__uuidof(IDWriteFactory),
        reinterpret_cast<IUnknown**>(&factory.p)));
}
inline bool fileFace(IDWriteFactory* factory,Choice const& choice,Com<IDWriteFontFace>& face) {
    Com<IDWriteFontFile> file;
    BOOL supported=FALSE;
    DWRITE_FONT_FILE_TYPE kind{};
    DWRITE_FONT_FACE_TYPE type{};
    UINT32 count=0;
    return SUCCEEDED(factory->CreateFontFileReference(choice.file.c_str(),nullptr,&file.p)) &&
           SUCCEEDED(file->Analyze(&supported,&kind,&type,&count)) && supported && count==1 &&
           SUCCEEDED(factory->CreateFontFace(type,1,&file.p,0,DWRITE_FONT_SIMULATIONS_NONE,&face.p));
}
inline bool supportsKorean(Choice const& choice) {
    Com<IDWriteFactory> factory;
    Com<IDWriteFontFace> face;
    UINT32 sample[]={U'한',U'글'};
    UINT16 glyphs[2]{};
    return makeFactory(factory) && fileFace(factory.p,choice,face) &&
        SUCCEEDED(face->GetGlyphIndices(sample,2,glyphs)) && glyphs[0] && glyphs[1];
}
inline std::vector<std::string> installed() {
    std::vector<std::string> result;
    Com<IDWriteFactory> factory;
    Com<IDWriteFontCollection> fonts;
    if (!makeFactory(factory) || FAILED(factory->GetSystemFontCollection(&fonts.p))) return result;
    for (UINT32 i=0;i<fonts->GetFontFamilyCount();++i) {
        Com<IDWriteFontFamily> group;
        Com<IDWriteFont> font;
        Com<IDWriteLocalizedStrings> names;
        BOOL ok=FALSE;
        if (FAILED(fonts->GetFontFamily(i,&group.p)) ||
            FAILED(group->GetFirstMatchingFont(DWRITE_FONT_WEIGHT_NORMAL,DWRITE_FONT_STRETCH_NORMAL,
                                                DWRITE_FONT_STYLE_NORMAL,&font.p)) ||
            FAILED(font->HasCharacter(U'한',&ok)) || !ok ||
            FAILED(font->HasCharacter(U'글',&ok)) || !ok ||
            FAILED(group->GetFamilyNames(&names.p))) continue;
        UINT32 index=0;
        if (FAILED(names->FindLocaleName(L"en-us",&index,&ok)) || !ok) index=0;
        wchar_t buf[257]{};
        char name[257]{};
        if (SUCCEEDED(names->GetString(index,buf,257)) &&
            WideCharToMultiByte(CP_UTF8,0,buf,-1,name,257,nullptr,nullptr)) result.emplace_back(name);
    }
    return result;
}
inline bool drawNative(Choice const& choice,char32_t cp,Mask& pixels) {
    Com<IDWriteFactory> factory;
    if (!makeFactory(factory)) return false;
    Com<IDWriteFontCollection> fonts;
    wchar_t family[257]{};
    if (choice.file.empty() && (FAILED(factory->GetSystemFontCollection(&fonts.p)) ||
        !MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,choice.name.c_str(),-1,family,257))) return false;
    for (auto name : {static_cast<wchar_t const*>(family),L"Malgun Gothic",L"Gulim",
                      L"Noto Sans CJK KR",L"Yu Gothic",L"Microsoft YaHei",L"Arial Unicode MS"}) {
        Com<IDWriteFontFace> face;
        if (!choice.file.empty()) {
            if (name!=family || !fileFace(factory.p,choice,face)) return false;
        } else {
            UINT32 index=0;
            BOOL found=FALSE;
            if(FAILED(fonts->FindFamilyName(name,&index,&found)) || !found) continue;
            Com<IDWriteFontFamily> group;
            Com<IDWriteFont> font;
            if(FAILED(fonts->GetFontFamily(index,&group.p)) ||
               FAILED(group->GetFirstMatchingFont(choice.bold ? DWRITE_FONT_WEIGHT_BOLD : DWRITE_FONT_WEIGHT_NORMAL,
                        DWRITE_FONT_STRETCH_NORMAL,DWRITE_FONT_STYLE_NORMAL,&font.p)) ||
               FAILED(font->CreateFontFace(&face.p))) continue;
        }
        UINT32 code=cp;
        UINT16 glyph=0;
        if(FAILED(face->GetGlyphIndices(&code,1,&glyph)) || !glyph) continue;
        DWRITE_FONT_METRICS fm{};
        DWRITE_GLYPH_METRICS gm{};
        face->GetMetrics(&fm);
        if(!fm.designUnitsPerEm || FAILED(face->GetDesignGlyphMetrics(&glyph,1,&gm))) continue;
        float scale=static_cast<float>(em)/fm.designUnitsPerEm;
        float baseline=(height+(fm.ascent-fm.descent)*scale)*.5f;
        float offset=(width-(float(gm.advanceWidth)+gm.leftSideBearing-gm.rightSideBearing)*scale)*.5f;
        float advance=gm.advanceWidth*scale;
        DWRITE_GLYPH_OFFSET origin{};
        DWRITE_GLYPH_RUN run{face.p,float(em),1,&glyph,&advance,&origin,FALSE,0};
        Com<IDWriteGlyphRunAnalysis> analysis;
        if(FAILED(factory->CreateGlyphRunAnalysis(&run,1.f,nullptr,DWRITE_RENDERING_MODE_NATURAL_SYMMETRIC,
                  DWRITE_MEASURING_MODE_NATURAL,offset,baseline,&analysis.p))) continue;
        RECT box{0,0,width,height};
        std::array<BYTE,width*height*3> coverage{};
        if(FAILED(analysis->CreateAlphaTexture(DWRITE_TEXTURE_CLEARTYPE_3x1,&box,coverage.data(),
                  static_cast<UINT32>(coverage.size())))) continue;
        for(size_t i=0;i<pixels.size();++i)
            pixels[i]=(coverage[i*3]+coverage[i*3+1]+coverage[i*3+2]+1)/3;
        if(visible(pixels)) return true;
    }
    return false;
}
#elif defined(__ANDROID__)
#include "android-canvas.inc"
inline bool supportsKorean(Choice const& choice) {
    Mask mask{};
    return drawNative(choice,U'한',mask);
}
inline std::vector<std::string> installed() {
    return {"sans-serif-medium","sans-serif-light","sans-serif-black","sans-serif-condensed","monospace"};
}
#endif
inline bool render(Choice const& choice,char32_t cp,Mask& pixels) {
    pixels.fill(0);
    if (!cp || cp>0xffff || (cp>=0xd800 && cp<=0xdfff)) return false;
    if (drawNative(choice,cp,pixels)) return true;
    auto fallback=select(presets[0]);
    if (choice==fallback) return false;
    pixels.fill(0);
    return drawNative(fallback,cp,pixels);
}
}
