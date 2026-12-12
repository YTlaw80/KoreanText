#include <Geode/Geode.hpp>
#include <KoreanText/API.hpp>
#include "font-picker.hpp"
#ifdef GEODE_IS_WINDOWS64
#include <imm.h>
#pragma comment(lib,"imm32.lib")
#endif
#ifdef GEODE_IS_ARM_MAC
bool editNativeText(std::string const&, std::string const&, std::string const&, korean_text::Completion);
#endif

using namespace geode::prelude;
namespace {
bool addFonts(geode::Label* label) {
    return kt::attach(label);
}

bool prepareInput(TextInput* input) {
    if (!input || !addFonts(input->getContentLabel())) return false;
    input->setFilter("");
    input->getContentLabel()->setRichTextEnabled(false);
    return true;
}

#ifdef GEODE_IS_ARM_MAC
bool hasNativeEditor() { return true; }
#else
bool hasNativeEditor() { return false; }
#endif
bool openEditor(std::string const& title, std::string const& hint,
                std::string const& initial, korean_text::Completion done) {
#ifdef GEODE_IS_ARM_MAC
    return done && editNativeText(title, hint, initial, std::move(done));
#else
    return false;
#endif
}

bool hasPreedit() {
#ifdef GEODE_IS_WINDOWS64
    return Loader::get()->isModLoaded("alk.ime-input");
#else
    return false;
#endif
}
// IME Input commits UTF-8 through CCIMEDispatcher. Do not inject it twice.
std::string preedit() {
#ifdef GEODE_IS_WINDOWS64
    auto window = GetFocus();
    auto ctx = window ? ImmGetContext(window) : nullptr;
    if (!ctx) return {};
    auto size = ImmGetCompositionStringW(ctx, GCS_COMPSTR, nullptr, 0);
    std::wstring text;
    if (size > 0 && size <= 65536 && size % sizeof(wchar_t) == 0) {
        text.resize(size / sizeof(wchar_t));
        auto read = ImmGetCompositionStringW(ctx, GCS_COMPSTR, text.data(), size);
        if (read != size) text.clear();
    }
    ImmReleaseContext(window, ctx);
    return geode::utils::string::wideToUtf8(text);
#else
    return {};
#endif
}
constexpr korean_text::APIv1 api {
    addFonts, prepareInput, hasNativeEditor, openEditor, hasPreedit, preedit
};
}

$execute {
    auto registered=Mod::get()->registerCustomSettingType("font-picker",kt::FontSetting::parse);
    if (!registered) log::error("Unable to register font picker: {}",registered.unwrapErr());
    geode::GameEvent(geode::GameEventType::TexturesUnloaded).listen([] {
        kt::cache().clear();
    }).leak();
    geode::ButtonSettingPressedEventV3(Mod::get(),"preview").listen([](std::string_view key) {
        if (key=="show") kt::FontPicker::open(kt::currentKey());
    }).leak();
    geode::SettingChangedEventV3(Mod::get(),kt::setting).listen([](std::shared_ptr<geode::SettingV3>){
        kt::refresh();
    }).leak();
    geode::listenForSettingChanges<std::string_view>("custom-font",[](std::string_view){ kt::refresh(); });
    for (auto event : {korean_text::eventID, korean_text::legacyEventID}) {
        korean_text::Query(event).listen([](korean_text::APIv1 const** out) {
            if (out) *out = &api;
            return geode::ListenerResult::Stop;
        }).leak();
    }
}
