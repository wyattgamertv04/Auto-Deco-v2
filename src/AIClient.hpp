#pragma once

#include <Geode/Geode.hpp>
#include <Geode/utils/web.hpp>
#include "DecoPlanner.hpp"

namespace AIClient {
    // True if a key, model and safe URL are all set.
    bool configured();
    geode::utils::web::WebFuture request(
        std::vector<DecoAnchor> const& anchors, Style style, std::string const& prompt
    );
    // Turns the reply into validated operations. Empty means "use the preset".
    std::vector<DecoOp> parse(
        geode::utils::web::WebResponse const& response,
        std::vector<DecoAnchor> const& anchors, std::size_t maxObjects
    );
}
