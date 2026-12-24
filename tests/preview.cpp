// SPDX-License-Identifier: GPL-3.0-or-later
// Draws the panel without the game and saves pictures: FluggegecheimenPanelPreview <folder> [tab whose hints to check]
#include "UI/Dx11ImGuiBackend.h"
#include "UI/MenuPage.h"
#include "UI/View.h"
#include "Config/SettingsTable.h"

#include <d3d11.h>
#include <imgui.h>
#include <imgui_internal.h>
#include <wincodec.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <thread>
#include <vector>

using namespace FluggegecheimenPanel;
namespace fg = FluggegecheimenAPI;

namespace
{
    class FakeCore final : public fg::IV6
    {
    public:
        Fluggegecheimen::Settings s{};
        std::vector<std::string>  exclusions{ "clutter\\barrel01.nif", "furniture\\noble\\noblechair01.nif" };
        int saves{ 0 }, restored{ 0 };

        std::vector<const Fluggegecheimen::SettingDef*> Served()
        {
            std::vector<const Fluggegecheimen::SettingDef*> v;
            for (const auto& d : Fluggegecheimen::SettingsTable()) {
                if (!d.panelOnly) v.push_back(&d);
            }
            return v;
        }

        std::uint32_t GetVersion() const override { return 6; }
        fg::Result BreakRef(std::uint32_t, const float*, const float*, float) override { return {}; }
        fg::Result BreakBranch(std::uint32_t, const float*, const float*, float) override { return {}; }
        bool CanBreak(std::uint32_t, char*, std::uint32_t) override { return true; }
        bool IsBroken(std::uint32_t) override { return false; }
        bool RestoreRef(std::uint32_t) override { ++restored; return true; }
        void AddBrokenListener(fg::BrokenCallback, void*) override {}
        void RemoveBrokenListener(fg::BrokenCallback, void*) override {}
        fg::Result BreakAlongRay(const float*, const float*, float, bool) override { return {}; }
        std::uint32_t FindBreakableAlongRay(const float*, const float*, float*) override { return 0; }
        std::int32_t GetBrokenBranchCount(std::uint32_t) override { return 0; }
        std::int32_t RestoreAll() override { return 0; }
        fg::Result DamageRef(std::uint32_t, float, fg::Element, const float*, const float*) override { return {}; }
        float GetRefHealth(std::uint32_t, float*) override { return 0; }
        bool DamageGear(std::uint32_t, fg::GearSlot, float, fg::Element) override { return true; }
        float GetGearDurability(std::uint32_t, fg::GearSlot, float*) override { return 0; }
        bool BreakGear(std::uint32_t, fg::GearSlot) override { return true; }
        void AddGearBrokenListener(fg::GearBrokenCallback, void*) override {}
        void RemoveGearBrokenListener(fg::GearBrokenCallback, void*) override {}
        bool GetToggle(fg::Toggle) override { return true; }
        void SetToggle(fg::Toggle, bool) override {}
        fg::Result DentRef(std::uint32_t, const float*, const float*, float, bool) override { return {}; }
        std::int32_t GetDentCount(std::uint32_t) override { return 0; }
        bool ClearDents(std::uint32_t) override { return true; }
        bool RepairGear(std::uint32_t, fg::GearSlot) override { return true; }

        std::uint32_t GetSettingCount() override { return static_cast<std::uint32_t>(Served().size()); }
        bool GetSettingInfo(std::uint32_t i, fg::SettingInfo* o) override
        {
            static const Fluggegecheimen::Settings defaults{};
            const auto* d = Served()[i];
            *o = { d->name, d->section, static_cast<fg::SettingType>(d->member.index()), d->minValue, d->maxValue, d->Get(defaults) };
            return true;
        }
        bool GetSetting(const char* n, float* v) override
        {
            const auto* d = Fluggegecheimen::FindSetting(n);
            if (d) *v = d->Get(s);
            return d != nullptr;
        }
        bool SetSetting(const char* n, float v) override
        {
            const auto* d = Fluggegecheimen::FindSetting(n);
            if (d) d->Set(s, v);
            return d != nullptr;
        }
        bool SaveSettings() override { ++saves; return true; }
        bool ReloadSettings() override { return true; }
        void ResetSettings() override { s = {}; }
        std::uint32_t GetCrosshairRef() override { return 1; }
        bool GetRefInfo(std::uint32_t, fg::RefInfo*) override { return true; }
        void SetHighlight(std::uint32_t, float) override {}
        void SetSelectedRef(std::uint32_t) override {}
        std::uint32_t GetHighlightMarks(fg::HighlightMark*, std::uint32_t) override { return 0; }
        bool AddExclusion(const char* m) override { exclusions.emplace_back(m); return true; }
        bool RemoveExclusion(const char* m) override { return std::erase(exclusions, std::string(m)) > 0; }
        std::uint32_t GetExclusionCount() override { return static_cast<std::uint32_t>(exclusions.size()); }
        bool GetExclusion(std::uint32_t i, char* b, std::uint32_t n) override { strncpy_s(b, n, exclusions[i].c_str(), _TRUNCATE); return true; }
        void GetStats(fg::Stats* o) override { *o = { sizeof(fg::Stats), 42, 3, 17, 25 }; }
        void ClearPieces() override {}
    };

    class FakeHost final : public UI::ViewHost
    {
    public:
        FakeCore core;
        Journal  journal;
        Problem  problem{ Problem::None };
        int      configSaves{ 0 };

        fg::IV6* Api() override { return problem == Problem::None ? &core : nullptr; }
        Problem  GetProblem() override { return problem; }
        Journal& GetJournal() override { return journal; }
        void     RefreshJournal() override
        {
            for (const auto& e : journal.Snapshot()) {
                journal.SetState(e.refFormID, true, std::find(core.exclusions.begin(), core.exclusions.end(), NormalizeModel(e.model)) != core.exclusions.end());
            }
        }
        void SetExcluded(const std::string& m, bool on, std::uint32_t ref) override
        {
            on ? core.AddExclusion(NormalizeModel(m).c_str()) : core.RemoveExclusion(NormalizeModel(m).c_str());
            if (ref) core.RestoreRef(ref);
            RefreshJournal();
        }
        bool GetInspected(fg::RefInfo& o) override
        {
            o = {};
            o.refFormID = 0x000A1B2C;
            o.baseFormID = 0x000B3C4D;
            o.kind = fg::Kind::Furniture;
            o.breakable = 1;
            o.health = 18;
            o.maxHealth = 60;
            o.size = 141;
            o.dents = 2;
            strcpy_s(o.reason, "OK");
            strcpy_s(o.name, "Скамья");
            strcpy_s(o.plugin, "Skyrim.esm");
            strcpy_s(o.editorID, "CommonBench01");
            strcpy_s(o.model, "Furniture\\Common\\CommonBench01.nif");
            return true;
        }
        void ConfigChanged(const PanelConfig&) override { ++configSaves; }
        void StartCapture() override {}
        bool IsCapturing() override { return false; }
        int  TakeCaptured() override { return -1; }
        void HeldModifiers(bool&, bool&, bool&) override {}
    };

    ID3D11Device*        g_device;
    ID3D11DeviceContext* g_context;
    ID3D11Texture2D*     g_target;
    ID3D11RenderTargetView* g_rtv;

    void SavePng(const std::string& file, UINT w, UINT h)
    {
        D3D11_TEXTURE2D_DESC d{};
        g_target->GetDesc(&d);
        d.Usage = D3D11_USAGE_STAGING;
        d.BindFlags = 0;
        d.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
        ID3D11Texture2D* copy = nullptr;
        g_device->CreateTexture2D(&d, nullptr, &copy);
        g_context->CopyResource(copy, g_target);
        D3D11_MAPPED_SUBRESOURCE m{};
        g_context->Map(copy, 0, D3D11_MAP_READ, 0, &m);
        IWICImagingFactory* f = nullptr;
        CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&f));
        IWICStream* st = nullptr;
        f->CreateStream(&st);
        st->InitializeFromFilename(std::wstring(file.begin(), file.end()).c_str(), GENERIC_WRITE);
        IWICBitmapEncoder* enc = nullptr;
        f->CreateEncoder(GUID_ContainerFormatPng, nullptr, &enc);
        enc->Initialize(st, WICBitmapEncoderNoCache);
        IWICBitmapFrameEncode* fr = nullptr;
        enc->CreateNewFrame(&fr, nullptr);
        fr->Initialize(nullptr);
        fr->SetSize(w, h);
        WICPixelFormatGUID fmt = GUID_WICPixelFormat32bppBGRA;
        fr->SetPixelFormat(&fmt);
        fr->WritePixels(h, m.RowPitch, m.RowPitch * h, static_cast<BYTE*>(m.pData));
        fr->Commit();
        enc->Commit();
        fr->Release(); enc->Release(); st->Release(); f->Release();
        g_context->Unmap(copy, 0);
        copy->Release();
    }
}

int main(int argc, char** argv)
{
    const std::string dir = argc > 1 ? argv[1] : ".";
    constexpr UINT    W = 860, H = 700;
    (void)CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    if (FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &g_device, nullptr, &g_context))) {
        std::puts("no D3D11");
        return 1;
    }
    D3D11_TEXTURE2D_DESC td{ W, H, 1, 1, DXGI_FORMAT_B8G8R8A8_UNORM, { 1, 0 }, D3D11_USAGE_DEFAULT, D3D11_BIND_RENDER_TARGET, 0, 0 };
    g_device->CreateTexture2D(&td, nullptr, &g_target);
    g_device->CreateRenderTargetView(g_target, nullptr, &g_rtv);

    ImGui::CreateContext();
    auto& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.DisplaySize = ImVec2(W, H);
    io.DeltaTime = 1.0f / 60.0f;
    io.MouseDrawCursor = true;
    UI::View::AddFonts();
    if (!UI::Dx11ImGuiBackend::Init(g_device, g_context)) {
        std::puts("backend failed");
        return 1;
    }

    FakeHost host;
    host.core.s.gameHitDetection = false;
    host.core.s.treeHP = 480.0f;
    const auto broke = [&](std::uint32_t id, std::uint32_t kind, const char* name, const char* model, bool branch) {
        JournalEntry e;
        e.refFormID = id; e.baseFormID = id + 7; e.kind = kind; e.name = name; e.model = model; e.branchOnly = branch;
        e.plugin = "Skyrim.esm"; e.size = 88; e.gameTime = "14:05";
        host.journal.Add(e);
    };
    broke(0x10001, 5, "Бочка", "Clutter\\Barrel01.nif", false);
    broke(0x10002, 1, "", "Landscape\\Trees\\TreePineForest03.nif", true);
    broke(0x10003, 4, "", "Architecture\\Farmhouse\\FarmFencePost02.nif", false);
    broke(0x10004, 6, "", "Clutter\\Containers\\UrnSmall01.nif", false);

    auto&    core = host.core;
    UI::View view(host);
    int      errors = 0;
    const auto frame = [&](float scale, bool save, const std::string& name) {
        UI::Dx11ImGuiBackend::NewFrame();
        ImGui::NewFrame();
        view.Draw(W, H, scale);
        ImGui::Render();
        if (save) {
            const float grey[4]{ 0.25f, 0.30f, 0.28f, 1.0f };
            g_context->OMSetRenderTargets(1, &g_rtv, nullptr);
            g_context->ClearRenderTargetView(g_rtv, grey);
            UI::Dx11ImGuiBackend::RenderDrawData(ImGui::GetDrawData());
            SavePng(dir + "/" + name + ".png", W, H);
        }
    };
    const auto shot = [&](int tab, const std::string& name, ImVec2 mouse = { -100, -100 }, float scroll = 0.0f) {
        view.openTab = tab;
        io.AddMousePosEvent(400, 350);
        for (int i = 0; i < 4; ++i) frame(1.0f, false, "");
        if (scroll != 0.0f) {
            io.AddMouseWheelEvent(0, -scroll);
            for (int i = 0; i < 60; ++i) frame(1.0f, false, "");
        }
        io.AddMousePosEvent(mouse.x, mouse.y);
        for (int i = 0; i < 3; ++i) frame(1.0f, false, "");
        frame(1.0f, true, name);
    };
    const auto expect = [&](bool ok, const char* what) {
        std::printf("%s %s\n", ok ? "ok    " : "FAILED", what);
        errors += !ok;
    };
    const auto idle = [&](int n) { for (int i = 0; i < n; ++i) frame(1.0f, false, ""); };
    const auto click = [&](float x, float y, int button = 0) {
        io.AddMousePosEvent(x, y);
        idle(2);
        io.AddMouseButtonEvent(button, true);
        idle(2);
        io.AddMouseButtonEvent(button, false);
        idle(2);
    };
    const int sweepTab = argc > 2 ? std::atoi(argv[2]) : -1;  // only look for missing hints on that tab
    view.ApplyStyle(1.0f);
    if (sweepTab < 0) {
    for (const bool ru : { false, true }) {
        view.cfg.russian = ru;
        view.cfg.advanced = false;
        view.cfg.highlight = ru;
        for (int t = 0; t < 7; ++t) {
            shot(t, std::string(ru ? "ru" : "en") + std::to_string(t));
        }
        view.cfg.advanced = true;
        shot(0, ru ? "ru0_end" : "en0_end", { 100, 330 }, 100);
        for (int t : { 1, 3 }) {
            shot(t, std::string(ru ? "ru" : "en") + std::to_string(t) + "_adv");
            shot(t, std::string(ru ? "ru" : "en") + std::to_string(t) + "_end", { 120, 400 }, 100);
        }
    }
    for (const auto p : { UI::ViewHost::Problem::NotInstalled, UI::ViewHost::Problem::Idle }) {
        host.problem = p;
        shot(-1, "problem" + std::to_string(static_cast<int>(p)));
    }
    host.problem = UI::ViewHost::Problem::None;

    // ---- use the panel like a person would -------------------------------------------------------------
    view.cfg.russian = false;
    view.cfg.advanced = false;
    view.cfg.highlight = false;
    shot(0, "use_main");
    io.AddMouseWheelEvent(0, 0);
    io.AddMousePosEvent(400, 350);
    idle(2);
    io.AddMouseWheelEvent(0, 100);
    idle(40);
    click(43, 200);
    expect(!core.s.enableInExteriors, "click switches a setting off");
    click(80, 200, 1);
    expect(core.s.enableInExteriors, "right click brings the default back");
    const int before = core.saves;
    std::this_thread::sleep_for(std::chrono::milliseconds(1100));
    idle(2);
    expect(core.saves == before + 1, "saved once by itself");
    shot(2, "use_gear");
    click(250, 231);
    expect(core.s.burnDps > 50.0f, "slider moves");
    click(250, 231, 1);
    expect(core.s.burnDps == 10.0f, "right click on a slider");
    io.AddKeyEvent(ImGuiMod_Ctrl, true);
    click(150, 200);
    io.AddKeyEvent(ImGuiMod_Ctrl, false);
    idle(2);
    expect(io.WantTextInput, "Ctrl + click asks for a number");
    io.AddInputCharactersUTF8("25");
    idle(2);
    io.AddKeyEvent(ImGuiKey_Enter, true);
    idle(1);
    io.AddKeyEvent(ImGuiKey_Enter, false);
    idle(3);
    expect(core.s.burnSeconds == 25.0f, "typed number");
    core.exclusions = { "a.nif" };
    host.RefreshJournal();
    shot(5, "use_exclusions");
    click(680, 201);
    expect(core.exclusions.size() == 2 && core.exclusions[1] == "clutter\\containers\\urnsmall01.nif" && core.restored == 1, "Never break: excluded and restored");
    click(680, 201);
    expect(core.exclusions.size() == 1, "Allow again");
    click(770, 201);
    expect(core.restored == 2, "Bring back");
    click(292, 616);
    shot(-1, "use_confirm");
    auto* popup = ImGui::GetCurrentContext()->OpenPopupStack.Size ? ImGui::GetCurrentContext()->OpenPopupStack[0].Window : nullptr;
    expect(popup != nullptr, "defaults ask first");
    if (popup) {
        expect(core.s.treeHP == 480.0f, "nothing is reset before Yes");
        click(popup->Pos.x + 60.0f, popup->Pos.y + popup->Size.y - 25.0f);
        expect(core.s.treeHP != 480.0f, "Yes resets");
    }

    // ---- the page in SKSE Menu Framework ----------------------------------------------------------------
    idle(3);
    UI::MenuDrawing ui;
    ui.Button = [](const char* l, UI::MenuDrawing::Size s) { return ImGui::Button(l, ImVec2(s.x, s.y)); };
    ui.Checkbox = [](const char* l, bool* v) { return ImGui::Checkbox(l, v); };
    ui.TextUnformatted = [](const char* t, const char* e) { ImGui::TextUnformatted(t, e); };
    ui.Separator = [] { ImGui::Separator(); };
    ui.Spacing = [] { ImGui::Spacing(); };
    ui.BeginDisabled = [](bool d) { ImGui::BeginDisabled(d); };
    ui.EndDisabled = [] { ImGui::EndDisabled(); };
    ui.IsItemHovered = [](int f) { return ImGui::IsItemHovered(f); };
    ui.BeginTooltip = [] { return ImGui::BeginTooltip(); };
    ui.EndTooltip = [] { ImGui::EndTooltip(); };
    ui.PushTextWrapPos = [](float x) { ImGui::PushTextWrapPos(x); };
    ui.PopTextWrapPos = [] { ImGui::PopTextWrapPos(); };
    ui.GetFontSize = [] { return ImGui::GetFontSize(); };
    expect(ui.Complete(), "every drawing function is there");
    UI::MenuPageState page;
    int               opened = 0;
    const auto pageFrame = [&](const char* save = nullptr) {
        UI::Dx11ImGuiBackend::NewFrame();
        ImGui::NewFrame();
        ImGui::SetNextWindowPos({ 20, 20 });
        ImGui::SetNextWindowSize({ 700, 420 });
        ImGui::Begin("Menu framework");
        opened += UI::DrawMenuPage(ui, page, view.cfg);
        ImGui::End();
        ImGui::Render();
        if (save) {
            const float grey[4]{ 0.25f, 0.30f, 0.28f, 1.0f };
            g_context->OMSetRenderTargets(1, &g_rtv, nullptr);
            g_context->ClearRenderTargetView(g_rtv, grey);
            UI::Dx11ImGuiBackend::RenderDrawData(ImGui::GetDrawData());
            SavePng(dir + "/" + save + ".png", W, H);
        }
    };
    const auto pageClick = [&](float x, float y) {
        io.AddMousePosEvent(x, y);
        pageFrame(); pageFrame();
        io.AddMouseButtonEvent(0, true);
        pageFrame(); pageFrame();
        io.AddMouseButtonEvent(0, false);
        pageFrame(); pageFrame();
    };
    page.russian = true;
    page.canOpen = false;
    io.AddMousePosEvent(60, 60);
    pageFrame(); pageFrame(); pageFrame("page_nocore");
    pageClick(60, 60);
    expect(opened == 0, "the button is off in the main menu");
    page.api = &core;
    page.canOpen = true;
    pageClick(60, 60);
    expect(opened == 1, "the button opens the panel");
    pageFrame("page_ru");
    page.russian = false;
    const int savesBefore = core.saves;
    const bool enabledBefore = core.s.enabled;
    pageClick(43, 140);
    pageFrame("page_en");
    expect(core.s.enabled != enabledBefore && core.saves == savesBefore + 1, "a switch works and is saved");
    core.s = {};

    }

    // ---- every item has a hint -------------------------------------------------------------------------
    view.cfg.advanced = true;
    view.cfg.highlight = true;
    core.exclusions = { "a.nif", "b.nif" };
    auto& g = *ImGui::GetCurrentContext();
    int   seen = 0;
    if (sweepTab >= 0) {
        const int t = sweepTab;
        view.openTab = t;
        io.AddMousePosEvent(400, 350);
        idle(3);
        for (int page = 0; page < 6; ++page) {
            std::vector<ImGuiID> ids;
            for (float y = 60; y < 645; y += 11) {
                for (float x = 25; x < 800; x += 12) {
                    io.AddMousePosEvent(x, y);
                    frame(1.0f, false, "");
                    const ImGuiID id = g.HoveredId;
                    if (id == 0 || std::find(ids.begin(), ids.end(), id) != ids.end()) continue;
                    ids.push_back(id);
                    bool tip = false;
                    for (auto* w : g.Windows) tip |= w->Active && (w->Flags & ImGuiWindowFlags_Tooltip) && std::strncmp(w->Name, "##Tooltip", 9) == 0;
                    const bool scrollbar = x > 785;
                    if (!tip && !scrollbar) {
                        std::printf("no hint: tab %d page %d at %.0f, %.0f\n", t, page, x, y);
                        ++errors;
                    }
                }
            }
            seen += static_cast<int>(ids.size());
            io.AddMousePosEvent(400, 350);
            idle(1);
            io.AddMouseWheelEvent(0, -4);
            idle(20);
        }
    }
    std::printf("%d items looked at\n", seen);
    std::printf("done, %d errors\n", errors);
    return errors;
}
