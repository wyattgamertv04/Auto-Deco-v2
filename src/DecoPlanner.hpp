#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

// No Geode or GD code here, so this file can be tested on its own.

enum class Style { Glow, Minimal, Tech, Backing };
constexpr int kStyleCount = 4;

// The only kinds of decoration that can ever be placed.
enum class DecoKind { Glow, Accent, Panel, Backing };

struct DecoAnchor { float x; float y; };

struct DecoOp {
    DecoKind kind;
    float x;
    float y;
    float scale;
};

struct DecoPlanner {
    static const char* styleName(Style style);
    static std::vector<DecoOp> plan(
        std::vector<DecoAnchor> const& anchors, Style style,
        std::uint32_t seed, std::size_t maxObjects
    );
};
