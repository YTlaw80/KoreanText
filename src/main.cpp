#include <Geode/Geode.hpp>
#include <KoreanText/API.hpp>
#include "font-picker.hpp"
#include "descriptions.hpp"
#include "eclipse-font.hpp"
#ifdef GEODE_IS_ARM_MAC
#include "mega-font.hpp"
#endif
#ifdef GEODE_IS_WINDOWS64
#include <imm.h>
#pragma comment(lib,"imm32.lib")
#endif
#ifdef GEODE_IS_ARM_MAC
bool editNativeText(std::string const&, std::string const&, std::string const&, korean_text::Completion);
#endif

using namespace geode::prelude;
namespace {
#ifdef GEODE_IS_ARM_MAC
void refreshMegaFont() {
    static bool connected=false;
    auto* mega=Loader::get()->getLoadedMod(kt::mega::modID);
    if(!mega || mega->getVersion().getMajor()!=9 || mega->getVersion().getMinor()!=3 ||
       !Mod::get()->getSettingValue<bool>(kt::mega::settingID)) {
        kt::mega::selectFile({});
        return;
    }
    try {
        auto path=kt::mega::fontFile(kt::selected());
        if(path.empty()) {
            kt::mega::selectFile({});
            log::info("Mega Hack will use its built-in Korean font selection");
            return;
        }
        kt::mega::selectFile(std::move(path));
        if(!connected) connected=kt::mega::connect();
        if(connected) log::info("Mega Hack 9.3 Korean font bridge ready");
        else log::warn("Mega Hack Korean font bridge unavailable");
    } catch(std::exception const& e) {
        kt::mega::selectFile({});
        log::warn("Mega Hack font unavailable: {}",e.what());
    }
}
#endif
void refreshFonts() {
    kt::refresh();
#ifdef GEODE_IS_ARM_MAC
    refreshMegaFont();
#endif
}
void linkEclipseSystemFont() {
    auto* eclipse=Loader::get()->getLoadedMod(kt::eclipse::modID);
    if(!eclipse) {
        FLAlertLayer::create("Eclipse Font","Enable Eclipse and restart the game first.","OK")->show();
        return;
    }
    if(eclipse->getSettingValue<std::string>("menu-style")!="ImGui") {
        FLAlertLayer::create("Eclipse Font","This option is for Eclipse ImGui. Cocos uses its own bitmap fonts.","OK")->show();
        return;
    }
    try {
        auto name=kt::eclipse::linkSystemFont(kt::eclipse::systemFont(),kt::fs::path(eclipse->getConfigDir().native()));
        auto message=fmt::format(
            "Open Eclipse > Interface > <cg>Reload Fonts</c>.\n"
            "Under Font, choose <cy>{}</c>, then select <cg>Korean</c> under Language.\n"
            "Restart the game if the font is missing.",name);
        FLAlertLayer::create("Eclipse Font",message,"OK")->show();
    } catch(kt::fs::filesystem_error const& e) {
        log::warn("Eclipse system font link failed: {}",e.what());
        FLAlertLayer::create("Eclipse Font","Check Eclipse folder and link permissions. No font was copied.","OK")->show();
    } catch(std::runtime_error const& e) {
        FLAlertLayer::create("Eclipse Font",e.what(),"OK")->show();
    } catch(std::exception const& e) {
        log::warn("Eclipse system font link failed: {}",e.what());
        FLAlertLayer::create("Eclipse Font","Could not link the system font. No font was copied.","OK")->show();
    }
}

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
    kt::DescriptionFont::listen();
    auto registered=Mod::get()->registerCustomSettingType("font-picker",kt::FontSetting::parse);
    if (!registered) log::error("Unable to register font picker: {}",registered.unwrapErr());
    geode::GameEvent(geode::GameEventType::TexturesUnloaded).listen([] {
        kt::cache().clear();
    }).leak();
    geode::ButtonSettingPressedEventV3(Mod::get(),"preview").listen([](std::string_view key) {
        if (key=="show") kt::FontPicker::open(kt::currentKey());
    }).leak();
    geode::ButtonSettingPressedEventV3(Mod::get(),"eclipse-font").listen([](std::string_view key) {
        if(key=="prepare") linkEclipseSystemFont();
    }).leak();
    geode::SettingChangedEventV3(Mod::get(),kt::setting).listen([](std::shared_ptr<geode::SettingV3>){
        refreshFonts();
    }).leak();
    geode::listenForSettingChanges<std::string_view>("custom-font",[](std::string_view){ refreshFonts(); });
#ifdef GEODE_IS_ARM_MAC
    // Mega Hack loads early. Its first language change can precede GameEvent::Loaded.
    refreshMegaFont();
    geode::listenForSettingChanges<bool>(kt::mega::settingID,[](bool){ refreshMegaFont(); });
    geode::GameEvent(geode::GameEventType::Loaded).listen([] {
        auto& state=kt::mega::selection();
        std::lock_guard guard(state.lock);
        if(state.used) log::info("Mega Hack requested the selected Korean font file");
    }).leak();
#endif
    for (auto event : {korean_text::eventID, korean_text::legacyEventID}) {
        korean_text::Query(event).listen([](korean_text::APIv1 const** out) {
            if (out) *out = &api;
            return geode::ListenerResult::Stop;
        }).leak();
    }
}
