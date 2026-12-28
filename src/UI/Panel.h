// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "FluggegecheimenAPI.h"
#include "PanelConfig.h"
#include "UI/View.h"

#include <functional>

struct ImGuiContext;

namespace FluggegecheimenPanel::UI
{
    // Connects the window (View) to the game: drawing, opening and closing, the inspector's data
    class Panel final : private ViewHost
    {
    public:
        static Panel& GetSingleton();

        void LoadConfig();
        [[nodiscard]] PanelConfig GetConfig() const;  // any thread

        bool InstallRenderHook();
        void RenderFrame();
        void OnConnected();   // main thread: language and highlight to the core
        void OnGameLoaded();  // main thread: a game was loaded or started

        void RequestToggle() noexcept { toggle_.store(true); }
        void RequestOpen() noexcept { show_.store(true); }
        void RequestTab(int tab) noexcept { tab_.store(tab); }  // brought to front with the next frame it is open
        [[nodiscard]] bool IsOpen() const noexcept { return open_.load(); }
        // Any thread: changes the panel's own settings before the next frame, as if done in the window
        void EditConfig(std::function<void(PanelConfig&)> edit);
        [[nodiscard]] static bool CanOpen();  // not in the main menu or while loading
        void RequestClose() noexcept { close_.store(true); }
        [[nodiscard]] bool WantsMouse() const noexcept { return wantsMouse_.load(); }

    private:
        Panel() : view_(*this) {}

        // ViewHost
        FluggegecheimenAPI::IV6* Api() override;
        Problem  GetProblem() override;
        Journal& GetJournal() override;
        void     RefreshJournal() override;
        void     SetExcluded(const std::string& model, bool excluded, std::uint32_t restoreRef) override;
        bool     GetInspected(FluggegecheimenAPI::RefInfo& out) override;
        void     ConfigChanged(const PanelConfig& cfg) override;
        void     StartCapture() override;
        bool     IsCapturing() override;
        int      TakeCaptured() override;
        void     HeldModifiers(bool& ctrl, bool& shift, bool& alt) override;

        void SetOpen(bool open);
        bool EnsureImGui();
        void Draw();
        void ApplyEdits();
        void ApplyInstallChoices();  // what was picked in the FOMOD installer, once
        void PickHighlighted();
        void ApplyHighlight();

        View view_;  // render thread

        mutable std::mutex configMutex_;
        PanelConfig        config_;  // copy for the other threads
        std::vector<std::function<void(PanelConfig&)>> edits_;

        std::atomic<bool> toggle_{ false };
        std::atomic<bool> show_{ false };
        std::atomic<bool> close_{ false };
        std::atomic<bool> wantsMouse_{ false };
        std::atomic<int>  tab_{ -1 };
        std::atomic<bool> open_{ false };
        bool              failed_{ false };
        float             scale_{ 0.0f };
        std::uint32_t     sentSelection_{ 0 };
        HWND              hwnd_{ nullptr };
        ImGuiContext*     imgui_{ nullptr };
        std::chrono::steady_clock::time_point lastFrame_{};

        std::mutex                  inspectMutex_;
        FluggegecheimenAPI::RefInfo inspected_{};
        bool                        hasInspected_{ false };
        std::atomic<bool>           inspectPending_{ false };
        std::chrono::steady_clock::time_point lastInspect_{};
    };
}
