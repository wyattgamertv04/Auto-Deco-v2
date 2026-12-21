#include "ReferenceStyle.hpp"

#include <algorithm>
#include <charconv>
#include <map>
#include <string_view>

std::vector<int> ReferenceStyle::topDecoIDs(
    std::string const& level,
    std::function<bool(int)> const& isDeco,
    std::size_t count
) {
    std::map<int, std::size_t> uses;
    std::string_view rest = level;

    while (!rest.empty()) {
        auto end = rest.find(';');
        auto object = rest.substr(0, end);
        rest = end == std::string_view::npos ? std::string_view{} : rest.substr(end + 1);

        // Objects look like "1,ID,2,x,...". The level header does not.
        if (!object.starts_with("1,")) continue;
        int id = 0;
        auto result = std::from_chars(object.data() + 2, object.data() + object.size(), id);
        if (result.ec == std::errc{} && id > 0) ++uses[id];
    }

    std::vector<std::pair<int, std::size_t>> sorted(uses.begin(), uses.end());
    std::stable_sort(sorted.begin(), sorted.end(), [](auto const& a, auto const& b) {
        return a.second > b.second;
    });

    std::vector<int> top;
    for (auto const& [id, n] : sorted) {
        if (top.size() >= count) break;
        if (isDeco(id)) top.push_back(id);
    }
    return top;
}
