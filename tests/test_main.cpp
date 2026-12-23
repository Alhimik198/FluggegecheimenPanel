// SPDX-License-Identifier: GPL-3.0-or-later
#include "Journal.h"
#include "PanelConfig.h"
#include "Rows.h"

#include <cstdio>
#include <cstring>
#include <set>
#include <string>
#include <utility>

#ifdef FG_HAS_CORE_SOURCES
#    include "Config/SettingsTable.h"
#endif

using namespace FluggegecheimenPanel;

namespace
{
    int g_failed = 0;

    void Expect(bool ok, const std::string& what)
    {
        if (!ok) {
            ++g_failed;
            std::printf("  FAILED: %s\n", what.c_str());
        }
    }

    bool HasCyrillic(const char* s)
    {
        for (; *s; ++s) {
            const auto c = static_cast<unsigned char>(*s);
            if (c == 0xD0 || c == 0xD1) {
                return true;
            }
        }
        return false;
    }

    void CheckText(const Text& t, const std::string& what)
    {
        Expect(t.en && *t.en && !HasCyrillic(t.en), what + ": English text");
        Expect(t.ru && HasCyrillic(t.ru), what + ": Russian text");
    }

    void TestRows()
    {
        std::set<std::string> keys;
        for (const auto& r : Rows()) {
            const std::string k = r.key;
            Expect(keys.insert(k).second, k + " appears twice");
            CheckText(r.label, k + " label");
            CheckText(r.hint, k + " hint");
            Expect(std::strlen(r.hint.en) > 20 && std::strlen(r.hint.ru) > 40, k + " hint is too short");
            Expect(r.group >= 0 && r.group < static_cast<int>(Groups().size()), k + " group");
            Expect((k[0] == 'b') == (*r.format == '\0'), k + " switch or number");
            if (*r.format) {
                Expect(r.uiMin < r.uiMax, k + " range");
                Expect((k[0] == 'i') == (std::strcmp(r.format, "%.0f") == 0) || k[0] == 'f', k + " format");
            }
        }
        for (const auto& r : Rows()) {
            Expect(!r.parent || keys.contains(r.parent), std::string(r.key) + " parent");
        }
        for (const auto& g : Groups()) {
            CheckText(g.title, "group");
        }
        for (std::uint32_t k = 0; k < 8; ++k) {
            CheckText(KindText(k), "kind");
        }
        Expect(ReasonText("nonsense").en == nullptr, "unknown reason");
#ifdef FG_HAS_CORE_SOURCES
        std::set<std::string> core;
        const Fluggegecheimen::Settings defaults{};
        for (const auto& d : Fluggegecheimen::SettingsTable()) {
            if (d.panelOnly) {
                continue;
            }
            core.insert(d.name);
            bool omitted = false;
            for (const auto o : OmittedKeys()) {
                omitted |= o == d.name;
            }
            Expect(keys.contains(d.name) != omitted, std::string(d.name) + " of the core: no row (or omitted and shown)");
            for (const auto& r : Rows()) {
                if (std::strcmp(r.key, d.name) == 0) {
                    Expect((d.member.index() == 0) == (*r.format == '\0'), std::string(r.key) + " type");
                    if (*r.format) {
                        const float v = d.Get(defaults);
                        Expect(r.uiMin >= d.minValue && r.uiMax <= d.maxValue, std::string(r.key) + " slider leaves the core's range");
                        Expect(v >= r.uiMin && v <= r.uiMax, std::string(r.key) + " default is outside the slider");
                    }
                }
            }
        }
        for (const auto& k : keys) {
            Expect(core.contains(k), k + " is unknown to the core");
        }
        for (const char* reason : { "OK", "ActorProtected", "ArchitectureMesh", "Blacklisted", "CategoryDisabled", "DisabledOrWorkstation", "ExteriorDisabled",
                                    "InteriorDisabled", "LightProtected", "LoadDoor", "LockedDoor", "ModDisabled", "No3D", "OverrideDisabled", "PersistentScripted",
                                    "PlantTooLow", "Projectile", "ProtectedArchitecture", "QuestClutter", "QuestObject", "ScriptedOrLinked", "TooLarge", "TooSmall", "UniqueRef" }) {
            CheckText(ReasonText(reason), reason);
        }
        std::printf("  %zu rows, %zu core settings\n", keys.size(), core.size());
#endif
    }

    void TestConfig()
    {
        PanelConfig a;
        a.russian = true;
        a.menuVK = 0x24;
        a.menuCtrl = false;
        a.menuAlt = true;
        a.excludeVK = 0;
        a.scale = 1.25f;
        a.advanced = true;
        a.highlight = true;
        a.highlightProtected = false;
        a.highlightKeep = true;
        a.highlightRange = 1234.5f;
        a.restoreOnExclude = false;
        PanelConfig b;
        b.FromIni(a.ToIni());
        Expect(b.ToIni() == a.ToIni(), "ini round trip");
        Expect(b.russian && b.menuVK == 0x24 && !b.menuCtrl && b.menuAlt && b.excludeVK == 0 && b.advanced && !b.restoreOnExclude, "ini values");

        PanelConfig c;
        c.FromIni("[Panel]\r\niMenuVK=9999\r\nfScale=0.1\r\nfRange=nan\r\nbMenuCtrl=maybe\r\niExcludeVK=\r\n ; iMenuVK=1\r\nsLanguage = RU ; comment\r\n");
        Expect(c.menuVK == 255 && c.scale == 0.5f && c.highlightRange == 2500.0f && c.menuCtrl && c.excludeVK == 46 && c.russian, "bad ini values");
        Expect(KeyName(122) == "F11" && KeyName(46) == "Delete" && KeyName('K') == "K", "key names");
    }

    void TestJournal()
    {
        Journal j;
        JournalEntry e;
        e.refFormID = 1;
        e.branchOnly = true;
        e.size = 50.0f;
        j.Add(e);
        j.Add(e);
        Expect(j.Snapshot().size() == 1 && j.Snapshot()[0].times == 2, "same object merged");
        e.branchOnly = false;
        e.size = 0.0f;
        j.Add(e);
        Expect(j.Snapshot()[0].times == 1 && !j.Snapshot()[0].branchOnly && j.Snapshot()[0].size == 50.0f, "branches, then the whole plant");
        for (std::uint32_t i = 2; i < 300; ++i) {
            e.refFormID = i;
            j.Add(e);
        }
        Expect(j.Snapshot().size() == Journal::kMax && j.Snapshot()[0].refFormID == 299, "newest first, limited");
        j.SetState(299, false, true);
        Expect(!j.Snapshot()[0].canRestore && j.Snapshot()[0].excluded, "state");
        Expect(NormalizeModel("Meshes/Clutter\\Barrel01.NIF ") == "clutter\\barrel01.nif", "model path");
        Expect(BestName("", "", "a\\b\\Barrel01.nif") == "Barrel01" && BestName("", "", "") == "?" && BestName("N", "E", "m") == "N", "names");
    }
}

int main(int argc, char** argv)
{
    if (argc == 3 && std::strcmp(argv[1], "--write-ini") == 0) {  // the ini that ships with the mod
        return PanelConfig{}.Save(argv[2]) ? 0 : 1;
    }
    const std::pair<const char*, void (*)()> tests[] = { { "Rows", TestRows }, { "Config", TestConfig }, { "Journal", TestJournal } };
    for (const auto& [name, fn] : tests) {
        std::printf("%s\n", name);
        fn();
    }
    std::printf(g_failed ? "%d check(s) FAILED\n" : "All tests passed\n", g_failed);
    return g_failed ? 1 : 0;
}
