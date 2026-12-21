#include "Layout.hpp"

#include <algorithm>
#include <charconv>
#include <cstdlib>
#include <set>
#include <string_view>
#include <vector>

namespace {
    // Pads, orbs, portals and speed changes.
    std::set<int> const kInteract = {
        35, 67, 140, 1332, 36, 84, 141, 1022, 1330, 1333, 1594, 1704, 1751,
        10, 11, 12, 13, 45, 46, 47, 99, 101, 111, 286, 287, 660, 745, 747,
        749, 1331, 1933, 200, 201, 202, 203, 1334, 2902, 2926
    };
    // Triggers that can change gameplay.
    std::set<int> const kTriggers = {
        901, 1049, 1268, 1346, 1347, 1595, 1611, 1616, 1811, 1812, 1814,
        1815, 1817, 1912, 1917, 1935, 2067
    };
    std::set<int> const kModes = { 12, 13, 47, 111, 660, 745, 1331, 1933 };
    std::set<int> const kSpeeds = { 200, 201, 202, 203, 1334 };
    std::set<int> const kClicks = {
        35, 67, 140, 1332, 36, 84, 141, 1022, 1330, 1333, 1594, 1704, 1751,
        8, 39, 103, 392
    };

    struct Object {
        std::string_view text;
        int id = 0;
        float x = 0.f;
    };

    std::vector<Object> parse(std::string const& level) {
        std::vector<Object> out;
        std::string_view rest = level;
        while (!rest.empty()) {
            auto end = rest.find(';');
            auto text = rest.substr(0, end);
            rest = end == std::string_view::npos ? std::string_view{} : rest.substr(end + 1);
            if (!text.starts_with("1,")) continue;  // skips the header

            Object object{text};
            std::string_view fields = text;
            while (!fields.empty()) {
                auto next = [&] {
                    auto comma = fields.find(',');
                    auto part = fields.substr(0, comma);
                    fields = comma == std::string_view::npos
                        ? std::string_view{} : fields.substr(comma + 1);
                    return part;
                };
                auto key = next();
                auto value = next();
                if (key == "1") std::from_chars(value.data(), value.data() + value.size(), object.id);
                if (key == "2") object.x = std::strtof(std::string(value).c_str(), nullptr);
            }
            if (object.id > 0) out.push_back(object);
        }
        return out;
    }

    void add(LayoutGen::Result& result, int id, float x, float y) {
        result.objects += "1," + std::to_string(id)
            + ",2," + std::to_string(static_cast<int>(x))
            + ",3," + std::to_string(static_cast<int>(y)) + ";";
        ++result.kept;
    }
}

LayoutGen::Result LayoutGen::copy(
    std::string const& level, bool keepDeco,
    std::function<bool(int)> const& isSolidOrHazard, std::size_t maxObjects
) {
    Result result;
    auto objects = parse(level);
    result.total = objects.size();
    for (auto const& object : objects) {
        if (result.kept >= maxObjects) break;
        bool keep = keepDeco || kInteract.count(object.id)
            || kTriggers.count(object.id) || isSolidOrHazard(object.id);
        if (!keep) continue;
        result.objects += object.text;
        result.objects += ';';
        ++result.kept;
    }
    return result;
}

LayoutGen::Result LayoutGen::remix(std::string const& level, std::uint32_t seed, std::size_t maxObjects) {
    Result result;
    auto objects = parse(level);
    result.total = objects.size();
    if (objects.empty()) return result;

    std::stable_sort(objects.begin(), objects.end(), [](auto const& a, auto const& b) {
        return a.x < b.x;
    });
    float levelEnd = std::min(objects.back().x, 300000.f);

    // A new section starts at each gamemode or speed portal.
    std::vector<Object> marks;
    for (auto const& object : objects) {
        if (kModes.count(object.id) || kSpeeds.count(object.id)) marks.push_back(object);
    }

    float start = 0.f;
    int mode = 12;  // cube
    for (std::size_t i = 0; i <= marks.size() && result.kept < maxObjects; ++i) {
        float end = i < marks.size() ? std::min(marks[i].x, levelEnd) : levelEnd;

        std::size_t clicks = 0;
        for (auto const& object : objects) {
            if (object.x >= start && object.x < end && kClicks.count(object.id)) ++clicks;
        }
        // 8 to 20 blocks between spikes, closer where the reference is busier.
        float gap = clicks ? std::clamp((end - start) / clicks, 240.f, 600.f) : 600.f;

        // Ball, spider and swing sections stay flat: floor spikes would not be fair.
        bool flat = mode == 47 || mode == 1331 || mode == 1933;
        for (float x = start + 300.f; !flat && x < end - 240.f && result.kept < maxObjects;) {
            seed = seed * 1664525u + 1013904223u;
            add(result, 8, x, 15.f);
            x += gap + static_cast<float>((seed >> 16) % 4) * 30.f;
        }

        if (i < marks.size() && result.kept < maxObjects) {
            add(result, marks[i].id, end, 45.f);
            if (kModes.count(marks[i].id)) mode = marks[i].id;
        }
        start = end;
    }
    return result;
}
