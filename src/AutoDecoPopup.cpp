#include "AutoDecoPopup.hpp"
#include "ApplyDeco.hpp"
#include "Layout.hpp"
#include "ReferenceStyle.hpp"

using namespace geode::prelude;

AutoDecoPopup* AutoDecoPopup::create(LevelEditorLayer* editor) {
    auto popup = new AutoDecoPopup();
    if (popup->init(editor)) {
        popup->autorelease();
        return popup;
    }
    delete popup;
    return nullptr;
}

AutoDecoPopup::~AutoDecoPopup() {
    this->stopListening();
}

// --- Layout ---

CCNode* AutoDecoPopup::makeCard(Style style, char const* hint) {
    auto card = NineSlice::create("square02b_001.png");
    card->setContentSize({ 180.f, 52.f });

    auto name = CCLabelBMFont::create(DecoPlanner::styleName(style), "goldFont.fnt");
    name->limitLabelWidth(165.f, 0.6f, 0.1f);
    card->addChildAtPosition(name, geode::Anchor::Center, ccp(0, 9));

    auto text = CCLabelBMFont::create(hint, "chatFont.fnt");
    text->limitLabelWidth(165.f, 0.6f, 0.1f);
    card->addChildAtPosition(text, geode::Anchor::Center, ccp(0, -12));

    m_cards.push_back(card);
    return card;
}

CCMenuItemSpriteExtra* AutoDecoPopup::addButton(
    char const* text, SEL_MenuHandler handler, float x, float y
) {
    auto sprite = ButtonSprite::create(text);
    sprite->setScale(0.7f);
    auto button = CCMenuItemSpriteExtra::create(sprite, this, handler);
    m_buttonMenu->addChildAtPosition(button, geode::Anchor::Center, ccp(x, y));
    return button;
}

bool AutoDecoPopup::init(LevelEditorLayer* editor) {
    if (!Popup::init(420.f, 290.f)) return false;
    m_editor = editor;
    this->setTitle("Auto Deco");

    m_styleTab = this->addButton("Styles", menu_selector(AutoDecoPopup::onTab), -115, 95);
    m_styleTab->setTag(0);
    m_aiTab = this->addButton("WGAI", menu_selector(AutoDecoPopup::onTab), 0, 95);
    m_aiTab->setTag(1);
    m_layoutTab = this->addButton("Layout", menu_selector(AutoDecoPopup::onTab), 115, 95);
    m_layoutTab->setTag(2);

    // Styles tab
    char const* hints[kStyleCount] = {
        "Light above each object",
        "A few small accents",
        "Panels with accents",
        "Plates behind your layout",
    };
    for (int i = 0; i < kStyleCount; ++i) {
        auto card = CCMenuItemSpriteExtra::create(
            this->makeCard(static_cast<Style>(i), hints[i]), this,
            menu_selector(AutoDecoPopup::onCard)
        );
        card->setTag(i);
        float x = i % 2 == 0 ? -95.f : 95.f;
        float y = i < 2 ? 46.f : -12.f;
        m_buttonMenu->addChildAtPosition(card, geode::Anchor::Center, ccp(x, y));
        m_styleNodes.push_back(card);
    }

    m_levelID = TextInput::create(260.f, "Reference Level ID (optional)");
    m_levelID->setCommonFilter(CommonFilter::Uint);
    m_levelID->setMaxCharCount(10);
    m_mainLayer->addChildAtPosition(m_levelID, geode::Anchor::Center, ccp(0, -57));
    m_styleNodes.push_back(m_levelID);

    m_styleNodes.push_back(this->addButton(
        "Preview", menu_selector(AutoDecoPopup::onPreview), -70, -96));
    m_styleNodes.push_back(this->addButton(
        "Decorate", menu_selector(AutoDecoPopup::onDecorate), 70, -96));

    // AI tab
    auto chatBox = NineSlice::create("square02b_001.png");
    chatBox->setContentSize({ 380.f, 118.f });
    chatBox->setColor({ 0, 0, 0 });
    chatBox->setOpacity(90);
    m_mainLayer->addChildAtPosition(chatBox, geode::Anchor::Center, ccp(0, 16));
    m_aiNodes.push_back(chatBox);

    m_chat = CCLabelBMFont::create("", "chatFont.fnt", 500.f, kCCTextAlignmentLeft);
    m_chat->setAnchorPoint({ 0.f, 1.f });
    m_mainLayer->addChildAtPosition(m_chat, geode::Anchor::Center, ccp(-180, 68));
    m_aiNodes.push_back(m_chat);

    m_prompt = TextInput::create(370.f, "Describe the look you want", "chatFont.fnt");
    m_prompt->setCommonFilter(CommonFilter::Any);
    m_prompt->setMaxCharCount(200);
    m_mainLayer->addChildAtPosition(m_prompt, geode::Anchor::Center, ccp(0, -60));
    m_aiNodes.push_back(m_prompt);

    m_aiNodes.push_back(this->addButton(
        "Send", menu_selector(AutoDecoPopup::onSend), -110, -96));
    m_aiNodes.push_back(this->addButton(
        "Place", menu_selector(AutoDecoPopup::onPlace), 0, -96));
    m_aiNodes.push_back(this->addButton(
        "Undo", menu_selector(AutoDecoPopup::onUndo), 110, -96));

    // Layout tab
    auto info = CCLabelBMFont::create(
        "Enter a Level ID below.\nUse an empty level.", "bigFont.fnt",
        600.f, kCCTextAlignmentCenter);
    info->setScale(0.45f);
    m_mainLayer->addChildAtPosition(info, geode::Anchor::Center, ccp(0, 40));
    m_layoutNodes.push_back(info);

    m_keepSprite = ButtonSprite::create("Deco: off");
    auto keep = CCMenuItemSpriteExtra::create(
        m_keepSprite, this, menu_selector(AutoDecoPopup::onKeepDeco));
    m_buttonMenu->addChildAtPosition(keep, geode::Anchor::Center, ccp(0, -12));
    m_layoutNodes.push_back(keep);

    m_layoutNodes.push_back(this->addButton(
        "Copy", menu_selector(AutoDecoPopup::onCopyLayout), -110, -96));
    m_layoutNodes.push_back(this->addButton(
        "Remix", menu_selector(AutoDecoPopup::onRemixLayout), 0, -96));
    m_layoutNodes.push_back(this->addButton(
        "Undo", menu_selector(AutoDecoPopup::onUndo), 110, -96));

    m_status = CCLabelBMFont::create("", "bigFont.fnt");
    m_mainLayer->addChildAtPosition(m_status, geode::Anchor::Center, ccp(0, -125));

    this->say("WGAI: Select objects, then tell me the look you want.");
    this->setStatus("Use a copy of your level.");
    m_cards[0]->setColor({ 80, 200, 80 });
    for (std::size_t i = 1; i < m_cards.size(); ++i) m_cards[i]->setColor({ 40, 70, 130 });
    this->showTab(0);
    return true;
}

void AutoDecoPopup::showTab(int tab) {
    for (auto node : m_styleNodes) node->setVisible(tab == 0);
    for (auto node : m_aiNodes) node->setVisible(tab == 1);
    for (auto node : m_layoutNodes) node->setVisible(tab == 2);
    // The Level ID box is shared by the Styles and Layout tabs.
    m_levelID->setVisible(tab != 1);
    m_levelID->setEnabled(tab != 1);
    m_prompt->setEnabled(tab == 1);
    m_styleTab->setOpacity(tab == 0 ? 255 : 120);
    m_aiTab->setOpacity(tab == 1 ? 255 : 120);
    m_layoutTab->setOpacity(tab == 2 ? 255 : 120);
}

void AutoDecoPopup::setStatus(std::string const& text) {
    m_status->setString(text.c_str());
    m_status->limitLabelWidth(390.f, 0.4f, 0.1f);
}

void AutoDecoPopup::say(std::string const& line) {
    m_lines.push_back(line);
    if (m_lines.size() > 4) m_lines.erase(m_lines.begin());

    std::string all;
    for (auto const& entry : m_lines) all += entry + "\n";
    m_chat->setString(all.c_str());

    // Shrink long histories so they stay inside the box.
    float height = m_chat->getContentSize().height;
    m_chat->setScale(height > 0 ? std::min(0.7f, 108.f / height) : 0.7f);
}

// --- Shared steps ---

void AutoDecoPopup::stopListening() {
    auto manager = GameLevelManager::get();
    if (manager->m_levelDownloadDelegate == this) {
        manager->m_levelDownloadDelegate = nullptr;
    }
}

void AutoDecoPopup::withReference(std::function<void()> next) {
    auto id = utils::numFromString<int>(m_levelID->getString()).unwrapOr(0);
    if (id <= 0) {
        m_referenceID = 0;
        m_referenceIDs.clear();
    }
    if (id <= 0 || id == m_referenceID) {
        next();
        return;
    }

    m_busy = true;
    m_wantedID = id;
    m_afterDownload = std::move(next);
    this->setStatus("Downloading level...");
    auto manager = GameLevelManager::get();
    manager->m_levelDownloadDelegate = this;
    // TODO: verify arguments: id, gauntletLevel, dailyID
    manager->downloadLevel(id, false, 0);
}

void AutoDecoPopup::levelDownloadFinished(GJGameLevel* level) {
    if (!level || level->m_levelID.value() != m_wantedID) return;
    this->stopListening();
    m_busy = false;

    std::string data = level->m_levelString;
    // Downloaded level strings are compressed.
    if (!data.starts_with("k")) {
        data = cocos2d::ZipUtils::decompressString(data, false, 0);
    }

    // TODO: verify that this check finds the decoration objects.
    auto ids = ReferenceStyle::topDecoIDs(data, [](int objectID) {
        auto object = GameObject::createWithKey(objectID);
        return object && object->m_objectType == GameObjectType::Decoration;
    });
    m_referenceID = m_wantedID;
    m_referenceIDs = ids;
    m_referenceData = data;
    if (ids.empty()) {
        // Report what was read, then carry on with the default pieces.
        auto all = ReferenceStyle::topDecoIDs(data, [](int) { return true; }, 100000);
        std::string sample;
        for (std::size_t i = 0; i < all.size() && i < 3; ++i) {
            auto object = GameObject::createWithKey(all[i]);
            sample += fmt::format(
                " {}:{}", all[i],
                object ? static_cast<int>(object->m_objectType) : -1);
        }
        this->say(fmt::format(
            "WGAI: No deco read from that level, using my own. Code {}{}",
            all.size(), sample));
        this->setStatus("Reference not used.");
    }
    else {
        this->setStatus("Reference level loaded.");
    }
    if (m_afterDownload) m_afterDownload();
}

void AutoDecoPopup::levelDownloadFailed(int response) {
    this->stopListening();
    m_busy = false;
    log::warn("Level download failed: {}", response);
    this->setStatus("Could not download that level. Check the ID.");
}

bool AutoDecoPopup::readSelection(std::vector<DecoAnchor>& anchors) {
    anchors = ApplyDeco::selectedAnchors(m_editor);
    if (!anchors.empty()) return true;
    FLAlertLayer::create("Auto Deco", "Select some objects first.", "OK")->show();
    return false;
}

std::vector<DecoOp> AutoDecoPopup::presetPlan(std::vector<DecoAnchor> const& anchors) {
    auto max = static_cast<std::size_t>(Mod::get()->getSettingValue<int64_t>("max-objects"));
    return DecoPlanner::plan(anchors, m_style, static_cast<std::uint32_t>(m_referenceID), max);
}

void AutoDecoPopup::confirmPlace(std::vector<DecoOp> ops) {
    if (ops.empty()) {
        this->setStatus("Nothing to place.");
        return;
    }
    createQuickPopup(
        "Auto Deco", fmt::format("Add {} objects to this level?", ops.size()),
        "Cancel", "Place",
        [this, ops](auto, bool place) {
            if (!place) return;
            auto count = ApplyDeco::apply(m_editor, ops, m_referenceIDs);
            m_canUndo = count > 0;
            m_pending.clear();
            this->setStatus(fmt::format("Added {} objects.", count));
        }
    );
}

// --- Buttons ---

void AutoDecoPopup::onTab(CCObject* sender) {
    this->showTab(sender->getTag());
}

void AutoDecoPopup::onCard(CCObject* sender) {
    auto index = sender->getTag();
    m_style = static_cast<Style>(index);
    for (std::size_t i = 0; i < m_cards.size(); ++i) {
        bool chosen = static_cast<int>(i) == index;
        m_cards[i]->setColor(chosen ? ccColor3B{ 80, 200, 80 } : ccColor3B{ 40, 70, 130 });
    }
}

void AutoDecoPopup::onPreview(CCObject*) {
    if (m_busy) return;
    this->withReference([this] {
        std::vector<DecoAnchor> anchors;
        if (!this->readSelection(anchors)) return;
        auto count = this->presetPlan(anchors).size();
        this->setStatus(fmt::format("Would add {} objects.", count));
    });
}

void AutoDecoPopup::onDecorate(CCObject*) {
    if (m_busy) return;
    this->withReference([this] {
        std::vector<DecoAnchor> anchors;
        if (!this->readSelection(anchors)) return;
        this->confirmPlace(this->presetPlan(anchors));
    });
}

void AutoDecoPopup::onSend(CCObject*) {
    if (m_busy) return;
    std::string prompt = m_prompt->getString();
    if (prompt.empty()) return;

    this->withReference([this, prompt] {
        std::vector<DecoAnchor> anchors;
        if (!this->readSelection(anchors)) return;

        auto brief = m_brief;
        if (!m_hasBrief) brief.style = m_style;
        m_prompt->setString("");
        this->say("You: " + prompt);
        if (!WGAI::read(prompt, brief)) {
            this->say("WGAI: Try glow, clean, tech, dark, bubbles, more, less, bigger or higher.");
            return;
        }
        m_brief = brief;
        m_hasBrief = true;

        auto max = static_cast<std::size_t>(Mod::get()->getSettingValue<int64_t>("max-objects"));
        m_pending = WGAI::plan(anchors, brief, static_cast<std::uint32_t>(m_referenceID), max);
        this->say(fmt::format(
            "WGAI: {}. {} objects ready, press Place.",
            WGAI::describe(brief), m_pending.size()));
    });
}

void AutoDecoPopup::onPlace(CCObject*) {
    if (!m_busy) this->confirmPlace(m_pending);
}

void AutoDecoPopup::onUndo(CCObject*) {
    if (!m_canUndo || !m_editor->m_editorUI) {
        this->setStatus("Nothing from Auto Deco to undo.");
        return;
    }
    // TODO: verify this removes the whole batch.
    m_editor->m_editorUI->undoLastAction(nullptr);
    m_canUndo = false;
    this->setStatus("Undone.");
}

void AutoDecoPopup::onKeepDeco(CCObject*) {
    m_keepDeco = !m_keepDeco;
    m_keepSprite->setString(m_keepDeco ? "Deco: on" : "Deco: off");
}

void AutoDecoPopup::onCopyLayout(CCObject*) {
    this->buildLayout(false);
}

void AutoDecoPopup::onRemixLayout(CCObject*) {
    this->buildLayout(true);
}

void AutoDecoPopup::buildLayout(bool remix) {
    if (m_busy) return;
    if (utils::numFromString<int>(m_levelID->getString()).unwrapOr(0) <= 0) {
        this->setStatus("Enter a Level ID first.");
        return;
    }
    this->withReference([this, remix] {
        constexpr std::size_t kMax = 40000;
        auto isSolidOrHazard = [](int id) {
            auto object = GameObject::createWithKey(id);
            if (!object) return false;
            auto type = object->m_objectType;
            return type == GameObjectType::Solid || type == GameObjectType::Hazard
                || type == GameObjectType::Slope;
        };
        auto result = remix
            ? LayoutGen::remix(m_referenceData, static_cast<std::uint32_t>(m_referenceID), kMax)
            : LayoutGen::copy(m_referenceData, m_keepDeco, isSolidOrHazard, kMax);
        if (result.kept == 0) {
            this->setStatus(fmt::format("Nothing to place. Read {} objects.", result.total));
            return;
        }
        createQuickPopup(
            "Auto Deco",
            fmt::format("Place {} objects (level has {})?", result.kept, result.total),
            "Cancel", "Place",
            [this, objects = result.objects](auto, bool place) {
                if (!place) return;
                auto created = m_editor->createObjectsFromString(objects, false, false);
                m_editor->m_editorUI->updateButtons();
                auto count = created ? created->count() : 0;
                m_canUndo = count > 0;
                this->setStatus(fmt::format("Added {} objects.", count));
            }
        );
    });
}
