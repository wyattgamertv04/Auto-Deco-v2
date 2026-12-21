#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/ui/BasedButtonSprite.hpp>
#include "AutoDecoPopup.hpp"

using namespace geode::prelude;

class $modify(AutoDecoEditorUI, EditorUI) {
    bool init(LevelEditorLayer* editor) {
        if (!EditorUI::init(editor)) return false;

        // TODO: verify the button fits in this menu on your screen.
        auto menu = this->getChildByID("undo-menu");
        if (!menu) {
            log::warn("undo-menu not found, Auto Deco button not added");
            return true;
        }

        auto label = CCLabelBMFont::create("Deco", "bigFont.fnt");
        auto sprite = EditorButtonSprite::create(label, EditorBaseColor::Green);
        // TODO: adjust so it matches the size of the Undo button.
        sprite->setScale(0.8f);
        auto button = CCMenuItemSpriteExtra::create(
            sprite, this, menu_selector(AutoDecoEditorUI::onAutoDeco)
        );
        button->setID("auto-deco-button"_spr);
        menu->addChild(button);
        menu->updateLayout();
        return true;
    }

    void onAutoDeco(CCObject*) {
        AutoDecoPopup::create(m_editorLayer)->show();
    }
};
