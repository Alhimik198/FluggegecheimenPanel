// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "FluggegecheimenAPI.h"
#include "PanelConfig.h"

#include <nlohmann/json.hpp>

#include <string>

// Remote control of the panel (docs/REMOTE.md): what the commands do with the core and the panel's settings.
// No game code here, so the tests can run it; SpfBridge.cpp connects it to the game.
namespace FluggegecheimenPanel::Remote
{
    using json = nlohmann::json;

    struct Error
    {
        std::string code;
        std::string text;
    };
    [[noreturn]] void Fail(std::string code, std::string text);

    // An argument nobody knows is an error: a typing mistake must not pass for a change
    void OnlyKnown(const json& args, std::initializer_list<std::string_view> names);
    [[nodiscard]] std::uint32_t FormID(const json& args, const char* name);  // 0 = not given

    // {"name"?, "section"?, "changed"?}
    json ListSettings(FluggegecheimenAPI::IV6& api, const json& args, bool russian);
    // {"name", "value"} or {"values": {name: value}}, "save"? All of them are checked before the first is changed
    json ChangeSettings(FluggegecheimenAPI::IV6& api, const json& args);
    // {"name"} or {"all": true}, "save"?
    json ResetSettings(FluggegecheimenAPI::IV6& api, const json& args);
    // {"add"?, "remove"?}: model paths
    json Exclusions(FluggegecheimenAPI::IV6& api, const json& args);

    json ConfigJson(const PanelConfig& cfg);
    // Changes the panel's own settings; true if something in args was one of them
    bool EditConfig(PanelConfig& cfg, const json& args);
    // Number of the tab (0..6) by its name; -1 = not given
    int TabIndex(const json& args);

    json RefJson(const FluggegecheimenAPI::RefInfo& info, bool russian);
}
