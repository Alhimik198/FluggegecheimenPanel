// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>
#include <span>
#include <string_view>

namespace FluggegecheimenPanel
{
    struct Text
    {
        const char* en;
        const char* ru;
        [[nodiscard]] const char* Get(bool russian) const noexcept { return russian ? ru : en; }
    };

    enum class Tab : std::uint8_t
    {
        Main, Breaking, Combat, World
    };

    struct Group
    {
        Tab  tab;
        Text title;
    };

    // One core setting: where it is shown, what it is called and what it does
    struct Row
    {
        const char* key;       // ini key of the core
        int         group;     // index into Groups()
        bool        advanced;  // shown only with "Advanced settings"
        const char* parent;    // greyed out while this switch is off (null = never)
        float       uiMin;     // slider range (numbers only; the core may allow more)
        float       uiMax;
        const char* format;    // printf format of the value, "" for switches
        Text        label;
        Text        hint;
    };

    [[nodiscard]] std::span<const Group> Groups();
    [[nodiscard]] std::span<const Row>   Rows();
    // Core settings deliberately not shown
    [[nodiscard]] std::span<const std::string_view> OmittedKeys();

    // Why an object does not break, in words (reason = RefInfo::reason)
    [[nodiscard]] Text ReasonText(std::string_view reason);
    [[nodiscard]] Text KindText(std::uint32_t kind);
}
