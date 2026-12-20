#pragma once
#include <Geode/ui/GeodeUI.hpp>
#include <Geode/ui/MDTextArea.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/ui/NineSlice.hpp>
#include "system-label.hpp"
#include "document-text.hpp"
#include <algorithm>

namespace kt {
class DescriptionFont final : public CCNode {
    bool ownFormatting=false;
    bool sawDescription=false;
    bool sawChangelog=false;

    // ModItemUIEvent also fires when the layout or download state changes.
    // Only the short mod.json description sits inside the info panel's NineSlice.
    static void applySummary(CCNode* item) {
        auto info=item->getChildByID("info-container");
        if(!info) return;
        auto box=info->getChildByType<geode::NineSlice>();
        auto label=box ? box->getChildByType<geode::Label>() : nullptr;
        if(label && docs::hangul(label->getText().view()) && !label->getEmojiRegistry().contains(U"한") && fontReady())
            attachDocument(label);
    }

    // Reuse a shared registry without changing the game's default emoji table.
    static bool attachDocument(geode::Label* label) {
        auto previous=label->getEmojiRegistry();
        if(previous.contains(U"한")) return false;
        auto const& vanilla=geode::EmojiRegistry::vanillaEmojis();
        if(previous.getSequences().data()==vanilla.getSequences().data()) {
            // Insert sorted Hangul keys after the much smaller emoji table.
            static auto const combined=[] {
                auto result=geode::EmojiRegistry::vanillaEmojis().clone();
                result.merge(registry());
                return result;
            }();
            label->setEmojiRegistry(combined);
        } else if(previous.empty()) {
            label->setEmojiRegistry(registry());
        } else {
            auto combined=registry().clone();
            combined.merge(previous);
            label->setEmojiRegistry(combined);
        }
        label->setUseColoredNodes(true);
        return true;
    }

    void layout(geode::MDTextArea* area) {
        auto scroll=area->getScrollLayer();
        if(!scroll || !scroll->m_contentLayer) return;
        auto content=scroll->m_contentLayer;
        auto source=area->getText().view();
        // Resolve the selected file and test its font once per document.
        if(!docs::hangul(source) || !fontReady()) return;
        if(ownFormatting && (source.find('`')!=source.npos || source.find("→")!=source.npos)) {
            std::string text(source);
            docs::prepareOwnMarkdown(text);
            if(text!=source) area->setText(std::move(text));
        }

        // Markdown headings, paragraphs and list items use top anchors.
        // Work upwards so a longer paragraph lifts its own top and all earlier
        // rows. Keep list markers that share its baseline on the same row.
        std::vector<CCNode*> rows;
        rows.reserve(content->getChildrenCount());
        for(auto child:CCArrayExt<CCNode*>(content->getChildren())) rows.push_back(child);
        std::sort(rows.begin(),rows.end(),[](auto a,auto b){return a->getPositionY()<b->getPositionY();});
        float extra=0;
        for(size_t i=0;i<rows.size();) {
            size_t end=i+1;
            while(end<rows.size() && rows[end]->getPositionY()==rows[i]->getPositionY()) ++end;
            for(size_t k=i;k<end;++k) {
                auto label=typeinfo_cast<geode::Label*>(rows[k]);
                if(!label || !docs::hangul(label->getText().view())) continue;
                float before=label->getScaledContentHeight();
                if(attachDocument(label)) extra+=label->getScaledContentHeight()-before;
            }
            for(;i<end;++i) rows[i]->setPositionY(rows[i]->getPositionY()+extra);
        }
        content->setContentHeight(content->getContentHeight()+extra);
        area->scrollToTop();
    }
    // Geode creates a tab on first click without sending ModPopupUIEvent.
    // Only the active page is attached. Wait for its async fetch, and mark
    // the cached area so revisiting it never resets scrolling or row heights.
    void checkPage(float) {
        auto column=getParent();
        if(!column) return;
        auto page=column->getChildByID("description-container");
        bool description=page!=nullptr;
        if(!page) page=column->getChildByID("changelog-container");
        if(!page) return;
        if(page->getChildByID("document-ready"_spr)) return;
        auto area=typeinfo_cast<geode::MDTextArea*>(page->getChildByID("textarea"));
        if(!area || area->getText().view().empty()) return;
        layout(area);
        auto marker=CCNode::create();
        marker->setID("document-ready"_spr);
        page->addChild(marker);
        if(description) sawDescription=true;
        else sawChangelog=true;
        if(sawDescription && sawChangelog) removeFromParent();
    }
public:
    static void listen() {
        geode::ModItemUIEvent().listen([](CCNode* item,std::string_view,std::optional<Mod*>) {
            applySummary(item);
            return geode::ListenerResult::Propagate;
        }).leak();
        geode::ModPopupUIEvent().listen([](FLAlertLayer* popup,std::string_view id,std::optional<Mod*>) {
            auto column=popup->getChildByIDRecursive("right-column");
            if(column && !column->getChildByID("description-font"_spr)) {
                auto page=column->getChildByID("description-container");
                if(!page) page=column->getChildByID("changelog-container");
                if(page && page->getChildByID("document-ready"_spr))
                    return geode::ListenerResult::Propagate;
                auto node=new DescriptionFont();
                if(node->init()) {
                    // All mods get Hangul detection. Only our documents opt in
                    // to the legacy inline code and arrow formatting workaround.
                    node->ownFormatting=id.starts_with("ytlaw80.");
                    node->setID("description-font"_spr);
                    column->addChild(node);
                    node->schedule(schedule_selector(DescriptionFont::checkPage),.05f);
                }
                node->release();
            }
            return geode::ListenerResult::Propagate;
        }).leak();
    }
};
}
