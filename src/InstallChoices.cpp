// SPDX-License-Identifier: GPL-3.0-or-later
#include "InstallChoices.h"

#include "PanelConfig.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <format>
#include <fstream>
#include <map>
#include <sstream>
#include <system_error>
#include <vector>

namespace FluggegecheimenPanel::InstallChoices
{
    namespace
    {
        std::string Trim(const std::string& s)
        {
            const auto a = s.find_first_not_of(" \t\r");
            return a == std::string::npos ? std::string{} : s.substr(a, s.find_last_not_of(" \t\r") - a + 1);
        }

        bool ParseValue(const std::string& s, float& out)
        {
            if (s == "true" || s == "false") {
                out = s == "true" ? 1.0f : 0.0f;
                return true;
            }
            char* end = nullptr;
            out = std::strtof(s.c_str(), &end);
            return end != s.c_str() && *end == '\0' && std::isfinite(out);
        }
    }

    std::string Read(const std::filesystem::path& folder)
    {
        std::vector<std::filesystem::path> files;
        std::error_code                    ec;
        for (std::filesystem::directory_iterator it(folder, ec), end; !ec && it != end; it.increment(ec)) {
            if (it->path().extension() == ".ini") {
                files.push_back(it->path());
            }
        }
        std::ranges::sort(files);
        std::string text;
        for (const auto& f : files) {
            std::ifstream      in(f, std::ios::binary);
            std::ostringstream ss;
            ss << in.rdbuf();
            text += ss.str() + "\n";
        }
        return text;
    }

    std::string Stamp(const std::string& text)
    {
        if (text.empty()) {
            return {};
        }
        std::uint64_t h = 14695981039346656037ull;  // FNV-1a
        for (const unsigned char c : text) {
            h = (h ^ c) * 1099511628211ull;
        }
        return std::format("{:016x}", h);
    }

    Result Apply(FluggegecheimenAPI::IV6& api, const std::string& text)
    {
        std::map<std::string, std::string> values;  // the last one wins
        std::istringstream                 in(text);
        for (std::string line; std::getline(in, line);) {
            line = line.substr(0, line.find(';'));
            if (const auto eq = line.find('='); eq != std::string::npos) {
                values[Trim(line.substr(0, eq))] = Trim(line.substr(eq + 1));
            }
        }
        Result r;
        for (const auto& [key, value] : values) {
            if (PanelConfig::HasKey(key)) {
                continue;
            }
            float want = 0.0f, now = 0.0f;
            if (!ParseValue(value, want) || !api.GetSetting(key.c_str(), &now)) {
                ++r.unknown;
            } else if (now != want && api.SetSetting(key.c_str(), want)) {
                ++r.changed;
            }
        }
        if (r.changed > 0) {
            r.saved = api.SaveSettings();
        }
        return r;
    }
}
