#include "WGAI.hpp"

#include <algorithm>
#include <cctype>
#include <initializer_list>
#include <set>

namespace {
    std::set<std::string> words(std::string const& text) {
        std::set<std::string> out;
        std::string word;
        for (unsigned char c : text + " ") {
            if (std::isalpha(c)) word += static_cast<char>(std::tolower(c));
            else if (!word.empty()) {
                out.insert(word);
                word.clear();
            }
        }
        return out;
    }
}

bool WGAI::read(std::string const& prompt, Brief& brief) {
    auto said = words(prompt);
    bool known = false;
    auto has = [&](std::initializer_list<char const*> list) {
        for (auto word : list) {
            if (said.count(word)) return known = true;
        }
        return false;
    };

    if (has({"glow", "glowing", "light", "lights", "neon", "bright"})) brief.style = Style::Glow;
    if (has({"minimal", "clean", "simple", "subtle"})) brief.style = Style::Minimal;
    if (has({"tech", "mechanical", "industrial", "city", "factory"})) brief.style = Style::Tech;
    if (has({"backing", "background", "plates", "dark", "solid"})) brief.style = Style::Backing;
    if (has({"bubble", "bubbles", "water", "underwater", "ocean", "space", "stars", "particles"})) {
        brief.style = Style::Minimal;
        brief.scatter = true;
        brief.density = 1.5f;
    }
    if (has({"neat", "aligned"})) brief.scatter = false;

    if (has({"more", "dense", "lots", "busy"})) brief.density += 0.5f;
    if (has({"less", "fewer", "sparse"})) brief.density -= 0.5f;
    if (has({"big", "bigger", "large", "huge"})) brief.scale *= 1.3f;
    if (has({"small", "smaller", "tiny"})) brief.scale *= 0.75f;
    if (has({"higher", "above", "up"})) brief.lift += 30.f;
    if (has({"lower", "below", "down"})) brief.lift -= 30.f;

    brief.density = std::clamp(brief.density, 0.25f, 2.f);
    brief.scale = std::clamp(brief.scale, 0.5f, 2.f);
    brief.lift = std::clamp(brief.lift, -90.f, 90.f);
    return known;
}

std::string WGAI::describe(Brief const& brief) {
    std::string text = DecoPlanner::styleName(brief.style);
    if (brief.scatter) text += ", scattered";
    if (brief.density > 1.f) text += ", dense";
    if (brief.density < 1.f) text += ", sparse";
    if (brief.scale > 1.f) text += ", large";
    if (brief.scale < 1.f) text += ", small";
    return text;
}

std::vector<DecoOp> WGAI::plan(
    std::vector<DecoAnchor> const& anchors, Brief const& brief,
    std::uint32_t seed, std::size_t maxObjects
) {
    auto base = DecoPlanner::plan(anchors, brief.style, seed, maxObjects);
    std::vector<DecoOp> ops;
    float owed = 0.f;

    for (std::size_t i = 0; i < base.size() && ops.size() < maxObjects; ++i) {
        owed += brief.density;
        for (int copy = 0; owed >= 1.f && ops.size() < maxObjects; ++copy, owed -= 1.f) {
            auto op = base[i];
            op.scale *= brief.scale;
            op.y += brief.lift + copy * 30.f;
            if (brief.scatter) {
                auto r = seed + static_cast<std::uint32_t>(i * 7919 + copy * 104729);
                r = r * 2654435761u;
                op.x += static_cast<float>((r >> 8) % 61) - 30.f;
                op.y += static_cast<float>((r >> 20) % 91) - 30.f;
            }
            ops.push_back(op);
        }
    }
    return ops;
}
