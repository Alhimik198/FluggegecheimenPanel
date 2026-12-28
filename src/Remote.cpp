// SPDX-License-Identifier: GPL-3.0-or-later
#include "Remote.h"

#include "Journal.h"
#include "Rows.h"

#include <algorithm>
#include <cmath>
#include <format>
#include <optional>
#include <vector>

namespace FluggegecheimenPanel::Remote
{
    namespace fg = FluggegecheimenAPI;

    namespace
    {
        // Follows the panel's own language switch and is written by it
        constexpr std::string_view kLanguageKey = "iLanguage";

        const json* Find(const json& args, const char* name)
        {
            const auto it = args.find(name);
            return it == args.end() || it->is_null() ? nullptr : &*it;
        }

        std::optional<bool> Flag(const json& args, const char* name)
        {
            const auto* v = Find(args, name);
            if (!v) {
                return std::nullopt;
            }
            if (!v->is_boolean()) {
                Fail("bad_args", std::format("'{}' must be true or false", name));
            }
            return v->get<bool>();
        }

        std::optional<std::string> String(const json& args, const char* name)
        {
            const auto* v = Find(args, name);
            if (!v) {
                return std::nullopt;
            }
            if (!v->is_string() || v->get_ref<const std::string&>().empty()) {
                Fail("bad_args", std::format("'{}' must be a text", name));
            }
            return v->get<std::string>();
        }

        std::optional<double> Number(const json& args, const char* name, double low, double high)
        {
            const auto* v = Find(args, name);
            if (!v) {
                return std::nullopt;
            }
            if (!v->is_number() || !(v->get<double>() >= low && v->get<double>() <= high)) {
                Fail("bad_args", std::format("'{}' must be a number from {} to {}", name, low, high));
            }
            return v->get<double>();
        }

        // The shortest text of a float, not its double (0.1, not 0.10000000149)
        json Num(float v)
        {
            return std::isfinite(v) ? json(std::stod(std::format("{}", v))) : json(0.0);
        }

        json Value(const fg::SettingInfo& info, float v)
        {
            switch (info.type) {
            case fg::SettingType::Bool: return v != 0.0f;
            case fg::SettingType::Int: return static_cast<int>(std::lround(v));
            default: return Num(v);
            }
        }

        std::vector<fg::SettingInfo> Infos(fg::IV6& api)
        {
            std::vector<fg::SettingInfo> all;
            for (std::uint32_t i = 0, n = api.GetSettingCount(); i < n; ++i) {
                if (fg::SettingInfo info{}; api.GetSettingInfo(i, &info)) {
                    all.push_back(info);
                }
            }
            return all;
        }

        const fg::SettingInfo& Info(const std::vector<fg::SettingInfo>& all, const std::string& name)
        {
            const auto it = std::ranges::find_if(all, [&](const auto& i) { return _stricmp(i.name, name.c_str()) == 0; });
            if (it == all.end()) {
                Fail("no_setting", std::format("there is no setting '{}'", name));
            }
            return *it;
        }

        float Current(fg::IV6& api, const char* name)
        {
            float v = 0.0f;
            (void)api.GetSetting(name, &v);
            return v;
        }

        float ParseValue(const fg::SettingInfo& info, const json& v)
        {
            if (kLanguageKey == info.name) {
                Fail("bad_args", "the language is changed by the command 'panel': {\"language\": \"en\"} or \"ru\"");
            }
            if (info.type == fg::SettingType::Bool) {
                if (v.is_boolean()) {
                    return v.get<bool>() ? 1.0f : 0.0f;
                }
                if (v.is_number_integer() && (v == 0 || v == 1)) {
                    return v == 1 ? 1.0f : 0.0f;
                }
                Fail("bad_args", std::format("'{}' must be true or false", info.name));
            }
            const bool whole = v.is_number() && std::floor(v.get<double>()) == v.get<double>();
            if (!v.is_number() || (info.type == fg::SettingType::Int && !whole)) {
                Fail("bad_args", std::format("'{}' must be a {}", info.name, info.type == fg::SettingType::Int ? "whole number" : "number"));
            }
            const float f = static_cast<float>(v.get<double>());
            if (!(f >= info.minValue && f <= info.maxValue)) {
                Fail("bad_args", std::format("'{}' must be from {} to {}", info.name, info.minValue, info.maxValue));
            }
            return f;
        }

        // Compares everything with what it was: a change may move another setting too (fewest and most pieces)
        json Finish(fg::IV6& api, const std::vector<fg::SettingInfo>& all, const std::vector<float>& before, bool save)
        {
            json changed = json::array();
            for (std::size_t i = 0; i < all.size(); ++i) {
                if (const float now = Current(api, all[i].name); now != before[i]) {
                    changed.push_back({ { "name", all[i].name }, { "old", Value(all[i], before[i]) }, { "value", Value(all[i], now) } });
                }
            }
            json out{ { "changed", std::move(changed) } };
            out["saved"] = save && api.SaveSettings();
            if (save && !out["saved"].get<bool>()) {
                Fail("not_saved", "the change is active, but FluggegecheimenCore.ini could not be written");
            }
            return out;
        }

        std::vector<float> Snapshot(fg::IV6& api, const std::vector<fg::SettingInfo>& all)
        {
            std::vector<float> v;
            for (const auto& info : all) {
                v.push_back(Current(api, info.name));
            }
            return v;
        }

        constexpr std::string_view kTabs[] = { "main", "breaking", "gear", "world", "inspector", "exclusions", "panel" };
    }

    void Fail(std::string code, std::string text) { throw Error{ std::move(code), std::move(text) }; }

    void OnlyKnown(const json& args, std::initializer_list<std::string_view> names)
    {
        for (const auto& [key, value] : args.items()) {
            if (std::ranges::find(names, std::string_view(key)) == names.end()) {
                Fail("bad_args", std::format("unknown argument '{}'", key));
            }
        }
    }

    std::uint32_t FormID(const json& args, const char* name)
    {
        const auto* v = Find(args, name);
        if (!v) {
            return 0;
        }
        if (!v->is_number_integer() || *v < 1 || *v > 0xFFFFFFFFLL) {
            Fail("bad_args", std::format("'{}' must be a FormID (whole number)", name));
        }
        return v->get<std::uint32_t>();
    }

    json ListSettings(fg::IV6& api, const json& args, bool russian)
    {
        OnlyKnown(args, { "name", "section", "changed" });
        const auto name = String(args, "name");
        const auto section = String(args, "section");
        const bool onlyChanged = Flag(args, "changed").value_or(false);
        const auto all = Infos(api);
        if (name) {
            (void)Info(all, *name);
        }
        json out = json::array();
        for (const auto& info : all) {
            const float now = Current(api, info.name);
            if ((name && _stricmp(info.name, name->c_str()) != 0) || (section && _stricmp(info.section, section->c_str()) != 0) ||
                (onlyChanged && now == info.defaultValue)) {
                continue;
            }
            json one{ { "name", info.name }, { "section", info.section }, { "value", Value(info, now) }, { "default", Value(info, info.defaultValue) } };
            if (info.type != fg::SettingType::Bool) {
                one["min"] = Value(info, info.minValue);
                one["max"] = Value(info, info.maxValue);
            }
            const auto rows = Rows();
            if (const auto row = std::ranges::find_if(rows, [&](const Row& r) { return _stricmp(r.key, info.name) == 0; }); row != rows.end()) {
                one["label"] = row->label.Get(russian);
                if (row->parent) {
                    one["needs"] = row->parent;  // does nothing while that switch is off
                }
                if (name) {
                    one["hint"] = row->hint.Get(russian);
                }
            }
            out.push_back(std::move(one));
        }
        return { { "settings", std::move(out) } };
    }

    json ChangeSettings(fg::IV6& api, const json& args)
    {
        OnlyKnown(args, { "name", "value", "values", "save" });
        const auto  all = Infos(api);
        const bool  save = Flag(args, "save").value_or(true);
        const auto  name = String(args, "name");
        const auto* values = Find(args, "values");
        std::vector<std::pair<const char*, float>> wanted;
        if (name && !values && args.contains("value")) {
            const auto& info = Info(all, *name);
            wanted.emplace_back(info.name, ParseValue(info, args["value"]));
        } else if (values && !name && !args.contains("value") && values->is_object() && !values->empty()) {
            for (const auto& [key, v] : values->items()) {
                const auto& info = Info(all, key);
                wanted.emplace_back(info.name, ParseValue(info, v));
            }
        } else {
            Fail("bad_args", "give 'name' and 'value', or 'values' with a value for each name");
        }
        const auto before = Snapshot(api, all);
        for (const auto& [key, v] : wanted) {
            if (!api.SetSetting(key, v)) {
                Fail("failed", std::format("the core refused '{}'", key));
            }
        }
        return Finish(api, all, before, save);
    }

    json ResetSettings(fg::IV6& api, const json& args)
    {
        OnlyKnown(args, { "name", "all", "save" });
        const auto infos = Infos(api);
        const bool save = Flag(args, "save").value_or(true);
        const auto name = String(args, "name");
        const bool all = Flag(args, "all").value_or(false);
        if (name.has_value() == all) {
            Fail("bad_args", "give 'name', or 'all': true for every setting");
        }
        const auto before = Snapshot(api, infos);
        if (all) {
            api.ResetSettings();
        } else {
            const auto& info = Info(infos, *name);
            if (!api.SetSetting(info.name, ParseValue(info, Value(info, info.defaultValue)))) {
                Fail("failed", std::format("the core refused '{}'", info.name));
            }
        }
        return Finish(api, infos, before, save);
    }

    json Exclusions(fg::IV6& api, const json& args)
    {
        OnlyKnown(args, { "add", "remove" });
        const auto add = String(args, "add");
        const auto remove = String(args, "remove");
        json       out = json::object();
        if (add) {
            const auto model = NormalizeModel(*add);
            if (!model.ends_with(".nif")) {
                Fail("bad_args", "'add' must be the path of a model (.nif)");
            }
            out["added"] = api.AddExclusion(model.c_str());
        }
        if (remove) {
            out["removed"] = api.RemoveExclusion(NormalizeModel(*remove).c_str());
        }
        json list = json::array();
        for (std::uint32_t i = 0, n = api.GetExclusionCount(); i < n; ++i) {
            if (char buf[512]{}; api.GetExclusion(i, buf, sizeof(buf))) {
                list.push_back(buf);
            }
        }
        out["total"] = list.size();
        if (list.size() > 200) {  // the answer has room for 64 KB
            list.erase(list.begin() + 200, list.end());
        }
        out["exclusions"] = std::move(list);
        return out;
    }

    json ConfigJson(const PanelConfig& cfg)
    {
        return { { "language", cfg.russian ? "ru" : "en" }, { "scale", Num(cfg.scale) }, { "advanced", cfg.advanced }, { "highlight", cfg.highlight },
                 { "highlight_protected", cfg.highlightProtected }, { "highlight_keep", cfg.highlightKeep }, { "highlight_range", Num(cfg.highlightRange) },
                 { "restore_on_exclude", cfg.restoreOnExclude } };
    }

    bool EditConfig(PanelConfig& cfg, const json& args)
    {
        bool       any = false;
        const auto flag = [&](const char* name, bool& to) {
            if (const auto v = Flag(args, name)) {
                to = *v;
                any = true;
            }
        };
        if (const auto v = String(args, "language")) {
            if (*v != "en" && *v != "ru") {
                Fail("bad_args", "'language' must be \"en\" or \"ru\"");
            }
            cfg.russian = *v == "ru";
            any = true;
        }
        if (const auto v = Number(args, "scale", 0.0, 3.0)) {
            if (*v != 0.0 && *v < 0.5) {
                Fail("bad_args", "'scale' must be 0 (from the screen height) or from 0.5 to 3");
            }
            cfg.scale = static_cast<float>(*v);
            any = true;
        }
        if (const auto v = Number(args, "highlight_range", 200.0, 6000.0)) {
            cfg.highlightRange = static_cast<float>(*v);
            any = true;
        }
        flag("advanced", cfg.advanced);
        flag("highlight", cfg.highlight);
        flag("highlight_protected", cfg.highlightProtected);
        flag("highlight_keep", cfg.highlightKeep);
        flag("restore_on_exclude", cfg.restoreOnExclude);
        return any;
    }

    int TabIndex(const json& args)
    {
        const auto tab = String(args, "tab");
        if (!tab) {
            return -1;
        }
        const auto it = std::ranges::find(kTabs, std::string_view(*tab));
        if (it == std::end(kTabs)) {
            Fail("bad_args", "'tab' must be main, breaking, gear, world, inspector, exclusions or panel");
        }
        return static_cast<int>(it - std::begin(kTabs));
    }

    json RefJson(const fg::RefInfo& info, bool russian)
    {
        const auto why = ReasonText(info.reason);
        return { { "ref", info.refFormID }, { "base", info.baseFormID }, { "name", info.name }, { "editor_id", info.editorID }, { "plugin", info.plugin },
                 { "model", info.model }, { "kind", KindText(static_cast<std::uint32_t>(info.kind)).en }, { "breakable", info.breakable != 0 },
                 { "chips_only", info.chipsOnly != 0 }, { "broken", info.broken != 0 }, { "reason", info.reason },
                 { "reason_text", why.en ? why.Get(russian) : info.reason }, { "health", Num(info.health) }, { "max_health", Num(info.maxHealth) },
                 { "size", Num(info.size) }, { "dents", info.dents }, { "lost_boughs", info.lostBoughs } };
    }
}
