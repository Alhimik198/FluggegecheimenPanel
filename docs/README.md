# Fluggegecheimen Panel

In-game control panel for **FluggegecheimenCore**. Needs FluggegecheimenCore **1.9.0 or newer**; Skyrim SE 1.5.97 or AE 1.6.1170, SKSE64, Address Library. No esp. It can be added or removed at any time.

**Ctrl + F11** opens and closes it (Esc closes too). English by default, Russian with one click.

| Tab | What is there |
|---|---|
| Main | on/off, indoors/outdoors, who breaks things, which kinds break, how tough they are |
| Breaking | pieces, plants, trees, rocks, dents, craters |
| Elements & gear | fire, frost, lightning; dents in armour and shields |
| World | physics of debris, loot, saves and return of broken things, protection |
| Inspector | what the object under the crosshair is, whether it breaks and why not; colour highlight of everything around |
| Exclusions | what broke lately, with "Never break" and "Bring back"; the list of excluded models |
| Panel | hotkeys, size, log |

- Every item has a hint: point at it. "Advanced settings" shows the rarely needed ones.
- Changes apply at once and are saved by themselves to `FluggegecheimenCore.ini`; its comments stay.
- Gold name = changed. Right click = default. Ctrl + click on a slider = type a number.
- With the panel open you can walk; hold the right mouse button outside the panel to look around.
- **Shift + Delete** excludes the object under the crosshair without opening the panel.
- With **SKSE Menu Framework** installed (optional) its menu gets a Fluggegecheimen page: a button that opens the panel and the general switches.
- With **The Elder Python Scrolls** installed (optional) scripts and agents can change the settings without opening the panel: `docs/REMOTE.md`.
- Exclusions work by model: all objects with that model stop breaking.

There are two versions with the same panel: the plain one, and one with an installer (FOMOD) that asks for the settings first. The answers are written
to the settings once, at the next start of the game.

If the panel says that Core was not found or is too old, install FluggegecheimenCore 1.9.0+. Remove the old full mod (`Fluggegecheimen.dll`): Core stays idle beside it.

Not in the panel: `bProtectNamedUniqueRefs` (has no effect in Core).

---

## По-русски

Панель управления для **FluggegecheimenCore 1.9.0 или новее** прямо в игре. **Ctrl + F11** открывает и закрывает её, язык переключается вверху панели.

- У каждого пункта есть подсказка: наведите мышь. Редкие настройки показывает галочка «Расширенные настройки».
- Изменения действуют сразу и сохраняются сами в `FluggegecheimenCore.ini`.
- Золотое название — изменено; правый клик — вернуть по умолчанию; Ctrl + клик по ползунку — ввести число.
- С открытой панелью можно ходить; чтобы осмотреться, зажмите правую кнопку мыши вне панели.
- «Инспектор» показывает, что за предмет под прицелом и почему он не ломается, и подсвечивает всё вокруг.
- «Исключения» показывают, что недавно сломалось: «Не ломать» защищает эту модель навсегда, «Вернуть» чинит предмет. **Shift + Delete** исключает предмет под прицелом без открытия панели.
- Если стоит **SKSE Menu Framework** (не обязателен), в его меню есть страница Fluggegecheimen: кнопка «Открыть панель» и общие переключатели.
- Если стоит **The Elder Python Scrolls** (не обязателен), скрипты и агенты могут менять настройки, не открывая панель и не забирая управление: `docs/REMOTE.md`.

## Build
Visual Studio 2022, CMake, vcpkg (`VCPKG_ROOT`; imgui, spdlog, nlohmann-json, triplet `x64-windows-static`) and
[CommonLibSSE-NG](https://github.com/alandtse/CommonLibVR) tag v4.39.3 with `patches/CommonLibSSE-NG-4.39.3.patch` applied, in a folder
`CommonLibSSE-NG` beside this one (or `-DCOMMONLIB_SSE_FOLDER=...`). The patch corrects a wrong virtual table and a wrong call: without it the
game crashes.

`build.bat Release` builds and tests. `FluggegecheimenPanelPreview <folder>` draws every tab to PNG files and tests clicks and hints without the game (needs the Core sources in `FLUGGEGECHEIMEN_SOURCE_DIR`).

## License
GPL-3.0-or-later, see `LICENSE`; libraries in `THIRD_PARTY_LICENSES.txt`.
