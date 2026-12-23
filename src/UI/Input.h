// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

struct ImGuiIO;

namespace FluggegecheimenPanel::UI
{
    // Takes the game's input while the panel is open: the mouse goes to the panel, the keyboard still moves the
    // player (unless a value is being typed). Holding the right button looks around.
    class Input
    {
    public:
        static Input& GetSingleton();

        bool Install();

        // Render thread, once per frame with the panel's ImGui context current
        void Feed(ImGuiIO& io, bool focused);

        void SetPanelOpen(bool open);
        void SetTyping(bool typing) noexcept { typing_.store(typing); }
        [[nodiscard]] bool IsLooking() const noexcept { return looking_.load(); }

        // The next key pressed is stored instead of doing anything (hotkey assignment). -1 = still waiting.
        void              StartCapture() noexcept { captured_.store(-1); capturing_.store(true); }
        void              StopCapture() noexcept { capturing_.store(false); }
        [[nodiscard]] bool IsCapturing() const noexcept { return capturing_.load(); }
        [[nodiscard]] int TakeCaptured() noexcept { return captured_.exchange(-1); }

    private:
        struct Ev
        {
            enum class Type : std::uint8_t { Button, Wheel, Key, Char } type;
            int   code{ 0 };
            bool  down{ false };
            float amount{ 0.0f };
        };

        static void Thunk(RE::BSTEventSource<RE::InputEvent*>* source, RE::InputEvent* const* events);
        bool        Keep(RE::InputEvent* e);  // false: the game does not get this event
        bool        OnKeyDown(int vk);
        void        Push(const Ev& ev);

        static inline REL::Relocation<decltype(Thunk)> orig_;

        std::mutex          queueMutex_;
        std::vector<Ev>     queue_;
        std::atomic<bool>   open_{ false };
        std::atomic<bool>   typing_{ false };
        std::atomic<bool>   looking_{ false };
        std::atomic<bool>   capturing_{ false };
        std::atomic<int>    captured_{ -1 };
        std::array<bool, 256> keyHeldByGame_{};     // the game saw it go down: it must see it go up
        std::array<bool, 256> keySwallowed_{};      // went down for the panel: the game must not see it go up
        std::array<bool, 16>  buttonHeldByGame_{};
        POINT               lookStart_{};
        bool                wasLooking_{ false };
    };
}
