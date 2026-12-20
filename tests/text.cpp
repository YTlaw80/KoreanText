#include "../src/document-text.hpp"
#include <KoreanText/Text.hpp>
#undef NDEBUG
#include <cassert>
#include <iostream>

int main() {
    using namespace korean_text;
    assert(kt::docs::hangul("New release · 수정"));
    assert(kt::docs::hangul("ㅋㅋ"));
    assert(kt::docs::hangul("한"));
    assert(!kt::docs::hangul("日文 カナ 中文 → 🚀"));
    assert(!kt::docs::hangul("\xea\xb0"));
    assert(!kt::docs::hangul(""));
    std::string changes="# v1.1.0\n- Open `file`\n- `file` 열기\n# v1.0.0\n- 변경 사항";
    assert(kt::docs::hangul(changes));
    assert(!kt::docs::hangul("English changelog"));
    kt::docs::prepareOwnMarkdown(changes);
    assert(changes=="# v1.1.0\n- Open `file`\n- **file** 열기\n# v1.0.0\n- 변경 사항");
    std::string about="## 한국어\n설정 → `글꼴`";
    kt::docs::prepareOwnMarkdown(about);
    assert(about=="## 한국어\n설정 > **글꼴**");
    for (char32_t code=0xac00; code<=0xd7a3; ++code) {
        std::string jamo, syllable;
        appendGlyph(jamo,0x1100+(code-0xac00)/588);
        appendGlyph(jamo,0x1161+((code-0xac00)/28)%21);
        if (auto t=(code-0xac00)%28) appendGlyph(jamo,0x11a7+t);
        appendGlyph(syllable,code);
        assert(kt::docs::hangul(syllable));
        assert(kt::docs::hangul(jamo));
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
