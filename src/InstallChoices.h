// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "FluggegecheimenAPI.h"

#include <filesystem>
#include <string>

namespace FluggegecheimenPanel::InstallChoices
{
    // The FOMOD installer cannot edit an ini, it only lays down files. It leaves the answers as small ini files in this
    // folder; the panel writes them to the settings once. Later files win over earlier ones (order of the names).
    [[nodiscard]] std::string Read(const std::filesystem::path& folder);

    // Changes when the answers change; empty for no answers
    [[nodiscard]] std::string Stamp(const std::string& text);

    struct Result
    {
        int  changed{ 0 };
        int  unknown{ 0 };  // keys of neither the core nor the panel (another version), left out
        bool saved{ true };
    };

    // Gives the core its settings and saves its ini. The panel's own keys are for PanelConfig::FromIni.
    Result Apply(FluggegecheimenAPI::IV6& api, const std::string& text);
}
