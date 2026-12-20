#pragma once
#include <Geode/ui/Popup.hpp>
#include <Geode/loader/GameEvent.hpp>
#include <Geode/loader/SettingV3.hpp>
#include <KoreanText/Text.hpp>
#include "font-library.hpp"
#include <deque>
#include <unordered_map>

namespace kt {
using namespace geode::prelude;
class FontSetting final : public SettingBaseValueV3<std::string> {
public:
    static Result<std::shared_ptr<SettingV3>> parse(std::string key,std::string id,matjson::Value const& json) {
        auto result=std::make_shared<FontSetting>();
        GEODE_UNWRAP(result->parseBaseProperties(std::move(key),std::move(id),json));
        return Ok(std::static_pointer_cast<SettingV3>(result));
    }
    SettingNodeV3* createNode(float width) override;
};
inline fs::path fontDir() {
    return fs::path(Mod::get()->getConfigDir(false).native())/"fonts";
}
inline std::string currentKey() {
    auto value=geode::cast::typeinfo_pointer_cast<FontSetting>(Mod::get()->getSetting(setting));
    return value ? value->getValue() : std::string(presets[0]);
}
inline Choice selected() {
    auto key=currentKey();
    auto custom=Mod::get()->getSettingValue<std::string_view>("custom-font");
    return resolve(key,custom,key.starts_with("file:") ? fontDir() : fs::path{});
}

// Referenced sprites retain their texture when it falls out of the cache.
struct Cache {
    Choice choice;
    std::unordered_map<char32_t,Ref<CCTexture2D>> textures;
    std::deque<char32_t> order;
    void clear() { textures.clear(); order.clear(); }
    CCTexture2D* get(Choice const& font,char32_t cp) {
        if (&choice!=&font && choice!=font) { clear(); choice=font; }
        if (auto it=textures.find(cp);it!=textures.end()) return it->second.data();
        Mask mask{};
        if (!render(font,cp,mask)) return nullptr;
        std::array<uint8_t,width*height*4> rgba{};
        rgba.fill(255);
        for (size_t i=0;i<mask.size();++i) rgba[i*4+3]=mask[i];
        auto tex=Ref<CCTexture2D>::adopt(new CCTexture2D());
        if (!tex->initWithData(rgba.data(),kCCTexture2DPixelFormat_RGBA8888,width,height,
                               CCSize{float(width),float(height)})) return nullptr;
        tex->setAntiAliasTexParameters();
        if(order.size()>=384) { textures.erase(order.front()); order.pop_front(); }
        order.push_back(cp);
        return textures.emplace(cp,std::move(tex)).first->second.data();
    }
};
// Avoid releasing GL resources in a module destructor after the engine exits.
inline Cache& cache() { static auto instance=new Cache(); return *instance; }

inline CCNode* makeGlyph(Cache& store,Choice const& font,char32_t cp) {
    if(auto tex=store.get(font,cp)) return CCSprite::createWithTexture(tex);
    return CCLabelBMFont::create("?","bigFont.fnt");
}

inline geode::EmojiRegistry const& registry() {
    // Geode's custom node API uses non-owning UTF-32 keys. One key per codepoint
    // preserves TextInput's native caret positions, selections and deletions.
    static auto reg=[] {
        static std::array<char32_t,0xd7a4> codepoints{};
        auto result=new geode::EmojiRegistry();
        using Registry=geode::EmojiRegistry;
        // Construct via the public registry API. Windows SDK 6.1.0 does
        // not export Entry's constructor. Share one factory across keys.
        Registry seed;
        seed.insert(U"한",Registry::NodeFactoryParams(
            [](std::u32string_view text,size_t& index)->CCNode* {
                return makeGlyph(cache(),cache().choice,text[index]);
            }));
        auto const& factory=*seed.find(U"한");
        std::vector<std::pair<std::u32string_view,Registry::Entry>> entries;
        entries.reserve(20000);
        for(char32_t cp=0x1100;cp<codepoints.size();++cp) {
            if (!korean_text::hasGlyph(cp,{})) continue;
            codepoints[cp]=cp;
            entries.emplace_back(std::u32string_view(&codepoints[cp],1),factory);
        }
        result->insert(std::span<std::pair<std::u32string_view,Registry::Entry> const>(entries));
        return result;
    }();
    return *reg;
}
inline void refresh() {
    auto& store=cache();
    auto next=selected();
    if(next!=store.choice) { store.clear(); store.choice=std::move(next); }
}
inline bool fontReady() {
    refresh();
    auto& store=cache();
    return store.get(store.choice,U'한')!=nullptr;
}
inline bool attach(geode::Label* label) {
    if(!label || !fontReady()) return false;
    label->setEmojiRegistry(registry());
    label->setUseColoredNodes(true);
    return true;
}
}
