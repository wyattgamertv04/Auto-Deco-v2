#pragma once

#include <functional>
#include <string>
#include <vector>

// No Geode or GD code here, so this file can be tested on its own.
namespace ReferenceStyle {
    // The most used decoration object IDs in a level string, most used first.
    std::vector<int> topDecoIDs(
        std::string const& level,
        std::function<bool(int)> const& isDeco,
        std::size_t count = 4
    );
}
