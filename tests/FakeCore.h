// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "Config/SettingsTable.h"
#include "FluggegecheimenAPI.h"

#include <cstring>
#include <string>
#include <vector>

namespace fg = FluggegecheimenAPI;

// Stands in for the core: real table of settings, no game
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
