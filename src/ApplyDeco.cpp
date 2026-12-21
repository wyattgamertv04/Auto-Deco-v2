#include "ApplyDeco.hpp"

using namespace geode::prelude;

namespace {
    // TODO: verify these object IDs in game and swap in the pieces you like.
    int objectID(DecoKind kind) {
        switch (kind) {
            case DecoKind::Glow: return 1887;
            case DecoKind::Accent: return 1764;
            case DecoKind::Panel: return 211;
            case DecoKind::Backing: return 211;
        }
        return 211;
    }

    // TODO: verify. Saved object strings are offset from editor positions by
    // the ground height. If deco lands 3 blocks too high or low, change this.
    constexpr float kYOffset = 90.f;
}

std::vector<DecoAnchor> ApplyDeco::selectedAnchors(LevelEditorLayer* editor) {
    std::vector<DecoAnchor> anchors;
    if (!editor || !editor->m_editorUI) return anchors;

    auto selected = editor->m_editorUI->getSelectedObjects();
    if (!selected) return anchors;

    for (auto object : CCArrayExt<GameObject*>(selected)) {
        anchors.push_back({object->getPositionX(), object->getPositionY()});
    }
    return anchors;
}

std::size_t ApplyDeco::apply(
    LevelEditorLayer* editor, std::vector<DecoOp> const& ops,
    std::vector<int> const& referenceIDs
) {
    if (!editor || ops.empty()) return 0;

    auto channel = Mod::get()->getSettingValue<int64_t>("color-channel");

    // TODO: verify these object-string keys:
    // 1 id, 2 x, 3 y, 21 color channel, 24 Z layer (-1 = B1), 32 scale
    std::string objects;
    for (auto const& op : ops) {
        auto slot = static_cast<std::size_t>(op.kind);
        int id = referenceIDs.empty()
            ? objectID(op.kind)
            : referenceIDs[slot % referenceIDs.size()];
        objects += fmt::format(
            "1,{},2,{},3,{},21,{},24,-1,32,{};",
            id, op.x, op.y - kYOffset, channel, op.scale
        );
    }

    // Arguments: string, noUndo = false (keep undo), noLimit = false.
    // TODO: verify that one Undo press removes the whole batch.
    auto created = editor->createObjectsFromString(objects, false, false);
    editor->m_editorUI->updateButtons();
    return created ? created->count() : 0;
}
