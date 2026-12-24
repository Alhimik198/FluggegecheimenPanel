// SPDX-License-Identifier: GPL-3.0-or-later
#include "UI/MenuFramework.h"

#include "Core.h"
#include "UI/MenuPage.h"
#include "UI/Panel.h"

namespace FluggegecheimenPanel::UI
{
    namespace
    {
        MenuDrawing g_ui;
        void (*g_closeMenu)(){ nullptr };             // not in old versions of the framework
        void* (*g_getFont)(){ nullptr };
        const void* (*g_findGlyph)(void*, unsigned int){ nullptr };

        // The user can take Cyrillic out of the framework's font: English is better than question marks
        bool CanShowRussian()
        {
            if (!g_getFont || !g_findGlyph) {
                return true;
            }
            auto* font = g_getFont();
            return font && g_findGlyph(font, 0x0416) && g_findGlyph(font, 0x044F);  // Ж, я
        }

        void __stdcall Page()
        {
            auto&         panel = Panel::GetSingleton();
            const auto    cfg = panel.GetConfig();
            MenuPageState state;
            state.api = Core::GetSingleton().Api();
            state.russian = cfg.russian && CanShowRussian();
            state.canOpen = panel.CanOpen();
            if (DrawMenuPage(g_ui, state, cfg)) {
                // Not from inside the drawing of the menu that is about to close
                if (const auto* tasks = SKSE::GetTaskInterface()) {
                    tasks->AddTask([]() {
                        if (g_closeMenu) {
                            g_closeMenu();
                        }
                        Panel::GetSingleton().RequestOpen();
                    });
                }
            }
        }
    }

    void RegisterMenuFrameworkPage()
    {
        const auto dll = ::GetModuleHandleW(L"SKSEMenuFramework.dll");
        if (!dll) {
            spdlog::info("Menu framework: not installed, the panel has only its own key.");
            return;
        }
        const auto get = [dll](auto& fn, const char* name) { fn = reinterpret_cast<std::remove_reference_t<decltype(fn)>>(::GetProcAddress(dll, name)); };
        void (*addItem)(const char* path, void(__stdcall * draw)()){ nullptr };
        get(addItem, "AddSectionItem");
        get(g_closeMenu, "CloseMainMenu");
        get(g_getFont, "igGetFont");
        get(g_findGlyph, "ImFont_FindGlyphNoFallback");
        get(g_ui.Button, "igButton");
        get(g_ui.Checkbox, "igCheckbox");
        get(g_ui.TextUnformatted, "igTextUnformatted");
        get(g_ui.Separator, "igSeparator");
        get(g_ui.Spacing, "igSpacing");
        get(g_ui.BeginDisabled, "igBeginDisabled");
        get(g_ui.EndDisabled, "igEndDisabled");
        get(g_ui.IsItemHovered, "igIsItemHovered");
        get(g_ui.BeginTooltip, "igBeginTooltip");
        get(g_ui.EndTooltip, "igEndTooltip");
        get(g_ui.PushTextWrapPos, "igPushTextWrapPos");
        get(g_ui.PopTextWrapPos, "igPopTextWrapPos");
        get(g_ui.GetFontSize, "igGetFontSize");
        if (!addItem || !g_ui.Complete()) {
            spdlog::warn("Menu framework: this version lacks functions the page needs; the panel has only its own key.");
            return;
        }
        addItem("Fluggegecheimen/Panel", &Page);
        spdlog::info("Menu framework: page added{}.", g_closeMenu ? "" : " (it cannot close its menu by itself)");
    }
}
