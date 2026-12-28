// SPDX-License-Identifier: GPL-3.0-or-later
#include "SpfBridge.h"

#include "Core.h"
#include "Remote.h"
#include "UI/Panel.h"
#include "Version.h"

#include <functional>
#include <future>
#include <thread>

namespace FluggegecheimenPanel::SpfBridge
{
    using Remote::Fail;
    using Remote::json;
    using UI::Panel;

    namespace
    {
        // ------------------------------------------------------------------ SPF's C interface, version 1

        constexpr std::uint32_t kRequestApi = 0x53504601;
        constexpr const char*   kPluginId = "FluggegecheimenPanel";

        using CommandFn = bool (*)(const char* argsJson, char* out, std::uint32_t outSize, void* userData);

        struct SpfApi
        {
            std::uint32_t version;
            bool (*registerPlugin)(const char* id, const char* version);
            bool (*registerCommand)(const char* id, const char* name, const char* doc, const char* signature, CommandFn fn, void* userData);
            bool (*emitEvent)(const char* name, const char* source, const char* payload);
            bool (*isReady)();
        };

        // ------------------------------------------------------------------ main thread

        std::atomic<DWORD> g_mainThread{ 0 };

        bool OnMainThread() { return ::GetCurrentThreadId() == g_mainThread.load(); }

        enum JobState : int { kWaiting, kRunning, kGivenUp };

        struct Job
        {
            std::atomic<int>      state{ kWaiting };
            std::promise<json>    result;
            std::function<json()> fn;
        };

        // SPF calls from its Python thread. Runs fn on the main thread and brings back what it returned or threw.
        // "timeout": it never began and never will, nothing was done.
        json OnMain(std::function<json()> fn)
        {
            if (OnMainThread()) {
                return fn();
            }
            auto* tasks = SKSE::GetTaskInterface();
            if (!tasks) {
                Fail("failed", "SKSE gives no task interface");
            }
            auto job = std::make_shared<Job>();
            job->fn = std::move(fn);
            auto future = job->result.get_future();
            tasks->AddTask([job]() {
                int expected = kWaiting;
                if (!job->state.compare_exchange_strong(expected, kRunning)) {
                    return;
                }
                try {
                    job->result.set_value(job->fn());
                } catch (...) {
                    job->result.set_exception(std::current_exception());
                }
            });
            if (future.wait_for(1500ms) != std::future_status::ready) {
                int expected = kWaiting;
                if (job->state.compare_exchange_strong(expected, kGivenUp)) {
                    Fail("timeout", "the game did not answer in time; nothing was done");
                }
                if (future.wait_for(1500ms) != std::future_status::ready) {
                    Fail("no_answer", "it began but did not end in time; read the state again");
                }
            }
            return future.get();
        }

        json WithCore(std::function<json(FluggegecheimenAPI::IV6&)> fn)
        {
            return OnMain([fn = std::move(fn)]() {
                auto* api = Core::GetSingleton().Api();
                if (!api) {
                    Fail("no_core", "no connection to FluggegecheimenCore 1.9.0 or newer");
                }
                return fn(*api);
            });
        }

        void NeedGame()
        {
            auto* player = RE::PlayerCharacter::GetSingleton();
            if (!Panel::CanOpen() || !player || !player->Is3DLoaded()) {
                Fail("not_in_game", "no game is being played");
            }
        }

        bool Russian() { return Panel::GetSingleton().GetConfig().russian; }

        void LogChanges(const json& result)
        {
            for (const auto& c : result["changed"]) {
                spdlog::info("Remote: {} {} -> {}.", c["name"].get<std::string>(), c["old"].dump(), c["value"].dump());
            }
        }

        // ------------------------------------------------------------------ commands

        json State(const json& args)
        {
            Remote::OnlyKnown(args, {});
            return OnMain([]() {
                auto&                 core = Core::GetSingleton();
                static constexpr const char* kStates[] = { "waiting", "ready", "not_installed", "too_old", "idle" };
                json out{ { "protocol", 1 }, { "version", Version::STRING }, { "core", kStates[static_cast<int>(core.GetState())] },
                          { "open", Panel::GetSingleton().IsOpen() }, { "can_open", Panel::CanOpen() },
                          { "panel", Remote::ConfigJson(Panel::GetSingleton().GetConfig()) } };
                if (auto* api = core.Api()) {
                    FluggegecheimenAPI::Stats stats{};
                    stats.structSize = sizeof(stats);
                    api->GetStats(&stats);
                    out["settings"] = api->GetSettingCount();
                    out["exclusions"] = api->GetExclusionCount();
                    out["pieces"] = stats.activePieces;
                    out["broken_objects"] = stats.brokenObjects;
                }
                return out;
            });
        }

        json Settings(const json& args)
        {
            return WithCore([args](auto& api) { return Remote::ListSettings(api, args, Russian()); });
        }

        json Set(const json& args)
        {
            return WithCore([args](auto& api) {
                auto out = Remote::ChangeSettings(api, args);
                LogChanges(out);
                return out;
            });
        }

        json Reset(const json& args)
        {
            return WithCore([args](auto& api) {
                auto out = Remote::ResetSettings(api, args);
                LogChanges(out);
                return out;
            });
        }

        json PanelCommand(const json& args)
        {
            Remote::OnlyKnown(args, { "open", "tab", "language", "scale", "advanced", "highlight", "highlight_protected", "highlight_keep", "highlight_range",
                                      "restore_on_exclude" });
            auto&      panel = Panel::GetSingleton();
            const int  tab = Remote::TabIndex(args);
            const auto open = args.find("open");
            const bool asked = open != args.end() && !open->is_null();
            if (asked && !open->is_boolean()) {
                Fail("bad_args", "'open' must be true or false");
            }
            const bool want = asked ? open->get<bool>() : panel.IsOpen();
            auto       cfg = panel.GetConfig();
            const bool edits = Remote::EditConfig(cfg, args);  // on a copy first: a wrong value changes nothing
            if (tab >= 0 && !want) {
                Fail("closed", "the panel is closed; give 'open': true too");
            }
            if (asked && want) {
                OnMain([]() {
                    NeedGame();
                    return json();
                });
            }
            if (edits) {
                panel.EditConfig([args](PanelConfig& c) { (void)Remote::EditConfig(c, args); });
                spdlog::info("Remote: settings of the panel changed: {}.", args.dump(-1, ' ', false, json::error_handler_t::replace));
            }
            if (tab >= 0) {
                panel.RequestTab(tab);
            }
            if (asked) {
                want ? panel.RequestOpen() : panel.RequestClose();
                // The window follows with the next frame
                for (int i = 0; i < 50 && !OnMainThread() && panel.IsOpen() != want; ++i) {
                    std::this_thread::sleep_for(20ms);
                }
            }
            return { { "open", panel.IsOpen() }, { "panel", Remote::ConfigJson(cfg) } };
        }

        json Inspect(const json& args)
        {
            Remote::OnlyKnown(args, { "ref" });
            const auto ref = Remote::FormID(args, "ref");
            return WithCore([ref](auto& api) {
                NeedGame();
                const auto                  id = ref != 0 ? ref : api.GetCrosshairRef();
                FluggegecheimenAPI::RefInfo info{};
                info.structSize = sizeof(info);
                if (id == 0) {
                    Fail("no_object", "nothing is under the crosshair");
                }
                if (!api.GetRefInfo(id, &info)) {
                    Fail("no_object", "there is no such object");
                }
                return Remote::RefJson(info, Russian());
            });
        }

        json Exclusions(const json& args)
        {
            return WithCore([args](auto& api) {
                auto out = Remote::Exclusions(api, args);
                if (out.contains("added") || out.contains("removed")) {
                    spdlog::info("Remote: exclusions changed: {}.", args.dump(-1, ' ', false, json::error_handler_t::replace));
                    Core::GetSingleton().RefreshJournalState();
                }
                return out;
            });
        }

        json JournalCommand(const json& args)
        {
            Remote::OnlyKnown(args, {});
            return WithCore([](auto& api) {
                json list = json::array();
                for (const auto& e : Core::GetSingleton().GetJournal().Snapshot()) {
                    list.push_back({ { "ref", e.refFormID }, { "name", BestName(e.name, e.editorID, e.model) }, { "model", e.model }, { "time", e.gameTime },
                                     { "times", e.times }, { "branch_only", e.branchOnly }, { "broken", api.IsBroken(e.refFormID) } });
                }
                return json{ { "journal", std::move(list) } };
            });
        }

        json Restore(const json& args)
        {
            Remote::OnlyKnown(args, { "ref" });
            const auto ref = Remote::FormID(args, "ref");
            if (ref == 0) {
                Fail("bad_args", "'ref' is missing");
            }
            return WithCore([ref](auto& api) {
                NeedGame();
                return json{ { "queued", api.RestoreRef(ref) } };
            });
        }

        struct Command
        {
            const char* name;
            const char* doc;
            const char* signature;
            json (*run)(const json& args);
        };

        constexpr Command kCommands[] = {
            { "state", "Versions, connection to the core, whether the window is open, the panel's own settings.", "{}", &State },
            { "settings", "Every setting of FluggegecheimenCore, or one by name with its hint.", R"({"name":"str?","section":"str?","changed":"bool?"})", &Settings },
            { "set", "Change settings of FluggegecheimenCore at once, without opening the window.",
              R"({"name":"str?","value":"any?","values":"dict?","save":"bool?"})", &Set },
            { "reset", "One setting, or all of them, back to the default.", R"({"name":"str?","all":"bool?","save":"bool?"})", &Reset },
            { "panel", "The panel's own settings and the highlight; open or close the window.",
              R"({"open":"bool?","tab":"str?","language":"str?","scale":"float?","advanced":"bool?","highlight":"bool?","highlight_protected":"bool?","highlight_keep":"bool?","highlight_range":"float?","restore_on_exclude":"bool?"})",
              &PanelCommand },
            { "inspect", "What an object is and why it does or does not break (without ref: the one under the crosshair).", R"({"ref":"int?"})", &Inspect },
            { "exclusions", "Models that never break: the list, add one, remove one.", R"({"add":"str?","remove":"str?"})", &Exclusions },
            { "journal", "What broke lately, newest first.", "{}", &JournalCommand },
            { "restore", "Bring a broken object back.", R"({"ref":"int"})", &Restore },
        };

        bool Reply(const json& answer, bool ok, char* out, std::uint32_t size)
        {
            auto text = answer.dump(-1, ' ', false, json::error_handler_t::replace);
            if (text.size() + 1 > size) {
                text = R"({"code":"failed","error":"failed: the answer does not fit"})";
                ok = false;
                if (text.size() + 1 > size) {
                    text.clear();
                }
            }
            std::memcpy(out, text.c_str(), text.size() + 1);
            return ok;
        }

        // Called by SPF for every command; userData is its row. No exception may leave it.
        bool Run(const char* argsJson, char* out, std::uint32_t size, void* userData)
        {
            if (!out || size == 0 || !userData) {
                return false;
            }
            out[0] = '\0';
            const auto& command = *static_cast<const Command*>(userData);
            try {
                Remote::Error error;
                try {
                    const auto args = json::parse(argsJson && *argsJson ? argsJson : "{}", nullptr, false);
                    if (!args.is_object()) {
                        Fail("bad_args", "the arguments must be a JSON object");
                    }
                    return Reply(command.run(args), true, out, size);
                } catch (Remote::Error& e) {
                    error = std::move(e);
                } catch (const std::exception& e) {
                    spdlog::error("Remote: {}: {}", command.name, e.what());
                    error = { "failed", e.what() };
                }
                return Reply({ { "code", error.code }, { "error", error.code + ": " + error.text } }, false, out, size);
            } catch (...) {
                return false;
            }
        }
    }

    void Request()
    {
        g_mainThread.store(::GetCurrentThreadId());
        if (const auto* messaging = SKSE::GetMessagingInterface()) {
            messaging->Dispatch(kRequestApi, nullptr, 0, nullptr);
        }
    }

    void OnMessage(SKSE::MessagingInterface::Message* message)
    {
        // another plugin's own request comes without a table
        if (!message || message->type != kRequestApi || !message->data || message->dataLen < sizeof(SpfApi)) {
            return;
        }
        const auto* api = static_cast<const SpfApi*>(message->data);
        static bool s_done = false;
        if (api->version < 1 || !api->registerPlugin || !api->registerCommand || std::exchange(s_done, true)) {
            return;
        }
        std::size_t count = 0;
        if (api->registerPlugin(kPluginId, Version::STRING.data())) {
            for (const auto& c : kCommands) {
                count += api->registerCommand(kPluginId, c.name, c.doc, c.signature, &Run, const_cast<Command*>(&c)) ? 1 : 0;
            }
        }
        spdlog::info("Remote: The Elder Python Scrolls found, {} of {} commands registered.", count, std::size(kCommands));
    }
}
