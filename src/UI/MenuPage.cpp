// SPDX-License-Identifier: GPL-3.0-or-later
#include "UI/MenuPage.h"

#include "Rows.h"

#include <string>

namespace FluggegecheimenPanel::UI
{
    bool DrawMenuPage(const MenuDrawing& ui, const MenuPageState& state, const PanelConfig& cfg)
    {
        const bool ru = state.russian;
        const auto tr = [ru](const char* en, const char* rus) { return ru ? rus : en; };
        const auto hint = [&](const char* text) {
            constexpr int kAllowWhenDisabled = 1 << 10;  // ImGuiHoveredFlags_AllowWhenDisabled
            if (ui.IsItemHovered(kAllowWhenDisabled) && ui.BeginTooltip()) {
                ui.PushTextWrapPos(ui.GetFontSize() * 28.0f);
                ui.TextUnformatted(text, nullptr);
                ui.PopTextWrapPos();
                ui.EndTooltip();
            }
        };

        ui.PushTextWrapPos(0.0f);
        ui.BeginDisabled(!state.canOpen);
        const bool pressed = ui.Button(tr("Open the panel##fg", "Открыть панель##fg"), { 0.0f, 0.0f });
        ui.EndDisabled();
        hint(tr("Closes this menu and opens the Fluggegecheimen panel with all the settings, the inspector and the exclusions.",
                "Закрывает это меню и открывает панель Fluggegecheimen: все настройки, инспектор и исключения."));
        if (state.canOpen) {
            const std::string key = std::string(cfg.menuCtrl ? "Ctrl + " : "") + (cfg.menuShift ? "Shift + " : "") + (cfg.menuAlt ? "Alt + " : "") + KeyName(cfg.menuVK);
            ui.TextUnformatted((std::string(tr("Also opened in the game with ", "Открывается и в самой игре: ")) + key).c_str(), nullptr);
        } else {
            ui.TextUnformatted(tr("Load a game first: the panel does not open in the main menu.", "Сначала загрузите игру: в главном меню панель не открывается."), nullptr);
        }
        ui.Spacing();
        ui.Separator();
        ui.Spacing();

        if (!state.api) {
            ui.TextUnformatted(tr("No connection to FluggegecheimenCore 1.9.0 or newer. The panel tells the reason.",
                                  "Нет связи с FluggegecheimenCore 1.9.0 или новее. Причину покажет панель."), nullptr);
            ui.PopTextWrapPos();
            return pressed && state.canOpen;
        }
        for (const auto& row : Rows()) {
            float value = 0.0f;
            if (row.group != 0 || row.advanced || *row.format != '\0' || !state.api->GetSetting(row.key, &value)) {
                continue;
            }
            float parent = 1.0f;
            if (row.parent) {
                (void)state.api->GetSetting(row.parent, &parent);
            }
            bool on = value != 0.0f;
            ui.BeginDisabled(parent == 0.0f);
            const bool changed = ui.Checkbox((std::string(row.label.Get(ru)) + "##" + row.key).c_str(), &on);
            ui.EndDisabled();
            hint(row.hint.Get(ru));
            if (changed && state.api->SetSetting(row.key, on ? 1.0f : 0.0f)) {
                state.api->SaveSettings();
            }
        }
        ui.PopTextWrapPos();
        return pressed && state.canOpen;
    }
}
