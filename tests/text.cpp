#include <KoreanText/Text.hpp>
#undef NDEBUG
#include <cassert>
#include <iostream>

int main() {
    using namespace korean_text;
    for (char32_t code=0xac00; code<=0xd7a3; ++code) {
        std::string jamo, syllable;
        appendGlyph(jamo,0x1100+(code-0xac00)/588);
        appendGlyph(jamo,0x1161+((code-0xac00)/28)%21);
        if (auto t=(code-0xac00)%28) appendGlyph(jamo,0x11a7+t);
        appendGlyph(syllable,code);
        assert(normalize(jamo,1,"")==syllable);
        assert(normalize(syllable,1,"")==syllable);
    }
    assert(normalize("　한글 A ",4," A")=="한글 A");
    assert(normalize("한글",1,"").empty());
    assert(normalize("한글1",3,"").empty());
    assert(normalize("한글1",3,"1")=="한글1");
    assert(normalize("カナ한글漢字",6,"")=="カナ한글漢字");
    assert(normalize("\xe1\x80",3,"").empty());
    assert(prefix("a한글",2)=="a한");
    std::cout<<"Passed all 11172 Hangul syllables, CJK, UTF-8 and custom limits\n";
}
