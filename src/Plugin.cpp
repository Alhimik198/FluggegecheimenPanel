// SPDX-License-Identifier: GPL-3.0-or-later
#include "Core.h"
#include "SpfBridge.h"
#include "UI/Input.h"
#include "UI/MenuFramework.h"
#include "UI/Panel.h"
#include "Version.h"

#include <spdlog/sinks/basic_file_sink.h>

namespace FluggegecheimenPanel
{
    namespace
    {
        void InitializeLogging()
        {
            auto path = SKSE::log::log_directory();
            if (!path) {
                return;
            }
            *path /= "FluggegecheimenPanel.log";
            auto logger = std::make_shared<spdlog::logger>("global", std::make_shared<spdlog::sinks::basic_file_sink_mt>(path->string(), true));
            logger->set_level(spdlog::level::info);
            logger->flush_on(spdlog::level::info);
            spdlog::set_default_logger(std::move(logger));
            spdlog::set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%l] %v");
        }

        void Connect()
        {
            auto& core = Core::GetSingleton();
            if (!core.Api()) {
                core.Connect();
                if (core.Api()) {
                    UI::Panel::GetSingleton().OnConnected();
                }
            }
        }

        void OnMessage(SKSE::MessagingInterface::Message* msg)
        {
            if (!msg) {
                return;
            }
            switch (msg->type) {
            case SKSE::MessagingInterface::kDataLoaded:
                UI::RegisterMenuFrameworkPage();
                SpfBridge::Request();
                // One task later: by then the core has handled this message too, whatever the load order
                if (auto* tasks = SKSE::GetTaskInterface()) {
                    tasks->AddTask([]() { Connect(); });
                }
                break;
            case SKSE::MessagingInterface::kPreLoadGame:
                UI::Panel::GetSingleton().RequestClose();
                break;
            case SKSE::MessagingInterface::kPostLoadGame:
            case SKSE::MessagingInterface::kNewGame:
                Connect();
                UI::Panel::GetSingleton().OnGameLoaded();
                break;
            default:
                break;
            }
        }
    }
}

SKSEPluginLoad(const SKSE::LoadInterface* a_skse)
{
    using namespace FluggegecheimenPanel;
    SKSE::Init(a_skse);
    InitializeLogging();
    spdlog::info("{} v{} loaded (runtime {}).", Version::NAME, Version::STRING, REL::Module::get().version().string("."));

    UI::Panel::GetSingleton().LoadConfig();
    SKSE::AllocTrampoline(64);
    if (UI::Panel::GetSingleton().InstallRenderHook()) {
        UI::Input::GetSingleton().Install();
    }
    if (const auto* messaging = SKSE::GetMessagingInterface()) {
        messaging->RegisterListener(OnMessage);
        if (!messaging->RegisterListener(nullptr, SpfBridge::OnMessage)) {
            spdlog::warn("Remote: messages of other plugins cannot be received; no remote control.");
        }
    }
    return true;
}
