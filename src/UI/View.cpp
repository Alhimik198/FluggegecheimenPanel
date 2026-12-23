// SPDX-License-Identifier: GPL-3.0-or-later
#include "UI/View.h"

#include "Rows.h"
#include "Version.h"

#include <imgui.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <format>

namespace FluggegecheimenPanel::UI
{
    namespace
    {
        const ImVec4 kGreen{ 0.45f, 1.00f, 0.50f, 1.0f };
        const ImVec4 kYellow{ 1.00f, 0.88f, 0.35f, 1.0f };
        const ImVec4 kRed{ 1.00f, 0.42f, 0.36f, 1.0f };
        const ImVec4 kViolet{ 0.82f, 0.55f, 1.00f, 1.0f };
        const ImVec4 kCyan{ 0.48f, 0.97f, 1.00f, 1.0f };
        const ImVec4 kGold{ 0.94f, 0.76f, 0.38f, 1.0f };

        std::string Hex(std::uint32_t id) { return std::format("{:08X}", id); }
    }

    void View::AddFonts()
    {
        auto& io = ImGui::GetIO();
        char  windows[MAX_PATH]{};
        ::GetWindowsDirectoryA(windows, MAX_PATH);
        for (const char* file : { "segoeui.ttf", "tahoma.ttf", "arial.ttf" }) {
            const std::string path = std::string(windows) + "\\Fonts\\" + file;
            if (::GetFileAttributesA(path.c_str()) != INVALID_FILE_ATTRIBUTES && io.Fonts->AddFontFromFileTTF(path.c_str())) {
                return;
            }
        }
        io.Fonts->AddFontDefault();  // no Cyrillic there, but English stays readable
    }

    void View::ApplyStyle(float scale) const
    {
        ImGuiStyle s;
        s.WindowRounding = 4.0f;
        s.FrameRounding = 3.0f;
        s.TabRounding = 3.0f;
        s.GrabRounding = 3.0f;
        s.WindowBorderSize = 1.0f;
        s.FrameBorderSize = 1.0f;
        s.WindowPadding = ImVec2(14.0f, 12.0f);
        s.ItemSpacing = ImVec2(8.0f, 6.0f);
        s.FramePadding = ImVec2(8.0f, 4.0f);
        s.WindowTitleAlign = ImVec2(0.0f, 0.5f);
        auto* c = s.Colors;
        c[ImGuiCol_WindowBg] = ImVec4(0.06f, 0.05f, 0.045f, 0.95f);
        c[ImGuiCol_PopupBg] = ImVec4(0.09f, 0.075f, 0.06f, 0.98f);
        c[ImGuiCol_Border] = ImVec4(0.72f, 0.56f, 0.30f, 0.60f);
        c[ImGuiCol_Text] = ImVec4(0.95f, 0.90f, 0.80f, 1.0f);
        c[ImGuiCol_TextDisabled] = ImVec4(0.66f, 0.60f, 0.50f, 1.0f);
        c[ImGuiCol_TitleBg] = ImVec4(0.10f, 0.075f, 0.055f, 0.96f);
        c[ImGuiCol_TitleBgActive] = ImVec4(0.18f, 0.13f, 0.08f, 0.98f);
        c[ImGuiCol_FrameBg] = ImVec4(0.14f, 0.11f, 0.09f, 0.95f);
        c[ImGuiCol_FrameBgHovered] = ImVec4(0.24f, 0.18f, 0.11f, 0.95f);
        c[ImGuiCol_FrameBgActive] = ImVec4(0.34f, 0.24f, 0.14f, 0.98f);
        c[ImGuiCol_CheckMark] = kGold;
        c[ImGuiCol_SliderGrab] = ImVec4(0.70f, 0.53f, 0.27f, 0.92f);
        c[ImGuiCol_SliderGrabActive] = ImVec4(0.90f, 0.70f, 0.38f, 1.0f);
        c[ImGuiCol_Button] = ImVec4(0.20f, 0.15f, 0.10f, 0.95f);
        c[ImGuiCol_ButtonHovered] = ImVec4(0.38f, 0.27f, 0.12f, 0.94f);
        c[ImGuiCol_ButtonActive] = ImVec4(0.54f, 0.38f, 0.16f, 0.98f);
        c[ImGuiCol_Header] = ImVec4(0.24f, 0.18f, 0.11f, 0.95f);
        c[ImGuiCol_HeaderHovered] = ImVec4(0.36f, 0.26f, 0.13f, 0.94f);
        c[ImGuiCol_HeaderActive] = ImVec4(0.44f, 0.31f, 0.15f, 0.98f);
        c[ImGuiCol_Tab] = ImVec4(0.13f, 0.10f, 0.08f, 0.90f);
        c[ImGuiCol_TabHovered] = ImVec4(0.36f, 0.26f, 0.13f, 0.94f);
        c[ImGuiCol_TabSelected] = ImVec4(0.32f, 0.23f, 0.12f, 0.98f);
        c[ImGuiCol_TabSelectedOverline] = kGold;
        c[ImGuiCol_Separator] = ImVec4(0.72f, 0.56f, 0.30f, 0.45f);
        c[ImGuiCol_ScrollbarBg] = ImVec4(0.05f, 0.04f, 0.035f, 0.60f);
        c[ImGuiCol_ScrollbarGrab] = ImVec4(0.40f, 0.30f, 0.17f, 0.90f);
        c[ImGuiCol_ResizeGrip] = ImVec4(0.40f, 0.30f, 0.17f, 0.60f);
        c[ImGuiCol_ResizeGripHovered] = ImVec4(0.70f, 0.53f, 0.27f, 0.90f);
        c[ImGuiCol_ResizeGripActive] = kGold;
        c[ImGuiCol_SeparatorHovered] = c[ImGuiCol_ResizeGripHovered];
        c[ImGuiCol_SeparatorActive] = kGold;
        c[ImGuiCol_CheckboxSelectedBg] = c[ImGuiCol_FrameBg];
        c[ImGuiCol_TextSelectedBg] = ImVec4(0.54f, 0.38f, 0.16f, 0.80f);
        c[ImGuiCol_ModalWindowDimBg] = ImVec4(0.0f, 0.0f, 0.0f, 0.45f);
        c[ImGuiCol_TableRowBgAlt] = ImVec4(1.0f, 0.9f, 0.7f, 0.04f);
        s.ScaleAllSizes(scale);
        s.FontSizeBase = 17.0f;
        s.FontScaleMain = scale;
        ImGui::GetStyle() = s;
    }

    // ------------------------------------------------------------------ small helpers

    void View::Hint(const char* text) const
    {
        if (!text || !*text || !ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
            return;
        }
        if (ImGui::BeginTooltip()) {
            ImGui::PushTextWrapPos(ImGui::GetFontSize() * 26.0f);
            ImGui::TextUnformatted(text);
            ImGui::PopTextWrapPos();
            ImGui::EndTooltip();
        }
    }

    void View::HintMark(const char* text) const
    {
        ImGui::SameLine(0.0f, ImGui::GetStyle().ItemInnerSpacing.x);
        ImGui::TextDisabled("(?)");
        Hint(text);
    }

    bool View::Check(const char* label, bool* value, const char* hint) const
    {
        const bool r = ImGui::Checkbox(label, value);
        Hint(hint);
        HintMark(hint);
        return r;
    }

    bool View::Button(const char* label, const char* hint) const
    {
        const bool r = ImGui::Button(label);
        Hint(hint);
        return r;
    }

    bool View::Confirm(const char* id, const char* text) const
    {
        bool yes = false;
        ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
        if (ImGui::BeginPopupModal(id, nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoTitleBar)) {
            ImGui::PushTextWrapPos(ImGui::GetFontSize() * 26.0f);
            ImGui::TextUnformatted(text);
            ImGui::PopTextWrapPos();
            ImGui::Spacing();
            if (ImGui::Button(Tr("Yes", "Да"), ImVec2(110.0f * scale_, 0.0f))) {
                yes = true;
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine();
            if (ImGui::Button(Tr("Cancel", "Отмена"), ImVec2(110.0f * scale_, 0.0f))) {
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }
        return yes;
    }

    void View::Edited()
    {
        unsaved_ = true;
        lastEdit_ = std::chrono::steady_clock::now();
    }

    void View::FlushSettings()
    {
        auto* api = host_.Api();
        if (unsaved_ && api) {
            saveFailed_ = !api->SaveSettings();
            unsaved_ = false;
        }
    }

    const FluggegecheimenAPI::SettingInfo* View::Info(const char* key)
    {
        if (infos_.empty()) {
            auto* api = host_.Api();
            for (std::uint32_t i = 0, n = api->GetSettingCount(); i < n; ++i) {
                FluggegecheimenAPI::SettingInfo info{};
                if (api->GetSettingInfo(i, &info)) {
                    infos_[info.name] = info;
                }
            }
        }
        const auto it = infos_.find(key);
        return it == infos_.end() ? nullptr : &it->second;
    }

    // printf format with the unit in the panel's language
    std::string View::Format(const Row& row) const
    {
        std::string f = row.format;
        if (f.ends_with(" s")) {
            f.replace(f.size() - 1, 1, Tr("s", "с"));
        } else if (f.ends_with(" d")) {
            f.replace(f.size() - 1, 1, Tr("days", "дн."));
        }
        return f;
    }

    std::string View::ValueText(const Row& row, float value) const
    {
        if (!*row.format) {
            return value != 0.0f ? Tr("on", "вкл") : Tr("off", "выкл");
        }
        char buf[64]{};
        std::snprintf(buf, sizeof(buf), Format(row).c_str(), static_cast<double>(value));
        return buf;
    }

    // ------------------------------------------------------------------ window

    bool View::Draw(float width, float height, float scale)
    {
        scale_ = scale;
        const ImVec2 size{ std::min(800.0f * scale, width * 0.96f), std::min(640.0f * scale, height * 0.92f) };
        ImGui::SetNextWindowSize(size, ImGuiCond_Appearing);
        ImGui::SetNextWindowPos(ImVec2(width * 0.02f, height * 0.04f), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSizeConstraints(ImVec2(std::min(560.0f * scale, width), std::min(320.0f * scale, height)), ImVec2(width, height));
        bool open = true;
        if (!ImGui::Begin(Tr("Fluggegecheimen: destruction settings###fg_panel", "Fluggegecheimen: настройки разрушений###fg_panel"), &open,
                          ImGuiWindowFlags_NoCollapse)) {
            ImGui::End();
            return open;
        }

        const char* langHint = Tr("Language of this panel and of the framework's messages in the game.", "Язык этой панели и сообщений мода в игре.");
        if (ImGui::RadioButton("English", !cfg.russian) && cfg.russian) {
            cfg.russian = false;
            ConfigChanged();
        }
        Hint(langHint);
        ImGui::SameLine();
        if (ImGui::RadioButton("Русский", cfg.russian) && !cfg.russian) {
            cfg.russian = true;
            ConfigChanged();
        }
        Hint(langHint);
        ImGui::SameLine(0.0f, 24.0f * scale_);
        if (Check(Tr("Advanced settings", "Расширенные настройки"), &cfg.advanced,
                  Tr("Shows the rarely needed settings on every tab. They work the same whether shown or not.",
                     "Показывает редкие настройки на всех вкладках. Действуют они одинаково, видны они или нет."))) {
            ConfigChanged();
        }

        if (!host_.Api()) {
            ImGui::Separator();
            DrawProblem();
            ImGui::End();
            return open;
        }

        const float footer = ImGui::GetFrameHeightWithSpacing() * 1.0f + ImGui::GetTextLineHeightWithSpacing() + ImGui::GetStyle().ItemSpacing.y * 2.0f;
        if (ImGui::BeginTabBar("tabs", ImGuiTabBarFlags_FittingPolicyScroll)) {
            const char* names[7] = { Tr("Main###t0", "Главное###t0"),           Tr("Breaking###t1", "Разрушение###t1"),
                                     Tr("Elements & gear###t2", "Стихии и броня###t2"), Tr("World###t3", "Мир###t3"),
                                     Tr("Inspector###t4", "Инспектор###t4"),    Tr("Exclusions###t5", "Исключения###t5"),
                                     Tr("Panel###t6", "Панель###t6") };
            const char* hints[7] = {
                Tr("What breaks and how tough it is.", "Что ломается и насколько оно прочное."),
                Tr("How plants, trees, rocks and other things fall apart; dents.", "Как распадаются растения, деревья, камни и другие предметы; вмятины."),
                Tr("Fire, frost and lightning; dents in armour and shields.", "Огонь, мороз и молния; вмятины на броне и щитах."),
                Tr("Debris physics, loot, saves and protected objects.", "Физика обломков, добыча, сохранения и защищённые предметы."),
                Tr("What the object in front of you is, and the highlight of what breaks.", "Что за предмет перед вами, и подсветка того, что ломается."),
                Tr("What broke lately, and the list of things that never break.", "Что недавно сломалось и список того, что никогда не ломается."),
                Tr("Hotkeys, size of the panel, log.", "Горячие клавиши, размер панели, журнал."),
            };
            for (int t = 0; t < 7; ++t) {
                const bool active = ImGui::BeginTabItem(names[t], nullptr, openTab == t ? ImGuiTabItemFlags_SetSelected : 0);
                Hint(hints[t]);
                if (!active) {
                    continue;
                }
                if (ImGui::BeginChild(std::format("body{}", t).c_str(), ImVec2(0.0f, -footer))) {
                    switch (t) {
                    case 4: DrawInspector(); break;
                    case 5: DrawExclusions(); break;
                    case 6: DrawPanelTab(); break;
                    default: DrawSettingsTab(t); break;
                    }
                }
                ImGui::EndChild();
                ImGui::EndTabItem();
            }
            openTab = -1;
            ImGui::EndTabBar();
        }
        DrawFooter();
        ImGui::End();

        if (unsaved_ && !ImGui::IsAnyItemActive() && std::chrono::steady_clock::now() - lastEdit_ > std::chrono::seconds(1)) {
            FlushSettings();
        }
        return open;
    }

    void View::DrawProblem()
    {
        ImGui::PushTextWrapPos(0.0f);
        switch (host_.GetProblem()) {
        case ViewHost::Problem::Waiting:
            ImGui::TextUnformatted(Tr("Waiting for the game to finish loading...", "Ждём, пока игра загрузится..."));
            break;
        case ViewHost::Problem::Idle:
            ImGui::TextColored(kRed, "%s", Tr("The old full Fluggegecheimen mod is installed.", "Установлен старый полный мод Fluggegecheimen."));
            ImGui::TextUnformatted(Tr("While Fluggegecheimen.dll is there, FluggegecheimenCore stays idle and this panel has nothing to control. "
                                      "Remove or disable the old mod and restart the game.",
                                      "Пока есть Fluggegecheimen.dll, FluggegecheimenCore не работает, и панели нечем управлять. "
                                      "Удалите или отключите старый мод и перезапустите игру."));
            break;
        case ViewHost::Problem::TooOld:
            ImGui::TextColored(kRed, "%s", Tr("FluggegecheimenCore is too old.", "FluggegecheimenCore слишком старый."));
            ImGui::TextUnformatted(Tr("This panel needs version 1.9.0 or newer. Update FluggegecheimenCore and restart the game.",
                                      "Панели нужна версия 1.9.0 или новее. Обновите FluggegecheimenCore и перезапустите игру."));
            break;
        default:
            ImGui::TextColored(kRed, "%s", Tr("FluggegecheimenCore was not found.", "FluggegecheimenCore не найден."));
            ImGui::TextUnformatted(Tr("This mod is only the control panel. Install FluggegecheimenCore 1.9.0 or newer and restart the game.",
                                      "Этот мод — только панель управления. Установите FluggegecheimenCore 1.9.0 или новее и перезапустите игру."));
            break;
        }
        ImGui::PopTextWrapPos();
    }

    // ------------------------------------------------------------------ settings

    void View::DrawRow(const Row& row, const FluggegecheimenAPI::SettingInfo& info)
    {
        auto* api = host_.Api();
        float value = 0.0f;
        if (!api->GetSetting(row.key, &value)) {
            return;
        }
        bool enabled = true;
        if (row.parent) {
            float p = 1.0f;
            enabled = !api->GetSetting(row.parent, &p) || p != 0.0f;
        }
        const bool isDefault = std::abs(value - info.defaultValue) <= 1e-4f * std::max(1.0f, std::abs(info.defaultValue));
        const std::string hint = std::format("{}\n\n{}: {}{}", row.hint.Get(cfg.russian), Tr("Default", "По умолчанию"), ValueText(row, info.defaultValue),
                                             isDefault ? "" : Tr("  (right click: set it)", "  (правый клик: вернуть)"));

        ImGui::PushID(row.key);
        ImGui::BeginDisabled(!enabled);
        const auto text = [&]() {
            ImGui::PushStyleColor(ImGuiCol_Text, isDefault ? ImGui::GetStyleColorVec4(ImGuiCol_Text) : kGold);
        };
        bool changed = false;
        if (info.type == FluggegecheimenAPI::SettingType::Bool) {
            bool on = value != 0.0f;
            text();
            changed = ImGui::Checkbox(row.label.Get(cfg.russian), &on);
            ImGui::PopStyleColor();
            value = on ? 1.0f : 0.0f;
        } else {
            ImGui::SetNextItemWidth(std::max(140.0f * scale_, ImGui::GetContentRegionAvail().x * 0.42f));
            const bool wide = row.uiMin > 0.0f && row.uiMax / row.uiMin >= 200.0f;  // 1-1000: small values need room too
            changed = ImGui::SliderFloat("##v", &value, row.uiMin, row.uiMax, Format(row).c_str(), wide ? ImGuiSliderFlags_Logarithmic : 0);
        }
        const auto mouse = [&]() {
            Hint(hint.c_str());
            if (enabled && !isDefault && ImGui::IsItemClicked(ImGuiMouseButton_Right)) {
                value = info.defaultValue;
                changed = true;
            }
        };
        mouse();
        if (info.type != FluggegecheimenAPI::SettingType::Bool) {
            ImGui::SameLine();
            text();
            ImGui::TextUnformatted(row.label.Get(cfg.russian));
            ImGui::PopStyleColor();
            mouse();
        }
        HintMark(hint.c_str());
        ImGui::EndDisabled();
        ImGui::PopID();
        if (changed && api->SetSetting(row.key, value)) {
            Edited();
        }
    }

    void View::DrawSettingsTab(int tab)
    {
        const auto groups = Groups();
        for (int g = 0; g < static_cast<int>(groups.size()); ++g) {
            if (static_cast<int>(groups[g].tab) != tab) {
                continue;
            }
            std::vector<const Row*> rows;
            bool                    hidden = false;
            for (const auto& row : Rows()) {
                if (row.group == g && Info(row.key)) {
                    if (row.advanced && !cfg.advanced) {
                        hidden = true;
                    } else {
                        rows.push_back(&row);
                    }
                }
            }
            if (rows.empty()) {
                continue;
            }
            ImGui::SeparatorText(groups[g].title.Get(cfg.russian));
            if (hidden) {
                Hint(Tr("There are more settings here: tick \"Advanced settings\" above.", "Здесь есть ещё настройки: отметьте «Расширенные настройки» вверху."));
            }
            ImGui::PushID(g);
            // switches side by side, sliders one per line
            for (std::size_t i = 0; i < rows.size();) {
                std::size_t n = i;
                while (n < rows.size() && !*rows[n]->format) {
                    ++n;
                }
                if (n - i >= 2 && ImGui::GetContentRegionAvail().x > 520.0f * scale_) {
                    if (ImGui::BeginTable("sw", 2, ImGuiTableFlags_SizingStretchSame)) {
                        for (; i < n; ++i) {
                            ImGui::TableNextColumn();
                            DrawRow(*rows[i], *Info(rows[i]->key));
                        }
                        ImGui::EndTable();
                    }
                    i = n;
                } else {
                    DrawRow(*rows[i], *Info(rows[i]->key));
                    ++i;
                }
            }
            ImGui::PopID();
            if (g == 0) {
                float hits = 1.0f;
                if (host_.Api()->GetSetting("bGameHitDetection", &hits) && hits == 0.0f) {
                    ImGui::PushTextWrapPos(0.0f);
                    ImGui::TextColored(kYellow, "%s", Tr("Your own hits do no damage now: only other mods can break things.",
                                                         "Сейчас ваши удары ничего не ломают: ломать могут только другие моды."));
                    ImGui::PopTextWrapPos();
                }
            }
        }
        if (tab == 3 && cfg.advanced) {
            DrawOtherSettings();
        }
        ImGui::Spacing();
        ImGui::TextDisabled("%s", Tr("Gold name = changed. Right click = default. Ctrl + click on a slider = type a number.",
                                     "Золотое название = изменено. Правый клик = по умолчанию. Ctrl + клик по ползунку = ввести число."));
    }

    // Settings of a newer core this panel has no names for
    void View::DrawOtherSettings()
    {
        std::vector<Row> rows;
        Info("");
        for (const auto& [name, info] : infos_) {
            const auto known = Rows();
            const auto omitted = OmittedKeys();
            if (std::any_of(known.begin(), known.end(), [&](const Row& r) { return name == r.key; }) ||
                std::find(omitted.begin(), omitted.end(), name) != omitted.end()) {
                continue;
            }
            Row r{};
            r.key = info.name;
            r.uiMin = info.minValue;
            r.uiMax = info.maxValue;
            r.format = info.type == FluggegecheimenAPI::SettingType::Bool ? "" : info.type == FluggegecheimenAPI::SettingType::Int ? "%.0f" : "%.3f";
            r.label = { info.name, info.name };
            r.hint = { "A setting of a newer FluggegecheimenCore. Its ini explains it; an update of this panel will name it.",
                       "Настройка более новой версии FluggegecheimenCore. Пояснение есть в его ini; название появится с обновлением панели." };
            rows.push_back(r);
        }
        if (rows.empty()) {
            return;
        }
        ImGui::SeparatorText(Tr("New in the core", "Новое в ядре"));
        for (const auto& r : rows) {
            DrawRow(r, *Info(r.key));
        }
    }

    // ------------------------------------------------------------------ inspector

    void View::DrawInspector()
    {
        ImGui::SeparatorText(Tr("Highlight", "Подсветка"));
        bool changed = Check(Tr("Highlight objects around you", "Подсвечивать предметы вокруг"), &cfg.highlight,
                             Tr("Tints the objects near you by what can happen to them. Click a tinted object in the world to select it.",
                                "Подкрашивает предметы рядом с вами: видно, что с ними может случиться. Клик по подкрашенному предмету выбирает его."));
        if (!cfg.highlight) {
            selected = 0;
        }
        ImGui::BeginDisabled(!cfg.highlight);
        changed |= Check(Tr("Show also what does not break", "Показывать и то, что не ломается"), &cfg.highlightProtected,
                         Tr("Red: protected, switched off, too big or part of a building. Off: only breakable and excluded objects are tinted.",
                            "Красным: защищённое, выключенное, слишком большое или часть постройки. Если снять: подкрашивается только ломаемое и исключённое."));
        changed |= Check(Tr("Keep it when the panel is closed", "Оставлять после закрытия панели"), &cfg.highlightKeep,
                         Tr("The tint stays in the world while you play. Off: it goes away with the panel.", "Подсветка остаётся в мире, пока вы играете. Если снять: исчезает вместе с панелью."));
        ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x * 0.42f);
        ImGui::SliderFloat("##range", &cfg.highlightRange, 200.0f, 6000.0f, "%.0f");
        changed |= ImGui::IsItemDeactivatedAfterEdit();
        const char* rangeHint = Tr("How far from you objects are tinted, in game units (100 is about 1.4 m). Far ranges cost performance in towns.",
                                   "На каком расстоянии подкрашивать предметы, в игровых единицах (100 — примерно 1,4 м). Большое расстояние нагружает ПК в городах.");
        Hint(rangeHint);
        ImGui::SameLine();
        ImGui::TextUnformatted(Tr("Distance", "Расстояние"));
        HintMark(rangeHint);
        ImGui::EndDisabled();
        if (changed) {
            ConfigChanged();
        }
        if (cfg.highlight) {
            const auto legend = [&](const ImVec4& color, const char* text, const char* hint, bool sameLine = true) {
                if (sameLine) {
                    ImGui::SameLine(0.0f, 14.0f * scale_);
                }
                ImGui::TextColored(color, "%s", text);
                Hint(hint);
            };
            legend(kGreen, Tr("green: breaks", "зелёный: ломается"), Tr("Breaks when its health runs out.", "Сломается, когда кончится здоровье."), false);
            legend(kYellow, Tr("yellow: chips", "жёлтый: крошится"), Tr("A big rock: pieces come off, the rock stays.", "Крупный камень: куски отлетают, сам камень остаётся."));
            legend(kRed, Tr("red: does not break", "красный: не ломается"), Tr("Select it to see the reason.", "Выберите его, чтобы увидеть причину."));
            legend(kViolet, Tr("violet: excluded", "фиолетовый: исключён"), Tr("In your list on the Exclusions tab.", "В вашем списке на вкладке «Исключения»."));
            legend(kCyan, Tr("cyan: selected", "голубой: выбран"), Tr("The object described below.", "Предмет, описанный ниже."));
        }

        ImGui::SeparatorText(selected ? Tr("Selected object", "Выбранный предмет") : Tr("Object under the crosshair", "Предмет под прицелом"));
        Hint(Tr("The crosshair is the middle of the screen. Hold the right mouse button outside the panel to look around, walk with the usual keys.",
                "Прицел — это середина экрана. Чтобы осмотреться, зажмите правую кнопку мыши вне панели, ходить можно обычными клавишами."));
        if (selected && Button(Tr("Back to the crosshair", "Вернуться к прицелу"), Tr("Drops the selection and shows what is under the crosshair again.", "Снимает выбор и снова показывает то, что под прицелом."))) {
            selected = 0;
        }

        FluggegecheimenAPI::RefInfo info{};
        if (!host_.GetInspected(info)) {
            ImGui::TextDisabled("%s", Tr("Nothing within reach (about 8 m).", "Рядом ничего нет (примерно 8 м)."));
            return;
        }
        const std::string_view reason = info.reason;
        const bool             excluded = reason == "Blacklisted";
        ImGui::TextColored(kGold, "%s", BestName(info.name, info.editorID, info.model).c_str());
        ImGui::SameLine();
        const Text  why = ReasonText(reason);
        const char* whyText = why.en ? why.Get(cfg.russian) : info.reason;
        if (info.broken) {
            ImGui::TextColored(kYellow, "%s", Tr("broken", "сломано"));
        } else if (info.chipsOnly) {
            ImGui::TextColored(kYellow, "%s", Tr("only chips come off", "только крошится"));
        } else if (info.breakable) {
            ImGui::TextColored(kGreen, "%s", Tr("breaks", "ломается"));
        } else {
            ImGui::TextColored(excluded ? kViolet : kRed, "%s: %s", Tr("does not break", "не ломается"), whyText);
        }
        Hint(Tr("Whether hits can break it, and if not, why.", "Можно ли это сломать, а если нет, то почему."));

        if (ImGui::BeginTable("info", 2, ImGuiTableFlags_SizingFixedFit)) {
            const auto line = [&](const char* name, const std::string& value, const char* hint) {
                if (value.empty()) {
                    return;
                }
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                ImGui::TextDisabled("%s", name);
                Hint(hint);
                ImGui::TableNextColumn();
                ImGui::TextWrapped("%s", value.c_str());
                Hint(hint);
            };
            ImGui::TableSetupColumn("n");
            ImGui::TableSetupColumn("v", ImGuiTableColumnFlags_WidthStretch);
            if (info.breakable) {
                line(Tr("Kind", "Вид"), KindText(static_cast<std::uint32_t>(info.kind)).Get(cfg.russian),
                     Tr("Decides which health and which switch on the Main tab it uses.", "Определяет, какое здоровье и какой переключатель с вкладки «Главное» действует."));
                line(Tr("Health", "Здоровье"), std::format("{:.0f} / {:.0f}", info.health, info.maxHealth), Tr("Damage it can still take.", "Сколько урона ещё выдержит."));
            }
            if (info.size > 0.0f) {
                line(Tr("Size", "Размер"), std::format("{:.0f}", info.size), Tr("Diagonal in game units.", "Диагональ в игровых единицах."));
            }
            if (info.dents > 0) {
                line(Tr("Dents", "Вмятины"), std::to_string(info.dents), Tr("Dents made by hits so far.", "Сколько вмятин оставили удары."));
            }
            if (info.lostBoughs > 0) {
                line(Tr("Lost branches", "Сбито веток"), std::to_string(info.lostBoughs), Tr("Branches knocked off this plant.", "Сколько веток сбито с этого растения."));
            }
            line(Tr("Model", "Модель"), info.model, Tr("The model file. Exclusions work by model: all objects with it stop breaking.", "Файл модели. Исключения действуют по модели: перестают ломаться все предметы с ней."));
            line(Tr("Editor ID", "Имя в редакторе"), info.editorID, Tr("Name in the Creation Kit.", "Название в Creation Kit."));
            line(Tr("From", "Из файла"), info.plugin, Tr("The plugin file the object comes from.", "Файл плагина, из которого взят предмет."));
            line("ID", std::format("{} ({} {})", Hex(info.refFormID), Tr("base", "база"), Hex(info.baseFormID)),
                 Tr("For the console: prid <first number>.", "Для консоли: prid <первое число>."));
            ImGui::EndTable();
        }

        if (info.model[0] != '\0' && (info.breakable || excluded || info.broken)) {
            if (!excluded) {
                if (Button(Tr("Never break this", "Не ломать такое"), Tr("Adds the model to the exclusions: no object with this model breaks any more.", "Добавляет модель в исключения: ни один предмет с этой моделью больше не ломается."))) {
                    host_.SetExcluded(info.model, true, 0);
                }
            } else if (Button(Tr("Allow breaking again", "Снова разрешить ломать"), Tr("Takes the model off the exclusions.", "Убирает модель из исключений."))) {
                host_.SetExcluded(info.model, false, 0);
            }
            ImGui::SameLine();
        }
        ImGui::BeginDisabled(!info.broken && info.dents <= 0 && info.lostBoughs <= 0 && info.health >= info.maxHealth);
        if (Button(Tr("Repair", "Починить"), Tr("Makes this object whole: dents, lost branches and damage are gone.", "Делает предмет целым: убирает вмятины, сбитые ветки и полученный урон."))) {
            host_.Api()->RestoreRef(info.refFormID);
        }
        ImGui::EndDisabled();
    }

    // ------------------------------------------------------------------ exclusions

    void View::DrawExclusions()
    {
        auto*      api = host_.Api();
        const auto now = std::chrono::steady_clock::now();
        if (now - lastJournal_ > std::chrono::milliseconds(500)) {
            lastJournal_ = now;
            host_.RefreshJournal();
        }

        ImGui::SeparatorText(Tr("Broken lately", "Недавно сломано"));
        Hint(Tr("Everything that broke since the game was started, newest first (up to 100).", "Всё, что сломалось с запуска игры, новое сверху (до 100)."));
        if (Check(Tr("Bring the object back when I exclude it", "Возвращать предмет при добавлении в исключения"), &cfg.restoreOnExclude,
                  Tr("\"Never break\" then also makes the broken object whole. Off: it stays broken, only the next ones are safe.",
                     "Кнопка «Не ломать» заодно чинит сломанный предмет. Если снять: он останется сломанным, защищены будут только следующие."))) {
            ConfigChanged();
        }
        const auto entries = host_.GetJournal().Snapshot();
        if (!entries.empty()) {
            ImGui::SameLine(0.0f, 20.0f * scale_);
            if (ImGui::SmallButton(Tr("Clear the list", "Очистить список"))) {
                host_.GetJournal().Clear();
            }
            Hint(Tr("Only empties this list. Nothing in the world changes.", "Только очищает этот список. В мире ничего не меняется."));
        }

        const float listHeight = std::max(ImGui::GetContentRegionAvail().y * 0.55f, 120.0f * scale_);
        if (entries.empty()) {
            ImGui::TextDisabled("%s", Tr("Nothing broke yet. Break something and it appears here.", "Пока ничего не сломано. Сломайте что-нибудь, и оно появится здесь."));
        } else if (ImGui::BeginTable("journal", 2, ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_ScrollY, ImVec2(0.0f, listHeight))) {
            ImGui::TableSetupColumn("what", ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableSetupColumn("do", ImGuiTableColumnFlags_WidthFixed);
            for (const auto& e : entries) {
                ImGui::PushID(static_cast<int>(e.refFormID));
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                const std::string name = BestName(e.name, e.editorID, e.model);
                ImGui::TextColored(kGold, "%s", name.c_str());
                const std::string details =
                    std::format("{}: {}\n{}: {}\n{}: {}\n{}: {}\n{}: {}\nID: {} ({} {})", Tr("Name", "Название"), name, Tr("Model", "Модель"),
                                e.model.empty() ? "?" : e.model, Tr("Editor ID", "Имя в редакторе"), e.editorID.empty() ? "?" : e.editorID, Tr("From", "Из файла"),
                                e.plugin.empty() ? "?" : e.plugin, Tr("Size", "Размер"), e.size > 0.0f ? std::format("{:.0f}", e.size) : "?", Hex(e.refFormID),
                                Tr("base", "база"), Hex(e.baseFormID));
                Hint(details.c_str());
                ImGui::SameLine();
                std::string what = std::format("{}  {}", KindText(e.kind).Get(cfg.russian), e.gameTime);
                if (e.branchOnly) {
                    what += std::format("  {}: {}", Tr("branches knocked off", "сбито веток"), e.times);
                }
                ImGui::TextDisabled("%s", what.c_str());
                Hint(Tr("Kind of the object and the time in the game when it broke.", "Вид предмета и игровое время, когда он сломался."));
                ImGui::TextDisabled("%s", e.model.empty() ? "?" : e.model.c_str());
                Hint(details.c_str());

                ImGui::TableNextColumn();
                ImGui::BeginDisabled(e.model.empty());
                if (e.excluded) {
                    if (Button(Tr("Allow again", "Разрешить"), Tr("Takes this model off the exclusions: it can break again.", "Убирает эту модель из исключений: она снова ломается."))) {
                        host_.SetExcluded(e.model, false, 0);
                    }
                } else if (Button(Tr("Never break", "Не ломать"), Tr("Adds this model to the exclusions: no object with it breaks any more. Takes effect at once and stays after a restart.",
                                                                     "Добавляет эту модель в исключения: предметы с ней больше не ломаются. Действует сразу и сохраняется после перезапуска."))) {
                    host_.SetExcluded(e.model, true, cfg.restoreOnExclude && e.canRestore ? e.refFormID : 0);
                }
                ImGui::EndDisabled();
                ImGui::SameLine();
                ImGui::BeginDisabled(!e.canRestore);
                if (Button(Tr("Bring back", "Вернуть"), Tr("Makes this one object whole again. It can still break later.", "Возвращает этот предмет целым. Потом его снова можно сломать."))) {
                    api->RestoreRef(e.refFormID);
                    host_.RefreshJournal();
                }
                ImGui::EndDisabled();
                ImGui::PopID();
            }
            ImGui::EndTable();
        }

        const auto count = api->GetExclusionCount();
        ImGui::SeparatorText(std::format("{} ({})###ex", Tr("Never breaks", "Никогда не ломается"), count).c_str());
        Hint(Tr("Models you excluded. Kept in FluggegecheimenCore_blacklist.txt.", "Исключённые вами модели. Хранятся в FluggegecheimenCore_blacklist.txt."));
        if (count == 0) {
            ImGui::PushTextWrapPos(0.0f);
            ImGui::TextDisabled("%s", Tr("The list is empty. Add things with \"Never break\" above, on the Inspector tab, or with the hotkey from the Panel tab.",
                                         "Список пуст. Добавляйте кнопкой «Не ломать» выше, на вкладке «Инспектор» или горячей клавишей с вкладки «Панель»."));
            ImGui::PopTextWrapPos();
            return;
        }
        std::string remove;
        if (ImGui::BeginChild("exclusions", ImVec2(0.0f, std::max(ImGui::GetContentRegionAvail().y, 90.0f * scale_)), ImGuiChildFlags_Borders)) {
            for (std::uint32_t i = 0; i < count; ++i) {
                char model[512]{};
                if (!api->GetExclusion(i, model, sizeof(model))) {
                    continue;
                }
                ImGui::PushID(static_cast<int>(i));
                if (ImGui::SmallButton(Tr("Remove", "Убрать"))) {
                    remove = model;
                }
                Hint(Tr("Objects with this model can break again.", "Предметы с этой моделью снова могут ломаться."));
                ImGui::SameLine();
                ImGui::TextUnformatted(model);
                ImGui::PopID();
            }
        }
        ImGui::EndChild();
        if (!remove.empty()) {
            host_.SetExcluded(remove, false, 0);
        }
    }

    // ------------------------------------------------------------------ panel tab, footer

    void View::DrawPanelTab()
    {
        ImGui::SeparatorText(Tr("Hotkeys", "Горячие клавиши"));
        if (capture_ != 0) {
            if (const int vk = host_.TakeCaptured(); vk > 0) {
                if (capture_ == 1) {
                    cfg.menuVK = vk;
                    host_.HeldModifiers(cfg.menuCtrl, cfg.menuShift, cfg.menuAlt);
                } else {
                    cfg.excludeVK = vk;
                }
                capture_ = 0;
                ConfigChanged();
            } else if (!host_.IsCapturing()) {
                capture_ = 0;  // Esc
            }
        }
        const auto hotkey = [&](int which, const std::string& keys, const char* label, const char* hint) {
            ImGui::PushID(which);
            const std::string text = capture_ == which ? Tr("Press the new key... (Esc: cancel)", "Нажмите новую клавишу... (Esc — отмена)") : keys;
            if (ImGui::Button(std::format("{}###key", text).c_str(), ImVec2(260.0f * scale_, 0.0f))) {
                capture_ = which;
                host_.StartCapture();
            }
            Hint(hint);
            ImGui::SameLine();
            ImGui::TextUnformatted(label);
            HintMark(hint);
            ImGui::PopID();
        };
        hotkey(1, std::string(cfg.menuCtrl ? "Ctrl + " : "") + (cfg.menuShift ? "Shift + " : "") + (cfg.menuAlt ? "Alt + " : "") + KeyName(cfg.menuVK),
               Tr("Open and close this panel", "Открыть и закрыть панель"),
               Tr("Click, then press the new key together with Ctrl, Shift or Alt if you want them.", "Нажмите кнопку, затем новую клавишу, при желании вместе с Ctrl, Shift или Alt."));
        hotkey(2, cfg.excludeVK ? "Shift + " + KeyName(cfg.excludeVK) : Tr("off", "выключено"), Tr("Never break what is under the crosshair", "Не ломать то, что под прицелом"),
               Tr("Works without opening the panel: the object under the crosshair goes to the exclusions. Always together with Shift.",
                  "Работает без открытия панели: предмет под прицелом попадает в исключения. Всегда вместе с Shift."));
        if (cfg.excludeVK) {
            ImGui::SameLine();
            if (ImGui::SmallButton(Tr("Switch off", "Выключить"))) {
                cfg.excludeVK = 0;
                ConfigChanged();
            }
            Hint(Tr("No hotkey for exclusions. Click the key button to set one again.", "Без горячей клавиши для исключений. Чтобы задать снова, нажмите кнопку с клавишей."));
        }

        ImGui::SeparatorText(Tr("Look", "Вид"));
        const char* sizeHint = Tr("Size of the text and the window. The far left (automatic) follows the screen height.", "Размер текста и окна. Крайнее левое положение (авто) — по высоте экрана.");
        static float s_scale = -1.0f;
        if (s_scale < 0.0f) {
            s_scale = cfg.scale <= 0.0f ? 0.5f : cfg.scale;
        }
        ImGui::SetNextItemWidth(260.0f * scale_);
        const std::string fmt = s_scale < 0.55f ? Tr("automatic", "авто") : std::string("%.2f");
        ImGui::SliderFloat("##scale", &s_scale, 0.5f, 3.0f, fmt.c_str());
        Hint(sizeHint);
        if (ImGui::IsItemDeactivatedAfterEdit()) {  // not while dragging: the slider would run away from the mouse
            cfg.scale = s_scale < 0.55f ? 0.0f : s_scale;
            ConfigChanged();
        }
        if (!ImGui::IsItemActive()) {
            s_scale = cfg.scale <= 0.0f ? 0.5f : cfg.scale;
        }
        ImGui::SameLine();
        ImGui::TextUnformatted(Tr("Size of the panel", "Размер панели"));
        HintMark(sizeHint);

        ImGui::SeparatorText(Tr("For bug reports", "Для сообщений об ошибках"));
        auto* api = host_.Api();
        float log = 0.0f;
        if (api->GetSetting("bDebugLog", &log)) {
            bool on = log != 0.0f;
            if (Check(Tr("Detailed log", "Подробный журнал"), &on,
                      Tr("Writes every dent, hit on gear and piece to FluggegecheimenCore.log (Documents\\My Games\\Skyrim Special Edition\\SKSE). Switch it on before repeating a problem, then send the file.",
                         "Записывает каждую вмятину, удар по снаряжению и обломок в FluggegecheimenCore.log (Документы\\My Games\\Skyrim Special Edition\\SKSE). Включите перед повторением проблемы, затем пришлите файл."))) {
                api->SetSetting("bDebugLog", on ? 1.0f : 0.0f);
                Edited();
            }
        }
        FluggegecheimenAPI::Stats stats{};
        stats.structSize = sizeof(stats);
        api->GetStats(&stats);
        ImGui::TextDisabled("%s", std::format("{}: {}   {}: {}   {}: {}   {}: {}", Tr("Pieces in the world", "Обломков в мире"), stats.activePieces, Tr("stumps", "пней"), stats.stumps,
                                              Tr("broken objects in the save", "сломанных предметов в сохранении"), stats.brokenObjects, Tr("models in memory", "моделей в памяти"),
                                              stats.cachedMeshes).c_str());
        Hint(Tr("What the framework holds right now.", "Что мод держит в памяти прямо сейчас."));
        ImGui::TextDisabled("Fluggegecheimen Panel %s", Version::STRING.data());
        Hint(Tr("Version of this panel.", "Версия этой панели."));
    }

    void View::DrawFooter()
    {
        auto* api = host_.Api();
        ImGui::Separator();
        if (Button(Tr("Repair the world", "Починить мир"), Tr("Brings back everything broken, removes dents and debris. Your settings and exclusions stay.",
                                                                  "Возвращает всё сломанное, убирает вмятины и обломки. Настройки и исключения остаются."))) {
            ImGui::OpenPopup("repair");
        }
        ImGui::SameLine();
        if (Button(Tr("Clear debris", "Убрать обломки"), Tr("Removes the pieces lying around, and the stumps. Broken objects stay broken.", "Убирает лежащие обломки и пни. Сломанное остаётся сломанным."))) {
            api->ClearPieces();
        }
        ImGui::SameLine();
        if (Button(Tr("Default settings", "Настройки по умолчанию"), Tr("Sets every destruction setting back. Language, hotkeys and exclusions stay.",
                                                                        "Сбрасывает все настройки разрушений. Язык, горячие клавиши и исключения остаются."))) {
            ImGui::OpenPopup("defaults");
        }
        ImGui::SameLine();
        if (Button(Tr("Reread the ini", "Перечитать ini"), Tr("Loads FluggegecheimenCore.ini again, for example after you edited it by hand.", "Снова загружает FluggegecheimenCore.ini, например после правки вручную."))) {
            FlushSettings();
            saveFailed_ = false;
            api->ReloadSettings();
        }
        if (Confirm("repair", Tr("Bring back everything that was broken, and remove all dents and debris?", "Вернуть всё сломанное и убрать все вмятины и обломки?"))) {
            api->RestoreAll();
        }
        if (Confirm("defaults", Tr("Set all destruction settings back to their defaults? Your current values will be lost.",
                                   "Вернуть все настройки разрушений к значениям по умолчанию? Текущие значения пропадут."))) {
            api->ResetSettings();
            Edited();
        }
        if (saveFailed_) {
            ImGui::TextColored(kRed, "%s", Tr("FluggegecheimenCore.ini could not be saved. Changes work until you close the game.", "Не удалось сохранить FluggegecheimenCore.ini. Изменения действуют до выхода из игры."));
        } else {
            ImGui::TextDisabled("%s", unsaved_ ? Tr("Changed, saving...", "Изменено, сохраняю...") : Tr("Changes work at once and are saved by themselves.", "Изменения действуют сразу и сохраняются сами."));
        }
        Hint(Tr("Destruction settings go to FluggegecheimenCore.ini, the panel's own to FluggegecheimenPanel.ini.", "Настройки разрушений хранятся в FluggegecheimenCore.ini, настройки панели — в FluggegecheimenPanel.ini."));
    }
}
