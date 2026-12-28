// SPDX-License-Identifier: GPL-3.0-or-later
#include "PanelConfig.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <format>
#include <fstream>
#include <iterator>
#include <sstream>
#include <string_view>

namespace FluggegecheimenPanel
{
    namespace
    {
        std::string Lower(std::string s)
        {
            std::erase_if(s, [](unsigned char c) { return std::isspace(c) != 0; });
            for (auto& c : s) {
                c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            }
            return s;
        }
    }

    std::string PanelConfig::ToIni() const
    {
        const auto b = [](bool v) { return v ? "true" : "false"; };
        return std::format(
            "; Fluggegecheimen Panel: settings of the panel itself. The destruction settings are in FluggegecheimenCore.ini.\n"
            "\n[Panel]\n"
            "; en or ru\n"
            "sLanguage={}\n"
            "; Key that opens the panel (virtual key code, 122 = F11) and what must be held with it\n"
            "iMenuVK={}\nbMenuCtrl={}\nbMenuShift={}\nbMenuAlt={}\n"
            "; Shift + this key adds the object under the crosshair to the exclusions (46 = Delete, 0 = off)\n"
            "iExcludeVK={}\n"
            "; Size of the panel: 0 = from the screen height, 1 = 100%\n"
            "fScale={}\n"
            "bAdvanced={}\n"
            "; Bring an object back when it is excluded on the Exclusions tab\n"
            "bRestoreOnExclude={}\n"
            "\n[Highlight]\n"
            "bHighlight={}\n"
            "; Also objects that do not break (red)\n"
            "bShowProtected={}\n"
            "; Keep the highlight when the panel is closed\n"
            "bKeepAfterClose={}\n"
            "; Game units, 200-6000\n"
            "fRange={}\n",
            russian ? "ru" : "en", menuVK, b(menuCtrl), b(menuShift), b(menuAlt), excludeVK, scale, b(advanced), b(restoreOnExclude), b(highlight),
            b(highlightProtected), b(highlightKeep), highlightRange) +
            (installChoices.empty() ? std::string{} : "\n[Installer]\n; The installer's answers with this mark are in the settings already\nsInstallChoices=" + installChoices + "\n");
    }

    bool PanelConfig::HasKey(const std::string& key)
    {
        static constexpr std::string_view kKeys[] = { "slanguage", "imenuvk", "bmenuctrl", "bmenushift", "bmenualt", "iexcludevk", "fscale", "badvanced",
                                                      "brestoreonexclude", "bhighlight", "bshowprotected", "bkeepafterclose", "frange", "sinstallchoices" };
        return std::ranges::find(kKeys, Lower(key)) != std::end(kKeys);
    }

    void PanelConfig::FromIni(const std::string& text)
    {
        std::istringstream in(text);
        std::string        line;
        while (std::getline(in, line)) {
            line = line.substr(0, line.find(';'));
            const auto eq = line.find('=');
            if (eq == std::string::npos) {
                continue;
            }
            const std::string key = Lower(line.substr(0, eq));
            const std::string val = Lower(line.substr(eq + 1));
            if (val.empty()) {
                continue;
            }
            const auto flag = [&](bool& v) {
                if (val == "true" || val == "1") {
                    v = true;
                } else if (val == "false" || val == "0") {
                    v = false;
                }
            };
            const auto number = [&](float& v, float lo, float hi) {
                char*       end = nullptr;
                const float f = std::strtof(val.c_str(), &end);
                if (end != val.c_str() && std::isfinite(f)) {
                    v = std::clamp(f, lo, hi);
                }
            };
            const auto integer = [&](int& v, int lo, int hi) {
                float f = static_cast<float>(v);
                number(f, static_cast<float>(lo), static_cast<float>(hi));
                v = static_cast<int>(f);
            };
            if (key == "slanguage") russian = val == "ru";
            else if (key == "imenuvk") integer(menuVK, 1, 255);
            else if (key == "bmenuctrl") flag(menuCtrl);
            else if (key == "bmenushift") flag(menuShift);
            else if (key == "bmenualt") flag(menuAlt);
            else if (key == "iexcludevk") integer(excludeVK, 0, 255);
            else if (key == "fscale") number(scale, 0.0f, 3.0f);
            else if (key == "badvanced") flag(advanced);
            else if (key == "brestoreonexclude") flag(restoreOnExclude);
            else if (key == "bhighlight") flag(highlight);
            else if (key == "bshowprotected") flag(highlightProtected);
            else if (key == "bkeepafterclose") flag(highlightKeep);
            else if (key == "sinstallchoices") installChoices = val;
            else if (key == "frange") number(highlightRange, 200.0f, 6000.0f);
        }
        if (scale > 0.0f) {
            scale = std::max(scale, 0.5f);
        }
    }

    bool PanelConfig::Load(const std::filesystem::path& path)
    {
        std::ifstream in(path, std::ios::binary);
        if (!in) {
            return false;
        }
        std::ostringstream ss;
        ss << in.rdbuf();
        FromIni(ss.str());
        return true;
    }

    bool PanelConfig::Save(const std::filesystem::path& path) const
    {
        std::ofstream out(path, std::ios::binary | std::ios::trunc);
        out << ToIni();
        out.flush();
        return out.good();
    }

    std::string KeyName(int vk)
    {
        if (vk <= 0) {
            return "-";
        }
        if (vk >= 0x70 && vk <= 0x87) {
            return "F" + std::to_string(vk - 0x6F);
        }
        if ((vk >= 'A' && vk <= 'Z') || (vk >= '0' && vk <= '9')) {
            return std::string(1, static_cast<char>(vk));
        }
        if (vk >= 0x60 && vk <= 0x69) {
            return "Num " + std::to_string(vk - 0x60);
        }
        switch (vk) {
        case 0x08: return "Backspace";
        case 0x09: return "Tab";
        case 0x0D: return "Enter";
        case 0x13: return "Pause";
        case 0x20: return "Space";
        case 0x21: return "Page Up";
        case 0x22: return "Page Down";
        case 0x23: return "End";
        case 0x24: return "Home";
        case 0x25: return "Left";
        case 0x26: return "Up";
        case 0x27: return "Right";
        case 0x28: return "Down";
        case 0x2D: return "Insert";
        case 0x2E: return "Delete";
        case 0x6A: return "Num *";
        case 0x6B: return "Num +";
        case 0x6D: return "Num -";
        case 0x6E: return "Num .";
        case 0x6F: return "Num /";
        case 0x90: return "Num Lock";
        case 0x91: return "Scroll Lock";
        case 0xC0: return "~";
        case 0xBD: return "-";
        case 0xBB: return "=";
        case 0xDB: return "[";
        case 0xDD: return "]";
        case 0xDC: return "\\";
        default: return "#" + std::to_string(vk);
        }
    }
}
