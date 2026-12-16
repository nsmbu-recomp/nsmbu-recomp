# Menus and overlay controls

Maps **visible UI text** and **tab ids** to `session.overlay_*` and `session.ui()`.
Settings is the port overlay on top of the game.
Pause and map menus are guest UI read through `session.ui()`.

API summary: [commands.md](../../developer/commands.md#settings-overlay) and [scripting.md](../script/scripting.md).

## Settings overlay tabs

`session.overlay_open(tab)` takes a **tab id** (lowercase).
`session.overlay().tab` returns the active id after a draw.

| Tab id | Side tab label (desktop) |
| --- | --- |
| `controls` | Controls |
| `graphics` | Graphics |
| `display` | Display |
| `audio` | Audio |
| `saves` | Saves |
| `mods` | Mods |
| `cheats` | Cheats |
| `about` | Language |
| `debug` | Debug |
| `android` | Android (Android build only) |

The **Language** page uses id `about`.

```python
session.overlay_open("cheats")
state = session.overlay()
print(state.tab)       # cheats
print(state.names())   # visible control names on this tab
```

`overlay_click` matches the **control name** or ImGui id string from the last frame.
Prefer the visible **name** column in the tables below.

## Cheats tab

Enable **Enable cheats** before other cheat controls work.

### Toggles and actions

| Visible name | Kind | Effect |
| --- | --- | --- |
| Enable cheats | toggle | master cheat switch |
| Infinite lives | toggle | locks lives at 99 |
| +1, +5, +10, -1, -5, -10 | buttons | adjust lives (near Infinite lives) |
| Infinite time | toggle | freezes the course timer |
| 999, +100, -100 | buttons | set or adjust time (near Infinite time) |
| +1, +5, +10, -1, -5, -10 | buttons | adjust coins (row label **Coins**) |
| Rapid fireballs | toggle | no fire cooldown |
| Super Star | toggle | invincibility and star music |
| Noclip | toggle | no collision; float with Up/Down; hits and pits do not kill |

### Spawn

| Visible name | Effect |
| --- | --- |
| Yoshi by player 1 | spawns rideable Yoshi when course resources exist |

Example: `tools/scripting/spawn_yoshi.py`.

### Power-up row

Click one button to set Mario's form in the course.
Labels map to indices in [power-ups.md](../player/power-ups.md#player-forms-cheat-index).

`Small`, `Super`, `Fire`, `Mini`, `Propeller`, `Penguin`, `Ice`, `Squirrel`, `P-Acorn`.

```python
session.overlay_open("cheats")
session.overlay_click("Enable cheats")
session.overlay_click("Fire")
```

## Other Settings tabs (scripting)

Most Controls, Graphics, and Debug rows change every release.
Do not hardcode long control lists in scripts unless you pin a port version.

Pattern:

```python
session.overlay_open("debug")
for name in session.overlay().names():
    print(name)
session.overlay_click("Show controls window")  # example; verify with overlay() first
```

Saves and Mods are useful for manual checks.
Automated tests usually use env flags instead of clicking Debug rows.
See [env.md](../../developer/env.md).

## Guest menus (`session.ui()`)

`session.ui()` returns text lines for the **in-game** menu, not Settings.

```
overlay=0 menu=1 cursor=1
 0 Continue
*1 Quit
```

| Field | Meaning |
| --- | --- |
| `overlay` | Settings open on the port |
| `menu` | guest menu visible |
| `cursor` | highlighted index |
| `buttons[]` | rows with `name` and `selected` |

### Course pause flow (player path)

Typical USA quit sequence used in `map_exit_open.py` and `map_exit_walk.py`:

1. **Plus** opens pause (`scene` often `Menu`).
2. Stick to **Quit**, then **A**.
3. Map prompt starts on **Cancel**; **Right** moves to **OK**, then **A**.

`nsmbu.leave()` skips this chain.
See [scenes.md](../world/scenes.md#pause-and-start-menus-in-game-ui).

### Map start menu

When the port enables the map **Settings** shortcut, `ui()` can list **Settings** among `buttons`.
Opening it focuses the port Settings overlay (same as the Home shortcut in some builds).

## Input names for menus

`session.press` uses gameplay button names, not overlay labels.

| Name | Role in saved quit scripts |
| --- | --- |
| `Plus` | open pause |
| `A` | confirm |
| `Right` | move map prompt to OK |
| `Up` / `Down` / `Left` | move pause cursor |

Button and stick names for scripts: [controllers-and-input.md](controllers-and-input.md).
Full API: [scripting skill](../../../.cursor/skills/scripting/SKILL.md).

## Click by position

When no stable name exists:

```python
nsmbu.overlay_click(x=0.5, y=0.5)  # center of TV picture, 0..1
```

Use normalized TV coordinates.
Prefer name clicks when [menus.md](menus.md) or `overlay().names()` lists the control.

## Disabled controls

Cheats stay gray until **Enable cheats** is on.
`overlay_click` on a disabled control does nothing.
Poll `overlay().find("Enable cheats")["checked"]` after toggling.