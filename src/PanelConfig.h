// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <filesystem>
#include <string>

namespace FluggegecheimenPanel
{
    // The panel's own settings (FluggegecheimenPanel.ini). The core's settings live in the core's ini.
    struct PanelConfig
    {
        bool  russian{ false };
        int   menuVK{ 122 };  // F11
        bool  menuCtrl{ true };
        bool  menuShift{ false };
        bool  menuAlt{ false };
        int   excludeVK{ 46 };  // Delete, together with Shift; 0 = off
        float scale{ 0.0f };    // 0 = from the screen height
        bool  advanced{ false };
        bool  highlight{ false };
        bool  highlightProtected{ true };
        bool  highlightKeep{ false };  // stays on after the panel is closed
        float highlightRange{ 2500.0f };
        bool  restoreOnExclude{ true };
        std::string installChoices;  // stamp of the installer's answers already applied (InstallChoices.h)

        [[nodiscard]] std::string ToIni() const;
        void                      FromIni(const std::string& text);

        [[nodiscard]] static bool HasKey(const std::string& key);  // any case

        bool Load(const std::filesystem::path& path);
        bool Save(const std::filesystem::path& path) const;
    };

    [[nodiscard]] std::string KeyName(int vk);
}
