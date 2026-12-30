# Menus and overlay controls

Maps **visible UI text** and **tab ids** to `nsmbu.overlay_*` and `nsmbu.ui()`.
Settings is the port overlay on top of the game.
A short **Start** and **Select** tap opens Settings on button-up.
Holding those two buttons for about half a second shows the quit confirmation.
**Select** does not close Settings.
From a tab, **Up** or **Right** from the last tab moves onto the close button.
**Down** or **Left** from the close button returns to the active tab.
Pause and map menus are guest UI read through `nsmbu.ui()`.

API summary: [commands.md](../../developer/commands.md#settings-overlay) and [scripting.md](../script/scripting.md).

## Settings overlay tabs

`nsmbu.overlay_open(tab)` takes a **tab id** (lowercase).
`nsmbu.overlay().tab` returns the active id after a draw.

| Tab id | Side tab label (desktop) |
| --- | --- |
| `controls` | Controls |
| `graphics` | Graphics |
| `display` | Display |
| `audio` | Audio |
| `saves` | Saves (default: **File 1** row) |
| `save-states` | Saves with **Save States** selected (button after **File 3**) |
| `mods` | Mods |
| `cheats` | Cheats |
| `about` | Language |
| `debug` | Debug |
| `android` | Android (Android build only) |

The **Language** page uses id `about`.

```python
nsmbu.overlay_open("cheats")
state = nsmbu.overlay()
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
| Invincible | toggle | no damage; pits do not kill; no star music |
| Noclip | toggle | no collision; float with Up/Down; hits and pits do not kill |

### Spawn

| Visible name | Effect |
| --- | --- |
| Yoshi by player 1 | spawns rideable Yoshi when course resources exist |

Example: `tools/scripting/checks/spawn_yoshi.py`.

### Power-up row

Click one button to set Mario's form in the course.
Labels map to indices in [power-ups.md](../player/power-ups.md#player-forms-cheat-index).

`Small`, `Super`, `Fire`, `Mini`, `Propeller`, `Penguin`, `Ice`, `Squirrel`, `P-Acorn`.

```python
nsmbu.overlay_open("cheats")
nsmbu.overlay_click("Enable cheats")
nsmbu.overlay_click("Fire")
```

## Other Settings tabs (scripting)

Most Controls, Graphics, and Debug rows change every release.
Do not hardcode long control lists in scripts unless you pin a port version.

**Settings → Controls** has **Button names**.
Click **Auto**, **Nintendo**, **Xbox**, or **PlayStation** to change the controller names on that page.
**Auto** follows the Player 1 controller.
**Settings → Controls** has **Glyphs**.
Click **Nintendo**, **Xbox**, **PlayStation**, **Keyboard**, or **Auto** to change the in-game button pictures.
**Nintendo** is the default and keeps the original game pictures.
**Keyboard** shows the first bound key from **Controls**.

Pattern:

```python
nsmbu.overlay_open("debug")
for name in nsmbu.overlay().names():
    print(name)
nsmbu.overlay_click("Show controls window")  # example; verify with overlay() first
```

Saves and Mods are useful for manual checks.
On desktop, **New mod** opens a dialog for name, author, version, and description, then creates an empty content mod.
**Edit Mod Metadata** on that mod reopens the dialog so you can update those fields.
**Add level** inside that mod copies stock packs into it.
**Edit mod** starts off and hides the level buttons.
Check **Edit mod** to show **Edit**, **Open**, **Reload**, and **Hot reload level on change**.
**Edit** opens that copy in Pyamoto.
**Open** starts that course the same way `--open` does.
**Hot reload level on change** under that mod starts off.
When that box is on, a change to the copied level reloads the live course in place.
Terrain, background items, tilesets, and actors update in that reload.
**Reload** leaves the live course and enters that pack again.
Automated tests usually use env flags instead of clicking Debug rows.
See [env.md](../../developer/env.md).

## Guest menus (`nsmbu.ui()`)

`nsmbu.ui()` returns text lines for the **in-game** menu, not Settings.

```text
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

`nsmbu.press` uses gameplay button names, not overlay labels.

| Name | Role in saved quit scripts |
| --- | --- |
| `Plus` | open pause |
| `A` | confirm |
| `Right` | move map prompt to OK |
| `Up` / `Down` / `Left` | move pause cursor |

Button and stick names for scripts: [controllers-and-input.md](controllers-and-input.md).
Full API: [nsmbu-agent skill](../../../.cursor/skills/nsmbu-agent/SKILL.md).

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
