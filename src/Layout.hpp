#pragma once

#include <cstdint>
#include <functional>
#include <string>

// Turns a decompressed level string into a layout.
// No Geode or GD code here, so this file can be tested on its own.
namespace LayoutGen {
    struct Result {
        std::string objects;  // ready for the editor, "1,id,2,x,3,y,...;"
        std::size_t kept = 0;
        std::size_t total = 0;
    };

    // Copies gameplay objects with every property unchanged.
    // isSolidOrHazard asks the game about blocks, slopes, spikes and saws.
    Result copy(
        std::string const& level, bool keepDeco,
        std::function<bool(int)> const& isSolidOrHazard, std::size_t maxObjects
    );

    // A new draft that keeps the reference's gamemodes, speeds and density.
    Result remix(std::string const& level, std::uint32_t seed, std::size_t maxObjects);
}
