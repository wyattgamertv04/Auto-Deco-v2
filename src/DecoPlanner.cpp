#include "DecoPlanner.hpp"

namespace {
    // Same seed and index always give the same number.
    std::uint32_t mix(std::uint32_t seed, std::size_t index) {
        std::uint32_t v = seed ^ (static_cast<std::uint32_t>(index) * 2654435761u);
        v ^= v >> 16;
        v *= 2246822519u;
        v ^= v >> 13;
        return v;
    }
}

const char* DecoPlanner::styleName(Style style) {
    switch (style) {
        case Style::Glow: return "Glow";
        case Style::Minimal: return "Minimal";
        case Style::Tech: return "Tech";
        case Style::Backing: return "Layout Backing";
    }
    return "Glow";
}

std::vector<DecoOp> DecoPlanner::plan(
    std::vector<DecoAnchor> const& anchors, Style style,
    std::uint32_t seed, std::size_t maxObjects
) {
    std::vector<DecoOp> ops;
    auto add = [&](DecoKind kind, float x, float y, float scale) {
        if (ops.size() < maxObjects) ops.push_back({kind, x, y, scale});
    };

    for (std::size_t i = 0; i < anchors.size() && ops.size() < maxObjects; ++i) {
        auto [x, y] = anchors[i];
        auto r = mix(seed, i);
        switch (style) {
            case Style::Glow:
                add(DecoKind::Glow, x, y + 30.f, 1.f);
                break;
            case Style::Minimal:
                if (r % 3 == 0) add(DecoKind::Accent, x, y, 0.5f);
                break;
            case Style::Tech:
                add(DecoKind::Panel, x, y, 1.f);
                if (r % 4 == 0) add(DecoKind::Accent, x, y + 30.f, 0.75f);
                break;
            case Style::Backing:
                add(DecoKind::Backing, x, y, 1.f);
                break;
        }
    }
    return ops;
}
