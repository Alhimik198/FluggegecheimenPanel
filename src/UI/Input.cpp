// SPDX-License-Identifier: GPL-3.0-or-later
#include "UI/Input.h"

#include "Core.h"
#include "UI/Panel.h"

#include <imgui.h>

namespace FluggegecheimenPanel::UI
{
    namespace
    {
        // DirectInput code -> virtual key (0x80 marks the extended keys)
        int ToVK(std::uint32_t dik)
        {
            const UINT scan = (dik & 0x80) ? (0xE000u | (dik & 0x7F)) : dik;
            switch (dik) {
            case 0x45: return VK_NUMLOCK;
            case 0xC5: return VK_PAUSE;
            default: break;
            }
            const auto vk = static_cast<int>(::MapVirtualKeyW(scan, MAPVK_VSC_TO_VK_EX));
            // the number pad reports the navigation key there
            switch (dik) {
            case 0x47: return VK_NUMPAD7;
            case 0x48: return VK_NUMPAD8;
            case 0x49: return VK_NUMPAD9;
            case 0x4B: return VK_NUMPAD4;
            case 0x4C: return VK_NUMPAD5;
            case 0x4D: return VK_NUMPAD6;
            case 0x4F: return VK_NUMPAD1;
            case 0x50: return VK_NUMPAD2;
            case 0x51: return VK_NUMPAD3;
            case 0x52: return VK_NUMPAD0;
            case 0x53: return VK_DECIMAL;
            default: return vk;
            }
        }

        bool Held(int vk) { return (::GetAsyncKeyState(vk) & 0x8000) != 0; }

        bool IsModifier(int vk)
        {
            return vk == VK_SHIFT || vk == VK_CONTROL || vk == VK_MENU || (vk >= VK_LSHIFT && vk <= VK_RMENU) || vk == VK_LWIN || vk == VK_RWIN;
        }

        ImGuiKey ToImGui(int vk)
        {
            switch (vk) {
            case VK_LEFT: return ImGuiKey_LeftArrow;
            case VK_RIGHT: return ImGuiKey_RightArrow;
            case VK_UP: return ImGuiKey_UpArrow;
            case VK_DOWN: return ImGuiKey_DownArrow;
            case VK_HOME: return ImGuiKey_Home;
            case VK_END: return ImGuiKey_End;
            case VK_DELETE: return ImGuiKey_Delete;
            case VK_BACK: return ImGuiKey_Backspace;
            case VK_RETURN: return ImGuiKey_Enter;
            case VK_ESCAPE: return ImGuiKey_Escape;
            case VK_TAB: return ImGuiKey_Tab;
            default: return (vk >= 'A' && vk <= 'Z') ? static_cast<ImGuiKey>(ImGuiKey_A + (vk - 'A')) : ImGuiKey_None;
            }
        }

        // Numbers are all that is ever typed here
        int ToNumberChar(int vk)
        {
            if (vk >= '0' && vk <= '9' && !Held(VK_SHIFT)) {
                return vk;
            }
            if (vk >= VK_NUMPAD0 && vk <= VK_NUMPAD9) {
                return '0' + (vk - VK_NUMPAD0);
            }
            if (vk == VK_OEM_PERIOD || vk == VK_OEM_COMMA || vk == VK_DECIMAL) {
                return '.';
            }
            return (vk == VK_OEM_MINUS || vk == VK_SUBTRACT) ? '-' : 0;
        }
    }

    Input& Input::GetSingleton()
    {
        static Input instance;
        return instance;
    }

    bool Input::Install()
    {
        REL::Relocation<std::uintptr_t> target{ RELOCATION_ID(67315, 68617), 0x7B };  // BSInputDeviceManager::PollInputDevices
        const auto opcode = *reinterpret_cast<const std::uint8_t*>(target.address());
        if (opcode != 0xE8) {
            spdlog::error("Input: unexpected opcode 0x{:02X} at PollInputDevices+0x7B; the panel cannot be opened.", opcode);
            return false;
        }
        orig_ = SKSE::GetTrampoline().write_call<5>(target.address(), Thunk);
        spdlog::info("Input: hooked PollInputDevices+0x7B (0x{:X}).", target.address());
        return true;
    }

    void Input::Push(const Ev& ev)
    {
        std::scoped_lock lock(queueMutex_);
        if (queue_.size() < 256) {
            queue_.push_back(ev);
        }
    }

    void Input::SetPanelOpen(bool open)
    {
        open_.store(open);
        if (!open) {
            typing_.store(false);
            looking_.store(false);
            capturing_.store(false);
        }
    }

    bool Input::Keep(RE::InputEvent* e)
    {
        const bool open = open_.load();
        if (e->GetEventType() == RE::INPUT_EVENT_TYPE::kMouseMove) {
            return !open || looking_.load();
        }
        auto* btn = e->AsButtonEvent();
        if (!btn) {
            return true;
        }
        const auto code = btn->GetIDCode();
        if (btn->GetDevice() == RE::INPUT_DEVICE::kMouse) {
            if (code >= buttonHeldByGame_.size()) {
                return true;
            }
            if (open) {
                if (code == 8 || code == 9) {
                    if (btn->IsPressed()) {
                        Push({ Ev::Type::Wheel, 0, true, code == 8 ? 1.0f : -1.0f });
                    }
                    return false;
                }
                if (code == 1) {
                    if (btn->IsDown()) {
                        // over the panel: a right click there; over the world: look around
                        const bool overPanel = Panel::GetSingleton().WantsMouse();
                        looking_.store(!overPanel);
                        if (overPanel) {
                            Push({ Ev::Type::Button, 1, true });
                        }
                    } else if (!btn->IsPressed()) {
                        looking_.store(false);
                        Push({ Ev::Type::Button, 1, false });
                    }
                } else if (code == 0 && (btn->IsDown() || !btn->IsPressed())) {
                    Push({ Ev::Type::Button, 0, btn->IsPressed() });
                }
            }
            if (!btn->IsPressed()) {
                return std::exchange(buttonHeldByGame_[code], false) || !open;
            }
            if (open) {
                return false;
            }
            buttonHeldByGame_[code] = true;
            return true;
        }
        if (btn->GetDevice() != RE::INPUT_DEVICE::kKeyboard || code >= keyHeldByGame_.size()) {
            return true;
        }

        if (!btn->IsPressed()) {
            if (open) {
                Push({ Ev::Type::Key, ToVK(code), false });
            }
            keyHeldByGame_[code] = false;
            return !std::exchange(keySwallowed_[code], false);
        }
        if (keySwallowed_[code] && !btn->IsDown()) {
            return false;
        }
        keySwallowed_[code] = false;
        const int vk = ToVK(code);
        if (btn->IsDown() && !IsModifier(vk) && OnKeyDown(vk)) {
            keySwallowed_[code] = true;
            return false;
        }
        if (open && typing_.load() && !keyHeldByGame_[code]) {
            if (btn->IsDown()) {
                Push({ Ev::Type::Key, vk, true });
                if (const int ch = ToNumberChar(vk); ch != 0 && !Held(VK_CONTROL)) {
                    Push({ Ev::Type::Char, ch, true });
                }
            }
            keySwallowed_[code] = true;
            return false;
        }
        keyHeldByGame_[code] = true;
        return true;
    }

    // Hotkeys. true: the key was for the panel.
    bool Input::OnKeyDown(int vk)
    {
        auto& panel = Panel::GetSingleton();
        if (capturing_.load()) {
            capturing_.store(false);
            if (vk != VK_ESCAPE) {
                captured_.store(vk);
            }
            return true;
        }
        const bool open = open_.load();
        if (open && vk == VK_ESCAPE) {
            if (typing_.load()) {
                return false;  // cancels the typed value only
            }
            panel.RequestClose();
            return true;
        }

        auto* ui = RE::UI::GetSingleton();
        if (!ui || ui->IsMenuOpen(RE::MainMenu::MENU_NAME) || ui->IsMenuOpen(RE::LoadingMenu::MENU_NAME) || ui->IsMenuOpen(RE::Console::MENU_NAME)) {
            return false;
        }
        if (auto* cm = RE::ControlMap::GetSingleton(); cm && cm->GetRuntimeData().textEntryCount > 0) {
            return false;  // a name is being typed in some menu
        }
        const auto cfg = panel.GetConfig();
        if (vk == cfg.menuVK && Held(VK_CONTROL) == cfg.menuCtrl && Held(VK_SHIFT) == cfg.menuShift && Held(VK_MENU) == cfg.menuAlt) {
            panel.RequestToggle();
            return true;
        }
        if (cfg.excludeVK != 0 && vk == cfg.excludeVK && Held(VK_SHIFT) && !typing_.load()) {
            Core::GetSingleton().ExcludeCrosshairTarget(cfg.russian);
            return true;
        }
        return false;
    }

    void Input::Thunk(RE::BSTEventSource<RE::InputEvent*>* source, RE::InputEvent* const* events)
    {
        if (!events || !*events) {
            orig_(source, events);
            return;
        }
        auto& self = GetSingleton();
        // Unlink what the panel takes, put the list back afterwards: the engine owns it
        std::array<std::pair<RE::InputEvent*, RE::InputEvent*>, 64> links;
        std::size_t      count = 0;
        RE::InputEvent*  first = nullptr;
        RE::InputEvent*  last = nullptr;
        for (auto* e = *events; e && count < links.size(); e = links[count - 1].second) {
            links[count++] = { e, e->next };
            const bool overflow = count == links.size();  // never seen; then the rest passes as it is
            if (overflow || self.Keep(e)) {
                if (last) {
                    last->next = e;
                } else {
                    first = e;
                }
                last = e;
                if (overflow) {
                    break;
                }
                e->next = nullptr;
            }
        }
        RE::InputEvent* list[2]{ first, nullptr };
        orig_(source, list);
        for (std::size_t i = 0; i < count; ++i) {
            links[i].first->next = links[i].second;
        }
    }

    void Input::Feed(ImGuiIO& io, bool focused)
    {
        const bool looking = looking_.load();
        if (looking && !wasLooking_) {
            ::GetCursorPos(&lookStart_);
        } else if (!looking && wasLooking_ && focused) {
            ::SetCursorPos(lookStart_.x, lookStart_.y);
        }
        wasLooking_ = looking;

        std::vector<Ev> events;
        {
            std::scoped_lock lock(queueMutex_);
            events.swap(queue_);
        }
        io.AddKeyEvent(ImGuiMod_Ctrl, focused && Held(VK_CONTROL));
        io.AddKeyEvent(ImGuiMod_Shift, focused && Held(VK_SHIFT));
        for (const auto& ev : events) {
            switch (ev.type) {
            case Ev::Type::Button: io.AddMouseButtonEvent(ev.code, ev.down); break;
            case Ev::Type::Wheel: io.AddMouseWheelEvent(0.0f, ev.amount); break;
            case Ev::Type::Key:
                if (const auto key = ToImGui(ev.code); key != ImGuiKey_None) {
                    io.AddKeyEvent(key, ev.down);
                }
                break;
            case Ev::Type::Char: io.AddInputCharacter(static_cast<unsigned int>(ev.code)); break;
            }
        }
        if (!focused) {
            io.AddMouseButtonEvent(0, false);
            io.AddMouseButtonEvent(1, false);
            looking_.store(false);
        }
    }
}
