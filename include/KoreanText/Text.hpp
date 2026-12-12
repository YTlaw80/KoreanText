#pragma once
#include "name-glyphs.hpp"
#include <string>
#include <string_view>
#include <vector>

namespace korean_text {
inline bool hasGlyph(char32_t c, std::string_view ascii) {
    if (c<128) return ascii.find(static_cast<char>(c))!=std::string_view::npos;
    if (c>=0x4e00 && c<=0x9fff)
        return hanGlyphs[(c-0x4e00)/8] & (1u<<(c%8));
    return (c>=0xac00 && c<=0xd7a3) || (c>=0x3131 && c<=0x3163) ||
        (c>=0x3041 && c<=0x3096) || (c>=0x30a1 && c<=0x30fe) ||
        (c>=0x1100 && c<=0x1112) || (c>=0x1161 && c<=0x1175) || (c>=0x11a8 && c<=0x11c2);
}
inline void appendGlyph(std::string& out,char32_t c) {
    // Our non-ASCII glyph ranges are all three-byte BMP characters.
    if (c<128) { out.push_back(static_cast<char>(c)); return; }
    out.push_back(static_cast<char>(0xe0 | (c>>12)));
    out.push_back(static_cast<char>(0x80 | ((c>>6)&63)));
    out.push_back(static_cast<char>(0x80 | (c&63)));
}
inline std::string normalize(std::string_view text, size_t limit, std::string_view ascii) {
    std::u32string chars;
    for (size_t i=0;i<text.size();) {
        unsigned char first=text[i++];
        char32_t c=first;
        if (first>=128) {
            if (first<0xe1 || first>0xef || text.size()-i<2) return {};
            unsigned char mid=text[i++],last=text[i++];
            if ((mid&0xc0)!=0x80 || (last&0xc0)!=0x80) return {};
            c=((first&15)<<12)|((mid&63)<<6)|(last&63);
            if (c==0x3000) c=' ';
        }
        if (!hasGlyph(c,ascii)) return {};
        if (chars.empty() && c==' ') continue;
        // Canonical Hangul composition also handles decomposed pasted text.
        if (!chars.empty()) {
            auto& prev=chars.back();
            if (prev>=0x1100 && prev<=0x1112 && c>=0x1161 && c<=0x1175) {
                prev=0xac00+((prev-0x1100)*21+(c-0x1161))*28;
                continue;
            }
            if (prev>=0xac00 && prev<=0xd7a3 && (prev-0xac00)%28==0 && c>=0x11a8 && c<=0x11c2) {
                prev+=c-0x11a7;
                continue;
            }
        }
        chars.push_back(c);
    }
    while (!chars.empty() && chars.back()==' ') chars.pop_back();
    if (chars.empty() || chars.size()>limit) return {};
    std::string name;
    for (auto c:chars) appendGlyph(name,c);
    return name;
}
// Input is an already validated result of normalize. Never split a UTF-8 sequence.
inline std::string prefix(std::string_view name,size_t count) {
    size_t end=0;
    while (count && end<name.size()) {
        end+=static_cast<unsigned char>(name[end])<128 ? 1 : 3;
        --count;
    }
    return std::string(name.substr(0,end));
}
}
