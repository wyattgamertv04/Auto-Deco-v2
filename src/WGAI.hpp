#pragma once

#include <string>
#include <vector>
#include "DecoPlanner.hpp"

// WyattGamerAI: a built-in, offline assistant that turns words into a deco plan.
// No Geode or GD code here, so this file can be tested on its own.
namespace WGAI {
    struct Brief {
        Style style = Style::Glow;
        float density = 1.f;   // 0.25 to 2
        float scale = 1.f;     // 0.5 to 2
        float lift = 0.f;      // vertical shift in units
        bool scatter = false;  // spread pieces around, like bubbles
    };

    // Updates the brief from the prompt. Returns false if no word was known.
    bool read(std::string const& prompt, Brief& brief);
    std::string describe(Brief const& brief);
    std::vector<DecoOp> plan(
        std::vector<DecoAnchor> const& anchors, Brief const& brief,
        std::uint32_t seed, std::size_t maxObjects
    );
}
