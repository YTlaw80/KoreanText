#pragma once
#include <Geode/ui/GeodeUI.hpp>
#include <Geode/ui/MDTextArea.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include "system-label.hpp"
#include <algorithm>

namespace kt {
class DescriptionFont final : public CCNode {
    static bool hangul(std::string_view s) {
        for(size_t i=0;i+2<s.size();++i) {
            auto c=static_cast<unsigned char>(s[i]);
            if(c<0xea || c>0xed) continue;
            auto b=static_cast<unsigned char>(s[i+1]);
            auto d=static_cast<unsigned char>(s[i+2]);
            if((b&0xc0)!=0x80 || (d&0xc0)!=0x80) continue;
            auto cp=((c&15)<<12)|((b&63)<<6)|(d&63);
            if(cp>=0xac00 && cp<=0xd7a3) return true;
        }
        return false;
    }

    static void layout(geode::MDTextArea* area) {
        auto scroll=area->getScrollLayer();
        if(!scroll || !scroll->m_contentLayer) return;
        auto content=scroll->m_contentLayer;
        auto text=std::string(area->getText().view());
        auto start=text.find("# 한국어");
        if(start==std::string::npos) return;

        // Geode positions inline code backgrounds before glyph substitution.
        // Use bold for these filenames so the highlight cannot drift on wrap.
        for(auto pos=text.find('`',start);pos!=std::string::npos;pos=text.find('`',pos+2))
            text.replace(pos,1,"**");
        for(auto pos=text.find("→");pos!=std::string::npos;pos=text.find("→",pos+1))
            text.replace(pos,3,">");
        if(text!=area->getText().view()) area->setText(std::move(text));

        // Markdown headings, paragraphs and list items use top anchors.
        // Work upwards so a longer paragraph lifts its own top and all earlier
        // rows. Keep list markers that share its baseline on the same row.
        std::vector<CCNode*> rows;
        for(auto child:CCArrayExt<CCNode*>(content->getChildren())) rows.push_back(child);
        std::sort(rows.begin(),rows.end(),[](auto a,auto b){return a->getPositionY()<b->getPositionY();});
        float extra=0;
        for(size_t i=0;i<rows.size();) {
            size_t end=i+1;
            while(end<rows.size() && rows[end]->getPositionY()==rows[i]->getPositionY()) ++end;
            for(size_t k=i;k<end;++k) {
                auto label=typeinfo_cast<geode::Label*>(rows[k]);
                if(!label || !hangul(label->getText().view())) continue;
                float before=label->getScaledContentHeight();
                if(attach(label)) extra+=label->getScaledContentHeight()-before;
            }
            for(;i<end;++i) rows[i]->setPositionY(rows[i]->getPositionY()+extra);
        }
        content->setContentHeight(content->getContentHeight()+extra);
        area->scrollToTop();
    }
public:
    void update(float) override {
        auto area=static_cast<geode::MDTextArea*>(getParent());
        // FetchTextArea receives the Markdown asynchronously, once per popup.
        if(area->getText().view().empty()) return;
        unscheduleUpdate();
        layout(area);
    }
    static void listen() {
        geode::ModPopupUIEvent().listen([](FLAlertLayer* popup,std::string_view id,std::optional<Mod*>) {
            if(id=="ytlaw80.korean_text" || id=="ytlaw80.korean_patch" || id=="ytlaw80.multi_profile") {
                auto page=popup->getChildByIDRecursive("description-container");
                auto area=page ? typeinfo_cast<geode::MDTextArea*>(page->getChildByID("textarea")) : nullptr;
                if(area && !area->getChildByID("description-font"_spr)) {
                    auto node=new DescriptionFont();
                    if(node->init()) {
                        node->setID("description-font"_spr);
                        area->addChild(node);
                        node->scheduleUpdate();
                    }
                    node->release();
                }
            }
            return geode::ListenerResult::Propagate;
        }).leak();
    }
};
}
