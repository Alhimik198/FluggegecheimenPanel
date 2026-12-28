# SPDX-License-Identifier: GPL-3.0-or-later
"""Writes the FOMOD version of the panel into a folder:  python tools/make_fomod.py OUT

An installer only copies files, so every answer is a small ini; the panel applies them once (src/InstallChoices.h).
Files are read in the order of their names, the later one wins.
"""
import pathlib
import re
import sys
from xml.sax.saxutils import escape, quoteattr

ROOT = pathlib.Path(__file__).resolve().parent.parent
TARGET = "SKSE\\Plugins\\FluggegecheimenPanel\\install"

ONE, ANY = "SelectExactlyOne", "SelectAny"
# option: (name, description, {key: value}, preselected)
WHAT = [
    ("Trees", "Chop trees down. A stump stays, the trunk can be chopped into logs.", {"bDestroyTrees": 1}, True),
    ("Bushes and plants", "Bushes fly apart into their real branches. Low plants and grass never break.", {"bDestroyBushes": 1}, True),
    ("Rocks", "Small rocks break, big ones only chip.", {"bDestroyRocks": 1}, True),
    ("Furniture", "Tables, chairs, benches, shelves.\n\nThe kinds marked (needs Furniture) only break together with this one.", {"bDestroyFurniture": 1}, True),
    ("Barrels, crates and chests", "The contents fall out.", {"bDestroyContainers": 1}, True),
    ("Pottery and small items", "Urns, pots, jugs, bowls and loose small items.", {"bDestroyClutter": 1}, True),
    ("Fences and railings (needs Furniture)", "In towns, farms and dungeons.", {"bDestroyFences": 1}, True),
    ("Carts and boats (needs Furniture)", "Carts, wagons, wheelbarrows, boats and sleds.", {"bDestroyCarts": 1}, True),
    ("Household things (needs Furniture)", "Sacks, baskets, buckets, weapon racks, wardrobes, hay, firewood, training dummies.", {"bDestroyHouseholdProps": 1}, True),
    ("Lanterns, braziers, signs (needs Furniture)", "The light itself may keep shining after the lantern is gone.", {"bDestroyLightsAndSigns": 1}, True),
    ("Posts, shutters, chains (needs Furniture)", "Lamp and sign posts, shutters, trellises, planters, chains, nests.", {"bDestroyStreetProps": 1}, True),
    ("Beams, ladders, market stalls (needs Furniture)", "Also partitions and stable doors. What they held up may hang in the air.", {"bDestroyWoodenParts": 1}, True),
    ("Fallen logs, stumps, bones, ice", "Also mushrooms, cobwebs, crystals and gravestones. Each needs its own kind too: logs need Furniture, mushrooms need Bushes, bones need Pottery, ice needs Rocks.", {"bDestroyNatureDebris": 1}, True),
    ("Everything else", "Objects that fit no other kind.", {"bDestroyGenericStatics": 1}, True),
    ("Pipes, grates, coffins (needs Everything else)", "Dwemer pipes, grates, coffins and barricades in dungeons.", {"bDestroyDungeonProps": 1}, True),
    ("Boardwalks and stone walls", "Off by default: you and NPCs can lose a path. Large stone walls only chip. Boardwalks also need Furniture, stone needs Rocks.", {"bDestroyWalkwaysAndWalls": 1}, False),
]
DENTS = [
    ("Dents in objects", "Hits that do not break an object leave dents. They are kept in the save.", {"bPropDents": 1}, True),
    ("Dents in rocks", "Chipped rocks get a hollow where the pieces came off.", {"bRockDents": 1}, True),
    ("Craters in the ground", "Small craters where you hit the ground. Only the look changes; they are gone when the area unloads.", {"bGroundDents": 1}, True),
    ("Craters in streets and roads (needs Craters in the ground)", "The same in towns.", {"bPavingDents": 1}, True),
]
GEAR = [
    ("Armour and shields of NPCs", "Blows leave dents in worn armour and shields. Nothing is taken off and protection does not change.\n\nSwitched off by itself when Procedural Armor Destruction is installed.", {"bGearDamage": 1}, True),
    ("Your own armour too (needs the first option)", "", {"bGearDamagePlayer": 1}, False),
    ("Small pieces fly off armour (needs the first option)", "", {"bGearShatter": 1}, True),
]
EXTRA = [
    ("Fire, frost and lightning effects", "Fire burns wood and plants, frost makes things brittle, lightning splits trees.", {"bElementEffects": 1}, True),
    ("Firewood from trees", "", {"bDropWoodLoot": 1}, True),
    ("Ore and stone from rocks", "", {"bDropRockLoot": 1}, True),
    ("Contents fall out of broken containers", "", {"bSpillContainerContents": 1}, True),
]

STEPS = [
    ("What can break", [("Kinds of objects", ANY, "what", WHAT)]),
    ("How it breaks", [
        ("Toughness", ONE, "tough", [
            ("Normal", "A chair takes a few blows of an iron sword, a tree a good dozen.", {"fHealthMultiplier": 1}, True),
            ("Fragile", "Half as many blows.", {"fHealthMultiplier": 0.5}, False),
            ("Tough", "Twice as many blows.", {"fHealthMultiplier": 2}, False),
            ("Very tough", "Four times as many blows.", {"fHealthMultiplier": 4}, False),
        ]),
        ("Who breaks things", ONE, "who", [
            ("Everyone", "You, NPCs, creatures and traps.", {"bPlayerOnly": 0}, True),
            ("Only the player", "Hits of NPCs, creatures and traps do no damage to objects and gear.", {"bPlayerOnly": 1}, False),
        ]),
        ("Where", ONE, "where", [
            ("Everywhere", "", {"bEnableInInteriors": 1, "bEnableInExteriors": 1}, True),
            ("Only outdoors", "Nothing breaks in houses and dungeons.", {"bEnableInInteriors": 0, "bEnableInExteriors": 1}, False),
            ("Only indoors", "", {"bEnableInInteriors": 1, "bEnableInExteriors": 0}, False),
        ]),
    ]),
    ("Pieces", [
        ("Number of pieces", ONE, "pieces", [
            ("Normal", "12-18 pieces per object, up to 192 in the world.", {"iMinShards": 12, "iMaxShards": 18, "iMaxActiveShards": 192, "iMaxBranchPieces": 32}, True),
            ("Few (weaker computers)", "5-8 pieces per object, up to 96 in the world.", {"iMinShards": 5, "iMaxShards": 8, "iMaxActiveShards": 96, "iMaxBranchPieces": 12}, False),
            ("Many (strong computers)", "18-24 pieces per object, up to 384 in the world.", {"iMinShards": 18, "iMaxShards": 24, "iMaxActiveShards": 384, "iMaxBranchPieces": 48}, False),
        ]),
        ("How long pieces stay", ONE, "stay", [
            ("45 seconds", "", {"fShardLifetimeSec": 45}, True),
            ("15 seconds", "Best for performance.", {"fShardLifetimeSec": 15}, False),
            ("3 minutes", "", {"fShardLifetimeSec": 180}, False),
            ("Until you leave the area", "The oldest pieces still go when there are too many.", {"fShardLifetimeSec": 0}, False),
        ]),
        ("Broken objects return after", ONE, "return", [
            ("10 days", "Game days.", {"fRespawnDays": 10}, True),
            ("3 days", "Game days.", {"fRespawnDays": 3}, False),
            ("30 days", "Game days.", {"fRespawnDays": 30}, False),
            ("Never", "What is broken stays broken.", {"fRespawnDays": 0}, False),
        ]),
    ]),
    ("Dents, armour, loot", [
        ("Dents and craters", ANY, "dents", DENTS),
        ("Dents in armour", ANY, "gear", GEAR),
        ("Effects and loot", ANY, "extra", EXTRA),
    ]),
]
LANGUAGE = [
    ("English", "Language of the panel. It can be changed in the panel at any time.", {"sLanguage": "en"}, True),
    ("Русский (Russian)", "Язык панели. Его можно сменить в самой панели.", {"sLanguage": "ru"}, False),
]
HOTKEY = [
    ("Ctrl + F11", "Opens and closes the panel.", {"iMenuVK": 122, "bMenuCtrl": 1, "bMenuShift": 0, "bMenuAlt": 0}, True),
    ("Ctrl + Home", "", {"iMenuVK": 36, "bMenuCtrl": 1, "bMenuShift": 0, "bMenuAlt": 0}, False),
    ("Alt + F11", "", {"iMenuVK": 122, "bMenuCtrl": 0, "bMenuShift": 0, "bMenuAlt": 1}, False),
]
EXCLUDE = [
    ("Shift + Delete", "Look at an object and press it: this object and all others of the same model never break again.\n\nThe Exclusions tab of the panel shows the list and takes models off it.", {"iExcludeVK": 46}, True),
    ("Shift + End", "The same with another key.", {"iExcludeVK": 35}, False),
    ("No hotkey", "Exclude objects in the panel only.", {"iExcludeVK": 0}, False),
]


def text_of(values):
    show = lambda k, v: ("true" if v else "false") if k[0] == "b" else v
    return "".join(f"{k}={show(k, v)}\r\n" for k, v in values.items())


class Writer:
    def __init__(self, out):
        self.out, self.keys, self.n = out, set(), 10

    def answer(self, name, values):
        self.keys |= values.keys()
        path = self.out / "choices" / f"{name}.ini"
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(text_of(values).encode())
        return f'<files><file source="choices\\{name}.ini" destination="{TARGET}\\{name}.ini" priority="0"/></files>'

    def group(self, title, kind, ident, options):
        self.n += 1
        xml = [f'<group name={quoteattr(title)} type="{kind}"><plugins order="Explicit">']
        for i, (name, about, values, chosen) in enumerate(options):
            files = self.answer(f"{self.n}_{ident}_{i:02}", values)
            state = "Recommended" if chosen else "Optional"
            xml.append(f"<plugin name={quoteattr(name)}><description>{escape(about or name)}</description>{files}"
                       f'<typeDescriptor><type name="{state}"/></typeDescriptor></plugin>')
        return "".join(xml) + "</plugins></group>"


def build(out):
    w = Writer(out)
    off = {k: 0 for _, groups in STEPS for _, kind, _, options in groups if kind == ANY for o in options for k in o[2]}
    base = w.answer("10_off", off).replace("</files>", '<file source="SKSE\\Plugins\\FluggegecheimenPanel.ini" destination="SKSE\\Plugins\\FluggegecheimenPanel.ini" priority="0"/></files>')
    flag = lambda v: f'<conditionFlags><flag name="choose">{v}</flag></conditionFlags>'
    plugin = lambda name, about, files, v, t: (f"<plugin name={quoteattr(name)}><description>{escape(about)}</description>{files}{flag(v)}"
                                              f'<typeDescriptor><type name="{t}"/></typeDescriptor></plugin>')
    steps = ['<installStep name="Settings"><optionalFileGroups order="Explicit"><group name="Destruction settings" type="SelectExactlyOne"><plugins order="Explicit">'
             + plugin("Choose the settings now", "A few pages of questions. The usual answers are selected already.\n\nThe answers are written to the settings once, at the next start of the game. After that change anything in the panel.", base, "yes", "Recommended")
             + plugin("Keep the settings I have", "Nothing is changed. Pick this when you update the mod. On a first installation these are the defaults.", "", "no", "Optional")
             + "</plugins></group></optionalFileGroups></installStep>"]
    visible = '<visible><flagDependency flag="choose" value="yes"/></visible>'
    step = lambda title, groups: (f"<installStep name={quoteattr(title)}>{visible}<optionalFileGroups order=\"Explicit\">"
                                  + "".join(w.group(*g) for g in groups) + "</optionalFileGroups></installStep>")
    steps += [step(*s) for s in STEPS]
    steps.append(step("The panel", [("Language", ONE, "language", LANGUAGE), ("Key that opens the panel", ONE, "menu", HOTKEY),
                                    ("Key that protects an object", ONE, "exclude", EXCLUDE)]))
    need = '<requiredInstallFiles><file source="SKSE\\Plugins\\FluggegecheimenPanel.dll" destination="SKSE\\Plugins\\FluggegecheimenPanel.dll" priority="0"/><folder source="docs" destination="docs" priority="0"/></requiredInstallFiles>'
    xml = ('<?xml version="1.0" encoding="UTF-8"?>\n<config xmlns:xsi="http://www.w3.org/2001/XMLSchema-instance" '
           'xsi:noNamespaceSchemaLocation="http://qconsulting.ca/fo3/ModConfig5.0.xsd">'
           f'<moduleName>Fluggegecheimen Panel</moduleName>{need}<installSteps order="Explicit">{"".join(steps)}</installSteps></config>\n')
    version = re.search(r"VERSION (\d+\.\d+\.\d+)", (ROOT / "CMakeLists.txt").read_text("utf8"))[1]
    info = (f'<?xml version="1.0" encoding="UTF-8"?>\n<fomod><Name>Fluggegecheimen Panel</Name><Author>Alhimik</Author><Version>{version}</Version>'
            "<Description>In-game settings panel for FluggegecheimenCore</Description></fomod>\n")
    (out / "fomod").mkdir(parents=True, exist_ok=True)
    (out / "fomod" / "ModuleConfig.xml").write_text(xml, "utf8", newline="\n")
    (out / "fomod" / "info.xml").write_text(info, "utf8", newline="\n")

    rows = (ROOT / "src" / "Rows.cpp").read_text("utf8") + (ROOT / "src" / "PanelConfig.cpp").read_text("utf8")
    lost = [k for k in w.keys if f'"{k}"' not in rows and f"{k}=" not in rows]
    if lost:
        sys.exit(f"Not settings: {lost}")
    return version


if __name__ == "__main__":
    build(pathlib.Path(sys.argv[1]))
