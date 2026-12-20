#pragma once
#include "system-label.hpp"
#include <Geode/ui/Button.hpp>
#include <Geode/utils/async.hpp>
#include <Geode/utils/file.hpp>
#include <functional>

namespace kt {
inline geode::Label* fontCaption(float maxWidth) {
    auto label=geode::Label::create("bigFont.fnt");
    label->setRichTextEnabled(false);
    attach(label);
    label->setLimitLabelWidth(maxWidth,.39f);
    return label;
}
inline geode::Button* fontButton(char const* text,int w,geode::Button::ButtonCallback click) {
    auto sprite=ButtonSprite::create(text,w,true,"bigFont.fnt","GJ_button_01.png",24,.42f);
    return geode::Button::createWithNode(sprite,std::move(click));
}

class FontPicker final : public Popup {
    using Choose=std::function<void(std::string)>;
    static constexpr size_t perPage=4;
    Choose choose;
    std::string active;
    std::vector<std::string> keys;
    CCNode* rows=nullptr;
    CCLabelBMFont* counter=nullptr;
    size_t page=0;
    geode::async::TaskHolder<geode::utils::file::PickResult> picker;
    bool picking=false;

    void addAction(char const* text,float x,int w,geode::Button::ButtonCallback callback) {
        auto button=fontButton(text,w,std::move(callback));
        button->setPosition({x,27});
        m_mainLayer->addChild(button);
    }
    void list() {
        keys=imported(fontDir());
        for (auto preset:presets) keys.emplace_back(preset);
        static auto const names=[] {
            auto fonts=installed();
            std::sort(fonts.begin(),fonts.end());
            return fonts;
        }();
        for(auto const& name:names) {
            if (std::none_of(std::begin(presets),std::end(presets),[&](auto p) {
                return p!="Custom" && select(p).name==name;
            })) keys.push_back("system:"+name);
        }
        auto it=std::find(keys.begin(),keys.end(),active);
        showPage(it==keys.end()?0:size_t(it-keys.begin())/perPage);
    }
    void showPage(size_t index) {
        page=index;
        rows->removeAllChildrenWithCleanup(true);
        counter->setString((std::to_string(page+1)+" / "+std::to_string(pages())).c_str());
        Cache samples;
        auto dir=fontDir();
        auto custom=Mod::get()->getSettingValue<std::string_view>("custom-font");
        for(size_t i=page*perPage;i<std::min(keys.size(),(page+1)*perPage);++i) {
            auto const& key=keys[i];
            auto y=192.f-39.f*(i%perPage);
            auto name=fontCaption(156);
            name->setAnchorPoint({0,.5f});
            name->setPosition({19,y});
            name->setText(displayName(key));
            if (key==active) name->setColor(ccc3(125,255,155));
            rows->addChild(name);
            auto face=resolve(key,custom,dir);
            float x=choose ? 197.f : 227.f;
            for(auto cp:std::u32string_view(U"한글 연습용")) {
                if(cp==U' ') { x+=8; continue; }
                auto glyph=makeGlyph(samples,face,cp);
                glyph->setPosition({x,y});
                glyph->setScale(23.f/std::max(1.f,glyph->getContentSize().height));
                rows->addChild(glyph);
                x+=21;
            }
            if (choose) {
                auto button=fontButton("Use",42,[this,key](auto) {
                    choose(key);
                    onClose(nullptr);
                });
                button->setPosition({337,y});
                rows->addChild(button);
            }
        }
    }
    size_t pages() const { return (keys.size()+perPage-1)/perPage; }
    void pick() {
        if (picking) return;
        picking=true;
        namespace file=geode::utils::file;
        file::FilePickOptions options;
#ifdef GEODE_IS_IOS
        options.filters.push_back({"Font files",{"ttf","otf"}});
#else
        options.filters.push_back({"Font files",{"*.ttf","*.otf"}});
#endif
        picker.spawn(file::pick(file::PickMode::OpenFile,std::move(options)),[this](file::PickResult result) {
            picking=false;
            if (!getParent()) return;
            if (!result) {
                FLAlertLayer::create("Font Import","Unable to open the selected file.","OK")->show();
                return;
            }
            if (!result.unwrap()) return;
            try {
                active=importFile(fs::path(result.unwrap()->native()),fontDir());
                list();
            } catch(fs::filesystem_error const&) {
                FLAlertLayer::create("Font Import","Check file permissions and free space, then try again.","OK")->show();
            } catch(std::exception const& e) {
                FLAlertLayer::create("Font Import",e.what(),"OK")->show();
            }
        });
    }
public:
    static void open(std::string current,Choose callback={}) {
        auto p=new FontPicker;
        if (!p->init(380,250)) { delete p; return; }
        p->autorelease();
        p->active=std::move(current);
        p->choose=std::move(callback);
        p->setTitle(p->choose?"Choose Font":"Preview Fonts");
        p->rows=CCNode::create();
        p->m_mainLayer->addChild(p->rows);
        p->counter=CCLabelBMFont::create("1 / 1","bigFont.fnt");
        p->counter->setScale(.38f);
        p->counter->setPosition({190,27});
        p->m_mainLayer->addChild(p->counter);
        p->addAction("Prev",121,49,[p](auto){ p->showPage((p->page+p->pages()-1)%p->pages()); });
        p->addAction("Next",259,49,[p](auto){ p->showPage((p->page+1)%p->pages()); });
        if (p->choose) p->addAction("Import",49,61,[p](auto){ p->pick(); });
        auto hint=CCLabelBMFont::create(p->choose?"Import a TTF or OTF, then press Use and Apply.":"Green marks the saved font. Missing glyphs use fallback.","bigFont.fnt");
        hint->limitLabelWidth(338,.30f,.15f);
        hint->setPosition({190,51});
        p->m_mainLayer->addChild(hint);
        p->list();
        p->show();
    }
};

class FontNode final : public SettingValueNodeV3<FontSetting> {
    geode::Label* caption=nullptr;
    void updateState(CCNode* sender) override {
        SettingValueNodeV3::updateState(sender);
        caption->setText(displayName(getValue()));
    }
public:
    bool setup(std::shared_ptr<FontSetting> value,float width) {
        if (!SettingValueNodeV3::init(value,width)) return false;
        auto menu=getButtonMenu();
        menu->setContentWidth(width*.5f);
        auto button=fontButton("Choose",60,[this](auto) {
            FontPicker::open(getValue(),[self=Ref<FontNode>(this)](std::string key){
                if (self->getParent()) self->setValue(key,nullptr);
            });
        });
        menu->addChildAtPosition(button,Anchor::Right,{-2,0},{1,.5f});
        caption=fontCaption(menu->getContentWidth()-button->getContentWidth()-10);
        menu->addChildAtPosition(caption,Anchor::Left,{0,0},{0,.5f});
        updateState(nullptr);
        return true;
    }
};
inline SettingNodeV3* FontSetting::createNode(float width) {
    auto node=new FontNode;
    if (!node->setup(std::static_pointer_cast<FontSetting>(shared_from_this()),width)) {
        delete node;
        return nullptr;
    }
    node->autorelease();
    return node;
}
}
