// SPDX-License-Identifier: GPL-3.0-or-later
#include "Core.h"

#include <RE/S/SendHUDMessage.h>

namespace FluggegecheimenPanel
{
    void NotifyInGame(const std::string& text)
    {
        RE::SendHUDMessage::ShowHUDMessage(text.c_str());
    }

    Core& Core::GetSingleton()
    {
        static Core instance;
        return instance;
    }

    void Core::Connect()
    {
        if (api_.load()) {
            return;
        }
        const bool full = ::GetModuleHandleW(L"Fluggegecheimen.dll") != nullptr;
        const bool core = ::GetModuleHandleW(L"FluggegecheimenCore.dll") != nullptr;
        if (auto* api = FluggegecheimenAPI::GetAPI6()) {
            api->AddBrokenListener(&Core::OnBroken, this);
            api_.store(api);
            state_.store(State::Ready);
            spdlog::info("Core: connected, {} settings, {} exclusions.", api->GetSettingCount(), api->GetExclusionCount());
            return;
        }
        state_.store(full ? State::Idle : core ? State::TooOld : State::NotInstalled);
        spdlog::error("Core: API version 6 is not available (Fluggegecheimen.dll loaded: {}, FluggegecheimenCore.dll loaded: {}).", full, core);
    }

    void Core::OnBroken(std::uint32_t refFormID, FluggegecheimenAPI::Kind kind, bool branchOnly, void* userData)
    {
        auto* self = static_cast<Core*>(userData);
        auto* api = self->Api();
        JournalEntry e{};
        e.refFormID = refFormID;
        e.kind = static_cast<std::uint32_t>(kind);
        e.branchOnly = branchOnly;
        FluggegecheimenAPI::RefInfo info{};
        info.structSize = sizeof(info);
        if (api && api->GetRefInfo(refFormID, &info)) {
            e.baseFormID = info.baseFormID;
            e.size = info.size;
            e.name = info.name;
            e.editorID = info.editorID;
            e.plugin = info.plugin;
            e.model = info.model;
        }
        if (const auto* cal = RE::Calendar::GetSingleton()) {
            const int minutes = static_cast<int>(cal->GetHour() * 60.0f) % (24 * 60);
            e.gameTime = std::format("{:02}:{:02}", minutes / 60, minutes % 60);
        }
        self->journal_.Add(std::move(e));
    }

    void Core::SetExcluded(const std::string& model, bool excluded, std::uint32_t restoreRef)
    {
        auto* api = Api();
        if (!api || model.empty()) {
            return;
        }
        if (excluded) {
            api->AddExclusion(model.c_str());
            if (restoreRef != 0) {
                api->RestoreRef(restoreRef);
            }
        } else {
            api->RemoveExclusion(model.c_str());
        }
        RefreshJournalState();
    }

    void Core::ExcludeCrosshairTarget(bool ru)
    {
        OnMainThread([ru](FluggegecheimenAPI::IV6* api) {
            FluggegecheimenAPI::RefInfo info{};
            info.structSize = sizeof(info);
            const auto ref = api->GetCrosshairRef();
            if (ref == 0 || !api->GetRefInfo(ref, &info) || info.model[0] == '\0') {
                NotifyInGame(ru ? "Под прицелом нет предмета" : "No object under the crosshair");
                return;
            }
            const std::string name = BestName(info.name, info.editorID, info.model);
            const bool        added = api->AddExclusion(info.model);
            NotifyInGame((added ? (ru ? "Больше не ломается: " : "Never breaks now: ") : (ru ? "Уже в исключениях: " : "Already excluded: ")) + name);
        });
    }

    void Core::RefreshJournalState()
    {
        OnMainThread([this](FluggegecheimenAPI::IV6* api) {
            std::vector<std::string> excluded;
            for (std::uint32_t i = 0, n = api->GetExclusionCount(); i < n; ++i) {
                char buf[512]{};
                if (api->GetExclusion(i, buf, sizeof(buf))) {
                    excluded.emplace_back(buf);
                }
            }
            for (const auto& e : journal_.Snapshot()) {
                FluggegecheimenAPI::RefInfo info{};
                info.structSize = sizeof(info);
                const bool known = api->GetRefInfo(e.refFormID, &info);
                journal_.SetState(e.refFormID, known && (info.broken != 0 || info.lostBoughs > 0),
                                  std::find(excluded.begin(), excluded.end(), NormalizeModel(e.model)) != excluded.end());
            }
        });
    }

    void Core::SetLanguage(bool russian)
    {
        auto* api = Api();
        float now = 0.0f;
        const float want = russian ? 1.0f : 0.0f;
        if (api && api->GetSetting("iLanguage", &now) && now != want) {
            api->SetSetting("iLanguage", want);
            api->SaveSettings();
        }
    }
}
