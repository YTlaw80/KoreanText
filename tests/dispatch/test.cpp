#include <KoreanText/API.hpp>
#include <cstdio>
extern "C" void publish(bool legacy);
int main() {
    if (korean_text::get()) return 1;
    publish(true);
    auto legacy=korean_text::get();
    if (!legacy || legacy->preedit()!="한글") return 4;
    publish(false);
    korean_text::APIv1 const* current=nullptr;
    korean_text::Query("ytlaw80.korean_text/api/v1").send(&current);
    if (!current || current==legacy || korean_text::get()!=current) return 5;
    korean_text::APIv1 const* previous=nullptr;
    korean_text::Query("local.korean_text/api/v1").send(&previous);
    if (!previous || previous!=legacy) return 6;
    auto api=korean_text::get();
    if (!api || !api->hasNativeEditor() || api->preedit()!="한글") return 2;
    korean_text::APIv1 const* next=nullptr;
    korean_text::Query("ytlaw80.korean_text/api/v2").send(&next);
    if (next) return 3;
    std::puts("Geode v6.1.0 cross-module tests passed (absent, legacy v1, current v1, late registration, UTF-8, incompatible version)");
}
