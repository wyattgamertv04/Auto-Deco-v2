#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/NineSlice.hpp>
#include <Geode/ui/TextInput.hpp>
#include <functional>
#include "DecoPlanner.hpp"
#include "WGAI.hpp"

class AutoDecoPopup : public geode::Popup, public LevelDownloadDelegate {
public:
    static AutoDecoPopup* create(LevelEditorLayer* editor);

protected:
    ~AutoDecoPopup() override;
    bool init(LevelEditorLayer* editor);

private:
    void levelDownloadFinished(GJGameLevel* level) override;
    void levelDownloadFailed(int response) override;
    void stopListening();

    cocos2d::CCNode* makeCard(Style style, char const* hint);
    CCMenuItemSpriteExtra* addButton(
        char const* text, cocos2d::SEL_MenuHandler handler, float x, float y
    );

    void onTab(cocos2d::CCObject* sender);
    void onCard(cocos2d::CCObject* sender);
    void onPreview(cocos2d::CCObject*);
    void onDecorate(cocos2d::CCObject*);
    void onSend(cocos2d::CCObject*);
    void onPlace(cocos2d::CCObject*);
    void onUndo(cocos2d::CCObject*);

    void showTab(int tab);
    void onKeepDeco(cocos2d::CCObject*);
    void onCopyLayout(cocos2d::CCObject*);
    void onRemixLayout(cocos2d::CCObject*);
    void buildLayout(bool remix);
    // Downloads the reference level if needed, then runs the next step.
    void withReference(std::function<void()> next);
    // Fills anchors from the selection, or warns and returns false.
    bool readSelection(std::vector<DecoAnchor>& anchors);
    std::vector<DecoOp> presetPlan(std::vector<DecoAnchor> const& anchors);
    void confirmPlace(std::vector<DecoOp> ops);
    void say(std::string const& line);
    void setStatus(std::string const& text);

    LevelEditorLayer* m_editor = nullptr;
    Style m_style = Style::Glow;
    bool m_busy = false;
    bool m_canUndo = false;

    std::vector<cocos2d::CCNode*> m_styleNodes;
    std::vector<cocos2d::CCNode*> m_aiNodes;
    std::vector<cocos2d::CCNode*> m_layoutNodes;
    CCMenuItemSpriteExtra* m_layoutTab = nullptr;
    ButtonSprite* m_keepSprite = nullptr;
    bool m_keepDeco = false;
    std::string m_referenceData;
    std::vector<geode::NineSlice*> m_cards;
    CCMenuItemSpriteExtra* m_styleTab = nullptr;
    CCMenuItemSpriteExtra* m_aiTab = nullptr;
    geode::TextInput* m_levelID = nullptr;
    geode::TextInput* m_prompt = nullptr;
    cocos2d::CCLabelBMFont* m_chat = nullptr;
    cocos2d::CCLabelBMFont* m_status = nullptr;

    std::vector<std::string> m_lines;
    std::vector<DecoOp> m_pending;

    int m_wantedID = 0;
    int m_referenceID = 0;
    std::vector<int> m_referenceIDs;
    std::function<void()> m_afterDownload;
    // What WGAI has understood so far, so follow-ups build on it.
    WGAI::Brief m_brief;
    bool m_hasBrief = false;
};
