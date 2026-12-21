#include "AIClient.hpp"

#include <algorithm>
#include <cmath>

using namespace geode::prelude;

namespace {
    constexpr std::size_t kMaxAnchorsSent = 150;

    std::string setting(char const* key) {
        return Mod::get()->getSettingValue<std::string>(key);
    }
}

bool AIClient::configured() {
    auto url = setting("api-url");
    bool safe = url.starts_with("https://") || url.starts_with("http://localhost");
    return safe && !setting("api-key").empty() && !setting("model").empty();
}

web::WebFuture AIClient::request(
    std::vector<DecoAnchor> const& anchors, Style style, std::string const& prompt
) {
    std::string list;
    for (std::size_t i = 0; i < std::min(anchors.size(), kMaxAnchorsSent); ++i) {
        list += fmt::format("{}:({},{}) ", i, anchors[i].x, anchors[i].y);
    }

    std::string system =
        "You plan Geometry Dash decoration. Reply with only JSON shaped like "
        "{\"ops\":[{\"anchor\":0,\"kind\":\"glow\",\"dx\":0,\"dy\":30,\"scale\":1}]}. "
        "kind is glow, accent, panel or backing. One grid block is 30 units.";
    std::string user = fmt::format(
        "Style: {}. Request: {}. Anchors: {}",
        DecoPlanner::styleName(style), prompt, list
    );

    auto body = matjson::makeObject({
        {"model", setting("model")},
        {"messages", std::vector<matjson::Value>{
            matjson::makeObject({{"role", "system"}, {"content", system}}),
            matjson::makeObject({{"role", "user"}, {"content", user}}),
        }},
    });

    auto req = web::WebRequest();
    req.header("Authorization", fmt::format("Bearer {}", setting("api-key")));
    req.bodyJSON(body);
    req.timeout(asp::Duration::fromSecs(45));
    return req.post(setting("api-url"));
}

std::vector<DecoOp> AIClient::parse(
    web::WebResponse const& response,
    std::vector<DecoAnchor> const& anchors, std::size_t maxObjects
) {
    std::vector<DecoOp> ops;
    if (!response.ok()) return ops;

    auto json = response.json();
    if (!json.isOk()) return ops;
    auto root = json.unwrap();

    auto content = root["choices"][0]["message"]["content"].asString();
    if (!content.isOk()) return ops;
    auto plan = matjson::parse(content.unwrap());
    if (!plan.isOk()) return ops;
    auto planRoot = plan.unwrap();
    if (!planRoot["ops"].isArray()) return ops;

    for (auto const& item : planRoot["ops"]) {
        if (ops.size() >= maxObjects) break;

        auto index = item["anchor"].asInt();
        auto name = item["kind"].asString();
        if (!index.isOk() || !name.isOk()) continue;

        auto i = index.unwrap();
        if (i < 0 || static_cast<std::size_t>(i) >= std::min(anchors.size(), kMaxAnchorsSent)) continue;

        DecoKind kind;
        auto kindName = name.unwrap();
        if (kindName == "glow") kind = DecoKind::Glow;
        else if (kindName == "accent") kind = DecoKind::Accent;
        else if (kindName == "panel") kind = DecoKind::Panel;
        else if (kindName == "backing") kind = DecoKind::Backing;
        else continue;

        auto number = [&](char const* key, double fallback, double lo, double hi) {
            auto value = item[key].asDouble();
            double v = value.isOk() ? value.unwrap() : fallback;
            if (!std::isfinite(v)) v = fallback;
            return static_cast<float>(std::clamp(v, lo, hi));
        };

        ops.push_back({
            kind,
            anchors[i].x + number("dx", 0, -90, 90),
            anchors[i].y + number("dy", 0, -90, 90),
            number("scale", 1, 0.25, 3),
        });
    }
    return ops;
}
