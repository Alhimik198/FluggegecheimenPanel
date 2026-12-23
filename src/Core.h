// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "FluggegecheimenAPI.h"
#include "Journal.h"

namespace FluggegecheimenPanel
{
    // Connection to FluggegecheimenCore
    class Core
    {
    public:
        enum class State { Waiting, Ready, NotInstalled, TooOld, Idle };

        static Core& GetSingleton();

        // Main thread, after every plugin has handled kDataLoaded (the core reads its ini there)
        void Connect();

        [[nodiscard]] FluggegecheimenAPI::IV6* Api() const noexcept { return api_.load(); }
        [[nodiscard]] State                    GetState() const noexcept { return state_.load(); }
        [[nodiscard]] Journal&                 GetJournal() noexcept { return journal_; }

        // Runs fn(api) on the main thread
        template <class Fn>
        void OnMainThread(Fn fn)
        {
            if (auto* api = Api()) {
                if (auto* tasks = SKSE::GetTaskInterface()) {
                    tasks->AddTask([api, fn = std::move(fn)]() { fn(api); });
                }
            }
        }

        // Switches a model between "breaks" and "never breaks"; optionally brings one object back
        void SetExcluded(const std::string& model, bool excluded, std::uint32_t restoreRef = 0);
        void ExcludeCrosshairTarget(bool russian);
        void RefreshJournalState();
        void SetLanguage(bool russian);

    private:
        static void OnBroken(std::uint32_t refFormID, FluggegecheimenAPI::Kind kind, bool branchOnly, void* userData);

        std::atomic<FluggegecheimenAPI::IV6*> api_{ nullptr };
        std::atomic<State>                    state_{ State::Waiting };
        Journal                               journal_;
    };

    void NotifyInGame(const std::string& text);  // main thread
}
