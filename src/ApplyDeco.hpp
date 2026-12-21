#pragma once

#include <Geode/Geode.hpp>
#include "DecoPlanner.hpp"

namespace ApplyDeco {
    // Positions of the objects currently selected in the editor.
    std::vector<DecoAnchor> selectedAnchors(LevelEditorLayer* editor);
    // Places the objects as one batch and returns how many were created.
    // referenceIDs replace the default pieces when a reference level is used.
    std::size_t apply(
        LevelEditorLayer* editor, std::vector<DecoOp> const& ops,
        std::vector<int> const& referenceIDs
    );
}
