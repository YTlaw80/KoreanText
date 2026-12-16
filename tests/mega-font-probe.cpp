// Tiny standalone CoreText client used only by the macOS integration test.
#include <CoreText/CoreText.h>
extern "C" CFTypeRef readFont(CTFontRef font,CFStringRef key) {
    return CTFontCopyAttribute(font,key);
}
