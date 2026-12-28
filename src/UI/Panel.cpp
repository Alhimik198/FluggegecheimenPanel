// SPDX-License-Identifier: GPL-3.0-or-later
#include "UI/Panel.h"

#include "Core.h"
#include "InstallChoices.h"
#include "UI/Dx11ImGuiBackend.h"
#include "UI/Input.h"

#include <d3d11.h>
#include <imgui.h>

namespace FluggegecheimenPanel::UI
{
    namespace
    {
        constexpr const char* kIniPath = "Data/SKSE/Plugins/FluggegecheimenPanel.ini";
        constexpr const char* kInstallChoices = "Data/SKSE/Plugins/FluggegecheimenPanel/install";

        struct EndFrameHook
        {
            static void thunk(std::uint32_t windowID)
            {
                Panel::GetSingleton().RenderFrame();
                orig(windowID);
            }
            static inline REL::Relocation<decltype(thunk)> orig;
        };

        // Other mods have their own ImGui contexts: put back whatever was current
        struct ScopedContext
        {
            explicit ScopedContext(ImGuiContext* ctx) : previous(ImGui::GetCurrentContext()) { ImGui::SetCurrentContext(ctx); }
            ~ScopedContext() { ImGui::SetCurrentContext(previous); }
            ScopedContext(const ScopedContext&) = delete;
            ScopedContext& operator=(const ScopedContext&) = delete;
            ImGuiContext* previous;
        };

        template <class T>
        struct ComPtr
        {
            T* p{ nullptr };
            ComPtr() = default;
            ComPtr(const ComPtr&) = delete;
            ComPtr& operator=(const ComPtr&) = delete;
            ~ComPtr()
            {
                if (p) {
                    p->Release();
                }
            }
        };

        ID3D11DeviceContext* D3DContext()
        {
            auto* r = RE::BSGraphics::Renderer::GetSingleton();
            return r ? reinterpret_cast<ID3D11DeviceContext*>(r->GetRuntimeData().context) : nullptr;
        }

        bool TargetSize(ID3D11RenderTargetView* rtv, float& width, float& height)
        {
            ComPtr<ID3D11Resource>  res;
            ComPtr<ID3D11Texture2D> tex;
            rtv->GetResource(&res.p);
            if (!res.p || FAILED(res.p->QueryInterface(__uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&tex.p))) || !tex.p) {
                return false;
            }
            D3D11_TEXTURE2D_DESC desc{};
            tex.p->GetDesc(&desc);
            width = static_cast<float>(desc.Width);
            height = static_cast<float>(desc.Height);
            return desc.Width > 0 && desc.Height > 0;
        }
    }

    Panel& Panel::GetSingleton()
    {
        static Panel instance;
        return instance;
    }

    // ------------------------------------------------------------------ settings of the panel

    void Panel::LoadConfig()
    {
        PanelConfig cfg;
        if (!cfg.Load(kIniPath)) {
            spdlog::info("Panel: no ini yet, using the defaults.");
        }
        view_.cfg = cfg;
        std::scoped_lock lock(configMutex_);
        config_ = cfg;
    }

    PanelConfig Panel::GetConfig() const
    {
        std::scoped_lock lock(configMutex_);
        return config_;
    }

    void Panel::EditConfig(std::function<void(PanelConfig&)> edit)
    {
        std::scoped_lock lock(configMutex_);
        edits_.push_back(std::move(edit));
    }

    void Panel::ApplyEdits()
    {
        std::vector<std::function<void(PanelConfig&)>> edits;
        {
            std::scoped_lock lock(configMutex_);
            edits.swap(edits_);
        }
        if (edits.empty()) {
            return;
        }
        for (const auto& edit : edits) {
            edit(view_.cfg);
        }
        ConfigChanged(view_.cfg);
    }

    void Panel::ConfigChanged(const PanelConfig& cfg)
    {
        bool languageChanged = false;
        {
            std::scoped_lock lock(configMutex_);
            languageChanged = config_.russian != cfg.russian;
            config_ = cfg;
        }
        if (!cfg.Save(kIniPath)) {
            spdlog::error("Panel: {} could not be saved.", kIniPath);
        }
        if (languageChanged) {
            Core::GetSingleton().SetLanguage(cfg.russian);
        }
        ApplyHighlight();
    }

    void Panel::ApplyInstallChoices()
    {
        const auto text = InstallChoices::Read(kInstallChoices);
        const auto stamp = InstallChoices::Stamp(text);
        auto*      api = Core::GetSingleton().Api();
        if (!api || stamp.empty() || stamp == GetConfig().installChoices) {
            return;
        }
        const auto r = InstallChoices::Apply(*api, text);
        spdlog::info("Installer's choices: {} core settings changed, {} not known, saved: {}.", r.changed, r.unknown, r.saved);
        if (r.saved) {  // otherwise again at the next start
            EditConfig([text, stamp](PanelConfig& cfg) {
                cfg.FromIni(text);
                cfg.installChoices = stamp;
            });
        }
    }

    void Panel::OnConnected()
    {
        ApplyInstallChoices();
        Core::GetSingleton().SetLanguage(GetConfig().russian);
        ApplyHighlight();
    }

    void Panel::OnGameLoaded()
    {
        ApplyHighlight();
    }

    void Panel::ApplyHighlight()
    {
        auto* api = Core::GetSingleton().Api();
        if (!api) {
            return;
        }
        const auto    cfg = GetConfig();
        std::uint32_t flags = FluggegecheimenAPI::kHighlightOff;
        if (cfg.highlight && (open_.load() || cfg.highlightKeep)) {
            flags = FluggegecheimenAPI::kHighlightBreakable | (cfg.highlightProtected ? FluggegecheimenAPI::kHighlightProtected : 0u);
        }
        api->SetHighlight(flags, cfg.highlightRange);
    }

    // ------------------------------------------------------------------ what the window asks for

    FluggegecheimenAPI::IV6* Panel::Api() { return Core::GetSingleton().Api(); }
    Journal&                 Panel::GetJournal() { return Core::GetSingleton().GetJournal(); }
    void                     Panel::RefreshJournal() { Core::GetSingleton().RefreshJournalState(); }
    void                     Panel::StartCapture() { Input::GetSingleton().StartCapture(); }
    bool                     Panel::IsCapturing() { return Input::GetSingleton().IsCapturing(); }
    int                      Panel::TakeCaptured() { return Input::GetSingleton().TakeCaptured(); }

    ViewHost::Problem Panel::GetProblem()
    {
        switch (Core::GetSingleton().GetState()) {
        case Core::State::Ready: return Problem::None;
        case Core::State::NotInstalled: return Problem::NotInstalled;
        case Core::State::TooOld: return Problem::TooOld;
        case Core::State::Idle: return Problem::Idle;
        default: return Problem::Waiting;
        }
    }

    void Panel::SetExcluded(const std::string& model, bool excluded, std::uint32_t restoreRef)
    {
        Core::GetSingleton().SetExcluded(model, excluded, restoreRef);
    }

    void Panel::HeldModifiers(bool& ctrl, bool& shift, bool& alt)
    {
        ctrl = (::GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0;
        shift = (::GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0;
        alt = (::GetAsyncKeyState(VK_MENU) & 0x8000) != 0;
    }

    bool Panel::GetInspected(FluggegecheimenAPI::RefInfo& out)
    {
        const auto now = std::chrono::steady_clock::now();
        if (now - lastInspect_ > 150ms && !inspectPending_.exchange(true)) {
            lastInspect_ = now;
            // casts a ray and reads the object: main thread only
            Core::GetSingleton().OnMainThread([this, selected = view_.selected](FluggegecheimenAPI::IV6* api) {
                FluggegecheimenAPI::RefInfo info{};
                info.structSize = sizeof(info);
                const auto ref = selected != 0 ? selected : api->GetCrosshairRef();
                const bool ok = ref != 0 && api->GetRefInfo(ref, &info);
                {
                    std::scoped_lock lock(inspectMutex_);
                    inspected_ = info;
                    hasInspected_ = ok;
                }
                inspectPending_.store(false);
            });
        }
        std::scoped_lock lock(inspectMutex_);
        out = inspected_;
        return hasInspected_;
    }

    // ------------------------------------------------------------------ drawing

    bool Panel::InstallRenderHook()
    {
        REL::Relocation<std::uintptr_t> target{ RELOCATION_ID(75461, 77246), 0x9 };  // BSGraphics::Renderer::End
        const auto opcode = *reinterpret_cast<const std::uint8_t*>(target.address());
        if (opcode != 0xE8) {
            spdlog::error("Panel: unexpected opcode 0x{:02X} at Renderer::End+0x9; the panel cannot be drawn.", opcode);
            return false;
        }
        EndFrameHook::orig = SKSE::GetTrampoline().write_call<5>(target.address(), EndFrameHook::thunk);
        spdlog::info("Panel: hooked BSGraphics::Renderer::End+0x9 (0x{:X}).", target.address());
        return true;
    }

    void Panel::SetOpen(bool open)
    {
        if (open_.exchange(open) == open) {
            return;
        }
        Input::GetSingleton().SetPanelOpen(open);
        wantsMouse_.store(false);
        if (open) {
            lastInspect_ = {};
        } else {
            view_.FlushSettings();
            view_.selected = 0;
            if (auto* api = Api(); api && sentSelection_ != 0) {
                api->SetSelectedRef(0);
            }
            sentSelection_ = 0;
            std::scoped_lock lock(inspectMutex_);
            hasInspected_ = false;
        }
        ApplyHighlight();
    }

    bool Panel::EnsureImGui()
    {
        if (imgui_ || failed_) {
            return imgui_ != nullptr;
        }
        auto* renderer = RE::BSGraphics::Renderer::GetSingleton();
        auto* device = renderer ? reinterpret_cast<ID3D11Device*>(renderer->GetRuntimeData().forwarder) : nullptr;
        auto* context = D3DContext();
        if (!device || !context) {
            return false;
        }
        auto*         ctx = ImGui::CreateContext();
        ScopedContext scoped(ctx);
        auto&         io = ImGui::GetIO();
        io.IniFilename = nullptr;
        io.LogFilename = nullptr;
        View::AddFonts();
        if (!Dx11ImGuiBackend::Init(device, context)) {
            spdlog::error("Panel: the drawing code could not start; the panel stays closed.");
            ImGui::DestroyContext(ctx);
            if (scoped.previous == ctx) {
                scoped.previous = nullptr;
            }
            failed_ = true;
            return false;
        }
        imgui_ = ctx;
        return true;
    }

    bool Panel::CanOpen()
    {
        auto* ui = RE::UI::GetSingleton();
        return ui && !ui->IsMenuOpen(RE::LoadingMenu::MENU_NAME) && !ui->IsMenuOpen(RE::MainMenu::MENU_NAME);
    }

    void Panel::RenderFrame()
    {
        if (!RE::UI::GetSingleton()) {
            return;
        }
        ApplyEdits();
        const bool noPanel = !CanOpen();
        const bool show = show_.exchange(false);
        const bool close = close_.exchange(false);
        if (toggle_.exchange(false)) {
            SetOpen(!open_.load() && !noPanel);
        } else if (close || noPanel) {
            SetOpen(false);
        } else if (show) {
            SetOpen(true);
        }
        const int tab = tab_.exchange(-1);
        if (!open_.load()) {
            return;
        }
        if (tab >= 0) {
            view_.openTab = tab;
        }
        if (!EnsureImGui()) {
            SetOpen(false);
            return;
        }
        Draw();
    }

    void Panel::Draw()
    {
        auto* renderer = RE::BSGraphics::Renderer::GetSingleton();
        auto* context = D3DContext();
        if (!renderer || !context) {
            return;
        }
        const auto& window = renderer->GetRuntimeData().renderWindows[0];
        hwnd_ = reinterpret_cast<HWND>(window.hWnd);

        ComPtr<ID3D11RenderTargetView> bound;
        ComPtr<ID3D11DepthStencilView> depth;
        context->OMGetRenderTargets(1, &bound.p, &depth.p);
        auto* target = bound.p ? bound.p : reinterpret_cast<ID3D11RenderTargetView*>(window.renderView);
        float width = 0.0f;
        float height = 0.0f;
        if (!target || !TargetSize(target, width, height)) {
            return;
        }

        ScopedContext scoped(imgui_);
        auto&         io = ImGui::GetIO();
        io.DisplaySize = ImVec2(width, height);
        const auto now = std::chrono::steady_clock::now();
        io.DeltaTime = std::clamp(std::chrono::duration<float>(now - lastFrame_).count(), 1.0f / 240.0f, 0.1f);
        lastFrame_ = now;

        const float scale = view_.cfg.scale > 0.0f ? view_.cfg.scale : std::clamp(height / 1080.0f, 0.75f, 3.0f);
        if (scale != scale_) {
            scale_ = scale;
            view_.ApplyStyle(scale);
        }

        auto&      input = Input::GetSingleton();
        const bool focused = hwnd_ && ::GetForegroundWindow() == hwnd_;
        input.Feed(io, focused);
        io.MouseDrawCursor = focused && !input.IsLooking();
        POINT pt{};
        RECT  rc{};
        if (focused && !input.IsLooking() && ::GetCursorPos(&pt) && ::ScreenToClient(hwnd_, &pt) && ::GetClientRect(hwnd_, &rc) && rc.right > 0 && rc.bottom > 0) {
            io.AddMousePosEvent(static_cast<float>(pt.x) * width / static_cast<float>(rc.right), static_cast<float>(pt.y) * height / static_cast<float>(rc.bottom));
        }

        Dx11ImGuiBackend::NewFrame();
        ImGui::NewFrame();
        const bool stay = view_.Draw(width, height, scale);
        PickHighlighted();
        ImGui::Render();
        wantsMouse_.store(io.WantCaptureMouse);
        input.SetTyping(io.WantTextInput);

        if (view_.selected != sentSelection_) {
            sentSelection_ = view_.selected;
            lastInspect_ = {};
            if (auto* api = Api()) {
                api->SetSelectedRef(sentSelection_);
            }
        }

        if (auto* data = ImGui::GetDrawData(); data && data->TotalVtxCount > 0) {
            if (!bound.p) {
                context->OMSetRenderTargets(1, &target, nullptr);
            }
            Dx11ImGuiBackend::RenderDrawData(data);
            if (!bound.p) {
                context->OMSetRenderTargets(0, nullptr, depth.p);
            }
        }
        if (!stay) {
            SetOpen(false);
        }
    }

    // A click on a tinted object in the world selects it
    void Panel::PickHighlighted()
    {
        const auto& io = ImGui::GetIO();
        auto*       api = Api();
        auto*       cam = RE::Main::WorldRootCamera();
        if (!api || !cam || !view_.cfg.highlight || io.WantCaptureMouse || !ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
            return;
        }
        std::vector<FluggegecheimenAPI::HighlightMark> marks(4096);
        marks.resize(api->GetHighlightMarks(marks.data(), static_cast<std::uint32_t>(marks.size())));

        const RE::NiPoint3 eye = cam->world.translate;
        float              best = 1e30f;
        std::uint32_t      picked = 0;
        for (const auto& m : marks) {
            const RE::NiPoint3 pos{ m.center[0], m.center[1], m.center[2] };
            const RE::NiPoint3 top{ pos.x, pos.y, pos.z + std::max(m.radius, 8.0f) };
            float              x = 0.0f, y = 0.0f, z = 0.0f, ex = 0.0f, ey = 0.0f, ez = 0.0f;
            if (!cam->WorldPtToScreenPt3(pos, x, y, z, 1e-5f) || z < 0.0f || !cam->WorldPtToScreenPt3(top, ex, ey, ez, 1e-5f)) {
                continue;
            }
            const float radius = std::max(12.0f, std::hypot((ex - x) * io.DisplaySize.x, (ey - y) * io.DisplaySize.y) * 0.8f);
            const float off = std::hypot(io.MousePos.x - x * io.DisplaySize.x, io.MousePos.y - (1.0f - y) * io.DisplaySize.y);
            // the nearest one under the cursor; small things in front of big ones win
            const float distance = (pos - eye).Length() + off / radius * 50.0f;
            if (off <= radius && distance < best) {
                best = distance;
                picked = m.refFormID;
            }
        }
        if (picked != 0) {
            view_.selected = picked;
            view_.openTab = 4;
        }
    }
}
