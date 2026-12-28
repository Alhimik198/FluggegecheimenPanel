# Remote control

Scripts and agents can change the settings while the player goes on playing: no window, no mouse, no keys.
It works through The Elder Python Scrolls (SPF), which is optional. The log says *Remote: The Elder Python Scrolls found*.

```python
cmd = lambda name, **args: spf.invoke_plugin_command("FluggegecheimenPanel", name, args)
cmd("settings", name="fTreeHP")
cmd("set", name="fTreeHP", value=300)
cmd("set", values={"bPropDents": True, "fPropDentSize": 12}, save=False)
```

| Command | Arguments | Answer |
|---|---|---|
| `state` | | `protocol`, `version`, `core` (`ready`, `waiting`, `not_installed`, `too_old`, `idle`), `open`, `can_open`, `panel`, `settings`, `exclusions`, `pieces`, `broken_objects` |
| `settings` | `name?`, `section?`, `changed?` | `settings`: `name`, `section`, `value`, `default`, `min`, `max`, `label`, `needs` (does nothing while that switch is off); with `name` also `hint` |
| `set` | `name` + `value`, or `values`; `save?` | `changed` (`name`, `old`, `value`), `saved` |
| `reset` | `name`, or `all: true`; `save?` | the same |
| `panel` | `highlight?`, `highlight_protected?`, `highlight_keep?`, `highlight_range?` (200-6000), `language?` (`en`, `ru`), `scale?`, `advanced?`, `restore_on_exclude?`, `open?`, `tab?` | `open`, `panel` |
| `inspect` | `ref?` (without it: what is under the crosshair) | what the object is, its health, whether it breaks and the `reason` why not |
| `exclusions` | `add?`, `remove?` (model path) | `added`, `removed`, `total`, `exclusions` (the first 200) |
| `journal` | | `journal`: what broke lately, newest first |
| `restore` | `ref` | `queued` |

- A change applies at once and is written to `FluggegecheimenCore.ini`, as in the window. These are the player's own settings: read the
  old value (`old`) and put it back after a test.
- `save: false` leaves the ini alone for now. It is not a trial mode: the next save of the settings, from the window or by loading a game, writes it too.
- `set` checks every value first: one wrong value and nothing is changed. A value out of the range is refused, not cut.
- The highlight is seen with the window closed only with `highlight_keep: true`.
- `panel` with `open: true` shows the window, and **that takes the mouse from the player**. No other command needs it.
  Tabs: `main`, `breaking`, `gear`, `world`, `inspector`, `exclusions`, `panel`.
- An error is `{"code": "...", "error": "code: text"}`. Codes: `bad_args`, `no_setting`, `no_core`, `not_in_game`, `no_object`, `closed`,
  `not_saved`, `timeout` (the game was busy, nothing was done), `no_answer` (it began, read the state again), `failed`.
