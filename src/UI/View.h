// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "FluggegecheimenAPI.h"
#include "Journal.h"
#include "PanelConfig.h"

#include <chrono>
#include <map>
#include <string>
#include <vector>

namespace FluggegecheimenPanel
{
    struct Row;
}

namespace FluggegecheimenPanel::UI
{
    // What the window needs from the outside (the game, or the preview program)
    class ViewHost
    {
    public:
        enum class Problem { None, Waiting, NotInstalled, TooOld, Idle };

        virtual ~ViewHost() = default;
        virtual FluggegecheimenAPI::IV6* Api() = 0;
        virtual Problem GetProblem() = 0;
        virtual Journal& GetJournal() = 0;
        virtual void RefreshJournal() = 0;
        virtual void SetExcluded(const std::string& model, bool excluded, std::uint32_t restoreRef) = 0;
        // Object under the crosshair, or the selected one; false: none
        virtual bool GetInspected(FluggegecheimenAPI::RefInfo& out) = 0;
        virtual void ConfigChanged(const PanelConfig& cfg) = 0;  // save it, apply highlight and language
        virtual void StartCapture() = 0;
        virtual bool IsCapturing() = 0;
        virtual int  TakeCaptured() = 0;  // virtual key, -1 = none
        virtual void HeldModifiers(bool& ctrl, bool& shift, bool& alt) = 0;
    };

    // The window itself: plain ImGui, no game code
    class View
    {
    public:
        explicit View(ViewHost& host) : host_(host) {}

        PanelConfig   cfg;
        std::uint32_t selected{ 0 };    // object picked by a click, 0 = follow the crosshair
        int           openTab{ -1 };    // tab to bring to front once (0..6)

        static void AddFonts();  // the ImGui context must be current
        void ApplyStyle(float scale) const;
        // false: the window's X was pressed
        bool Draw(float width, float height, float scale);
        void FlushSettings();  // writes unsaved changes to the core's ini

    private:
        void DrawProblem();
        void DrawSettingsTab(int tab);
        void DrawRow(const Row& row, const FluggegecheimenAPI::SettingInfo& info);
        void DrawOtherSettings();
        void DrawInspector();
        void DrawExclusions();
        void DrawPanelTab();
        void DrawFooter();
        void ConfigChanged() { host_.ConfigChanged(cfg); }
        void Edited();
        const FluggegecheimenAPI::SettingInfo* Info(const char* key);
        [[nodiscard]] std::string Format(const Row& row) const;
        [[nodiscard]] std::string ValueText(const Row& row, float value) const;

        [[nodiscard]] const char* Tr(const char* en, const char* ru) const noexcept { return cfg.russian ? ru : en; }
        void Hint(const char* text) const;       // tooltip of the last item
        void HintMark(const char* text) const;   // the same behind a dim (?)
        bool Check(const char* label, bool* value, const char* hint) const;
        bool Button(const char* label, const char* hint) const;
        bool Confirm(const char* id, const char* text) const;

        ViewHost& host_;
        float     scale_{ 1.0f };
        bool      unsaved_{ false };
        bool      saveFailed_{ false };
        int       capture_{ 0 };  // 1 = panel key, 2 = exclusion key
        std::chrono::steady_clock::time_point lastEdit_{};
        std::chrono::steady_clock::time_point lastJournal_{};
        std::map<std::string, FluggegecheimenAPI::SettingInfo> infos_;
        char filter_[64]{};
    };
}
