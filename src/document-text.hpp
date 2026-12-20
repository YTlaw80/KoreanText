#pragma once
#include <string>
#include <string_view>

namespace kt::docs {
inline bool hangul(std::string_view s) {
    for(size_t i=0;i+2<s.size();++i) {
        auto c=static_cast<unsigned char>(s[i]);
        if(c!=0xe1 && c!=0xe3 && (c<0xea || c>0xed)) continue;
        auto b=static_cast<unsigned char>(s[i+1]);
        auto d=static_cast<unsigned char>(s[i+2]);
        if((b&0xc0)!=0x80 || (d&0xc0)!=0x80) continue;
        auto cp=((c&15)<<12)|((b&63)<<6)|(d&63);
        if((cp>=0xac00 && cp<=0xd7a3) || (cp>=0x3131 && cp<=0x3163) ||
           (cp>=0x1100 && cp<=0x1112) || (cp>=0x1161 && cp<=0x1175) ||
           (cp>=0x11a8 && cp<=0x11c2)) return true;
    }
    return false;
}

// Display workaround for our existing documents only. Never rewrite third-party Markdown.
// Inline code backgrounds are positioned before glyph replacement, so
// use bold for filenames on Korean lines to keep wrapping aligned.
inline void prepareOwnMarkdown(std::string& text) {
    for(size_t start=0;start<text.size();) {
        auto end=text.find('\n',start);
        if(end==std::string::npos) end=text.size();
        if(hangul(std::string_view(text).substr(start,end-start))) {
            for(auto pos=start;pos<end;++pos) {
                if(text[pos]=='`') {
                    text.replace(pos,1,"**");
                    ++pos;
                    ++end;
                }
            }
        }
        start=end+1;
    }
    for(auto pos=text.find("→");pos!=std::string::npos;pos=text.find("→",pos+1))
        text.replace(pos,3,">");
}
}
