// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "FluggegecheimenAPI.h"
#include "PanelConfig.h"

namespace FluggegecheimenPanel::UI
{
    // The page inside another mod's settings menu (SKSE Menu Framework): a button that opens the panel and the
    // General switches. That menu has an ImGui of its own, so everything is drawn through the functions it hands out.
    struct MenuDrawing
    {
        struct Size { float x, y; };

        bool (*Button)(const char* label, Size size){ nullptr };
        bool (*Checkbox)(const char* label, bool* value){ nullptr };
        void (*TextUnformatted)(const char* text, const char* end){ nullptr };
        void (*Separator)(){ nullptr };
        void (*Spacing)(){ nullptr };
        void (*BeginDisabled)(bool disabled){ nullptr };
        void (*EndDisabled)(){ nullptr };
        bool (*IsItemHovered)(int flags){ nullptr };
        bool (*BeginTooltip)(){ nullptr };
        void (*EndTooltip)(){ nullptr };
        void (*PushTextWrapPos)(float x){ nullptr };
        void (*PopTextWrapPos)(){ nullptr };
        float (*GetFontSize)(){ nullptr };

        [[nodiscard]] bool Complete() const noexcept
        {
            return Button && Checkbox && TextUnformatted && Separator && Spacing && BeginDisabled && EndDisabled && IsItemHovered && BeginTooltip &&
                   EndTooltip && PushTextWrapPos && PopTextWrapPos && GetFontSize;
        }
    };

    struct MenuPageState
    {
        FluggegecheimenAPI::IV6* api{ nullptr };
        bool                     russian{ false };
        bool                     canOpen{ true };  // not in the main menu or while loading
    };

    // True: the button was pressed
    [[nodiscard]] bool DrawMenuPage(const MenuDrawing& ui, const MenuPageState& state, const PanelConfig& cfg);
}
