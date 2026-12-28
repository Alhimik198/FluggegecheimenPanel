// SPDX-License-Identifier: GPL-3.0-or-later
#include "InstallChoices.h"
#include "Journal.h"
#include "PanelConfig.h"
#include "Remote.h"
#include "Rows.h"

#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <set>
#include <string>
#include <utility>

#ifdef FG_HAS_CORE_SOURCES
#    include "Config/SettingsTable.h"
#    include "FakeCore.h"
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

    void TestInstallChoices()
    {
        namespace fs = std::filesystem;
        const auto dir = fs::temp_directory_path() / "fg_panel_install_test";
        fs::remove_all(dir);
        Expect(InstallChoices::Read(dir).empty() && InstallChoices::Stamp("").empty(), "no installer's files");
        fs::create_directories(dir);
        std::ofstream(dir / "20_trees.ini") << "bDestroyTrees=true\r\nsLanguage=ru\r\niMenuVK=36";  // no line end at the end
        std::ofstream(dir / "10_base.ini") << "; all off\nbDestroyTrees=false\nbDestroyRocks=false\nfNoSuchKey=1\nfTreeHP=abc\n";
        std::ofstream(dir / "readme.txt") << "bDestroyBushes=false\n";
        const auto text = InstallChoices::Read(dir);
        Expect(text.find("Bushes") == std::string::npos && InstallChoices::Stamp(text) == InstallChoices::Stamp(text) &&
                   InstallChoices::Stamp(text) != InstallChoices::Stamp(text + "x"), "installer's files and their stamp");
        PanelConfig cfg;
        cfg.FromIni(text);
        cfg.installChoices = InstallChoices::Stamp(text);
        PanelConfig back;
        back.FromIni(cfg.ToIni());
        Expect(cfg.russian && cfg.menuVK == 36 && back.installChoices == cfg.installChoices, "the panel's own keys, the stamp is kept");
        Expect(PanelConfig{}.ToIni().find("Installer") == std::string::npos, "no stamp without an installer");
#ifdef FG_HAS_CORE_SOURCES
        FakeCore core;
        core.s.destroyTrees = core.s.destroyRocks = true;
        auto r = InstallChoices::Apply(core, text);
        Expect(core.s.destroyTrees && !core.s.destroyRocks && r.changed == 1 && r.unknown == 2 && core.saves == 1, "applied, the later file wins");
        r = InstallChoices::Apply(core, text);
        Expect(r.changed == 0 && core.saves == 1, "nothing to change, nothing saved");
#endif
        fs::remove_all(dir);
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

    template <class Fn>
    std::string CodeOf(Fn fn)
    {
        try {
            (void)fn();
        } catch (const Remote::Error& e) {
            return e.code;
        }
        return "";
    }

    void TestRemote()
    {
        using Remote::json;
        PanelConfig cfg;
        Expect(!Remote::EditConfig(cfg, json{ { "open", true } }), "opening is no setting");
        Expect(Remote::EditConfig(cfg, json{ { "highlight", true }, { "highlight_range", 900 }, { "language", "ru" } }) && cfg.highlight && cfg.highlightRange == 900.0f &&
                   cfg.russian, "settings of the panel");
        Expect(CodeOf([&] { return Remote::EditConfig(cfg, json{ { "highlight_range", 9 } }); }) == "bad_args", "range of the highlight");
        Expect(CodeOf([&] { return Remote::EditConfig(cfg, json{ { "highlight", 1 } }); }) == "bad_args", "a switch is true or false");
        Expect(Remote::TabIndex(json::object()) == -1 && Remote::TabIndex(json{ { "tab", "world" } }) == 3, "tab names");
        Expect(CodeOf([&] { return Remote::FormID(json{ { "ref", -1 } }, "ref"); }) == "bad_args", "FormID below 0");
        Expect(Remote::FormID(json{ { "ref", 0xFF000800u } }, "ref") == 0xFF000800u, "FormID of a created object");
#ifdef FG_HAS_CORE_SOURCES
        FakeCore core;
        const auto all = Remote::ListSettings(core, json::object(), true);
        Expect(all["settings"].size() == core.GetSettingCount(), "all settings are listed");
        Expect(all.dump().size() < 60000, "the list fits into SPF's answer");
        const auto one = Remote::ListSettings(core, json{ { "name", "ftreehp" } }, false)["settings"];
        Expect(one.size() == 1 && one[0]["name"] == "fTreeHP" && one[0].contains("hint") && one[0].contains("max"), "one setting with its hint");
        Expect(Remote::ListSettings(core, json{ { "changed", true } }, false)["settings"].empty(), "nothing changed yet");

        const float hp = core.s.*std::get<2>(Fluggegecheimen::FindSetting("fTreeHP")->member);
        auto        r = Remote::ChangeSettings(core, json{ { "name", "fTreeHP" }, { "value", hp + 5 } });
        Expect(r["changed"].size() == 1 && r["changed"][0]["old"] == hp && r["changed"][0]["value"] == hp + 5 && r["saved"] == true && core.saves == 1, "one change, saved");
        Expect(Remote::ListSettings(core, json{ { "changed", true } }, false)["settings"].size() == 1, "the changed one is listed");
        r = Remote::ChangeSettings(core, json{ { "values", { { "bPropDents", false }, { "fTreeHP", hp } } }, { "save", false } });
        Expect(r["changed"].size() == 2 && r["saved"] == false && core.saves == 1, "several changes, not saved");
        Expect(CodeOf([&] { return Remote::ChangeSettings(core, json{ { "values", { { "fTreeHP", hp + 9 }, { "fNoSuch", 1 } } } }); }) == "no_setting", "unknown setting");
        Expect(CodeOf([&] { return Remote::ChangeSettings(core, json{ { "values", { { "fTreeHP", hp + 9 }, { "bPropDents", "yes" } } } }); }) == "bad_args", "wrong value");
        float now = 0.0f;
        Expect(core.GetSetting("fTreeHP", &now) && now == hp, "a wrong value among several changes nothing");
        for (const auto& bad : { json{ { "name", "fTreeHP" }, { "value", 1e30 } }, json{ { "name", "fTreeHP" }, { "value", nullptr } }, json{ { "name", "fTreeHP" } },
                                 json{ { "name", "iMaxShards" }, { "value", 8.5 } }, json{ { "name", "iLanguage" }, { "value", 1 } }, json{ { "nam", "fTreeHP" }, { "value", 1 } },
                                 json{ { "name", "fTreeHP" }, { "value", 9 }, { "save", "no" } }, json::object() }) {
            Expect(CodeOf([&] { return Remote::ChangeSettings(core, bad); }) == "bad_args", "refused: " + bad.dump());
        }
        Expect(CodeOf([&] { return Remote::ResetSettings(core, json::object()); }) == "bad_args", "reset needs a name or all");
        r = Remote::ResetSettings(core, json{ { "name", "bPropDents" } });
        Expect(r["changed"].size() == 1 && r["changed"][0]["value"] == true, "reset of one setting");

        r = Remote::Exclusions(core, json{ { "add", "Meshes/Clutter/Bucket01.NIF" } });
        Expect(r["added"] == true && r["total"] == 3 && r["exclusions"][2] == "clutter\\bucket01.nif", "exclusion added");
        Expect(Remote::Exclusions(core, json{ { "remove", "clutter\\bucket01.nif" } })["total"] == 2, "exclusion removed");
        Expect(CodeOf([&] { return Remote::Exclusions(core, json{ { "add", "bucket" } }); }) == "bad_args", "an exclusion is a model");
#endif
    }
}

int main(int argc, char** argv)
{
    if (argc == 3 && std::strcmp(argv[1], "--write-ini") == 0) {  // the ini that ships with the mod
        return PanelConfig{}.Save(argv[2]) ? 0 : 1;
    }
    const std::pair<const char*, void (*)()> tests[] = { { "Rows", TestRows }, { "Config", TestConfig }, { "InstallChoices", TestInstallChoices }, { "Journal", TestJournal }, { "Remote", TestRemote } };
    for (const auto& [name, fn] : tests) {
        std::printf("%s\n", name);
        fn();
    }
    std::printf(g_failed ? "%d check(s) FAILED\n" : "All tests passed\n", g_failed);
    return g_failed ? 1 : 0;
}
