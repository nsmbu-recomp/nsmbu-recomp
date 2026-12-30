# Controllers and script input

Maps **physical controls** to `nsmbu.press`, `nsmbu.stick`, and common env toggles.
Pause menu labels are in [menus.md](menus.md).

Sources: [NSMBU manual — menus and controllers](https://csassets.nintendo.com/noaext/image/private/t_KA_PDF_MIN/manual-WiiU-New_Super_Mario_Bros_U?_a=DATAg1AAZAA0).

## `nsmbu.press` button names

These strings are the first argument to `nsmbu.press("A")`.
You can also pass a hex bitmask.

| Name | Typical use in scripts |
| --- | --- |
| `A` | confirm, jump |
| `B` | run / cancel (context) |
| `X`, `Y` | alternate face buttons |
| `L`, `R`, `ZL`, `ZR` | shoulders |
| `Plus` | **pause** in course |
| `Minus` | bubble, map zoom out |
| `Home` | — |
| `Up`, `Down`, `Left`, `Right` | D-pad |

`frames` defaults to 20.
Example: `nsmbu.press("Plus", frames=10)` opens the pause sheet.

Host bit layout (for hex): `A=0x8000`, `B=0x4000`, `Down=0x0100`, `Plus=0x0008`, `Right=0x0400`.

## Sticks

```python
nsmbu.stick(x, y, frames=20)    # left stick, -1..1
nsmbu.rstick(x, y, frames=20)   # right stick
```

`nsmbu.press` replaces button bits and **clears** the stick overlay for that command.
Do not expect a held stick to survive a `press` in the same frame unless you send stick again after.

### Course pause: use the stick, not D-pad Down

Saved quit scripts (`map_exit_open.py`, `map_exit_walk.py`) open pause with **Plus**, then move the cursor with the **left stick** (`stick(0, -1)`), not `press("Down")`.

On many binds the D-pad does not move the pause cursor off **Continue**.
Stick navigation matches Wii U retail behavior more reliably.

After **Quit** and **A**, the “return to map?” prompt starts on **Cancel**.
Use `press("Right")` then `press("A")` to choose **OK**.

See [menus.md](menus.md#course-pause-flow-player-path).

## Player-one identity (GamePad vs Pro)

The boot cards **Which controller will you play with?**
choose the role.
**1 Player** uses the Wii U GamePad.
**1-5 Players** uses a Wii Remote or a Wii U Pro Controller.
The disc picks Remote or Pro.
USA and Europe 1.3.0, and the combo packs, use a Pro Controller.
USA and Europe base discs use a Wii Remote.

In **1 Player**, the GamePad controls Mario.
The keyboard, the mouse, and a lone controller can act as that GamePad.
In **1-5 Players**, character pads run the players.
The GamePad is **Boost Mode** and does not control Mario.
GamePad touch still reaches the GamePad.

**Settings → Controls** has no controller-type radios.
Pause **Change Controller** follows the same game choice.

| Situation | What helps |
| --- | --- |
| Title ignores face buttons | Keyboard **A**; confirm the GamePad player flag is restored in current builds ([#103](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/103)) |
| File select confirm goes “back” | Wrong confirm mapping; see [#105](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/105), [#114](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/114) |
| Base-disc Remote path in a test | env `NSMBU_PRO_CONTROLLER=remote` forces Wii Remote samples |

Scripting defaults on Linux use keyboard as the GamePad player in **1 Player**.
The TV window does not need focus for `press` / `stick` injection.

## Settings button names

**Settings → Controls** has **Button names**.
**Auto** is the default.
It follows the Player 1 controller.
While Player 1 uses the keyboard, it shows the bound key.
**Nintendo** shows names such as **B**, **L**, and **+**.
While Player 1 uses the keyboard, controller rows use those Nintendo names.
**Xbox** shows names such as **A**, **LB**, and **Start**.
**PlayStation** shows names such as **Cross**, **L1**, and **Options**.
The choice is saved in `settings.ini` as `padPrompt`.
`nsmbu.press` still uses the gameplay names in the table above.

## Settings glyphs

**Settings → Controls** has **Glyphs**.
**Nintendo** is the default.
The radios are **Nintendo**, **Xbox**, **PlayStation**, **Keyboard**, and **Auto**.
**Nintendo** keeps the original game pictures.
**Keyboard** shows the first bound key from **Controls**.
Keyboard pictures cover every key you can bind.
Keyboard pictures use letters, digits, and marks.
Left shows a left arrow.
Slash shows a slash.
Space shows a space-bar mark.
Enter, Shift, and the other named keys show icons.
The title **Press** prompt uses the Jump bind.
Default Jump is **Space**, then **K**.
A saved control file that still has Jump as **K**, then **Space**, loads as **Space**, then **K**.
**Reset to defaults** restores that pair.
**Auto** follows the Player 1 controller.
While Player 1 uses the keyboard, it shows the bound key.
**Xbox** shows pictures such as **A**, **LB**, and **Start**.
Xbox Select uses the View icon.
**PlayStation** shows pictures such as **Cross**, **L1**, and **Options**.
PlayStation Select uses the Share icon.
The choice is saved in `settings.ini` as `padGlyph`.
In-game button pictures follow that choice and the current bind.
Xbox, PlayStation, and keyboard pictures keep the original badge and change the label.
Shoulder labels such as **LB** and **L1** use the same letter size and upright stance as the original badge.

## Map View shoulder button

On the overworld, retail uses **L** to toggle **Map View** zoom.
Scripts use `nsmbu.press("L")` the same way.
A **second** **L** may not exit zoom on all binds; the port also accepts **B** to leave zoom after the 0.15.0 map-view fix.

Details: [map-play.md](../world/map-play.md#map-view-zoom).

## Settings overlay from the game

**Settings** on the port overlay is not a `press` name.
Open it with `nsmbu.overlay_open()` or the map-start **Settings** row from `nsmbu.ui()` when enabled.
A short tap of **Start** and **Select** together opens Settings when you let go.
Holding **Start** and **Select** together for about half a second shows the quit confirmation over the game.
The confirmation dims the game in transparent black.
**Select** does not close Settings.
From a tab, **Up** or **Right** from the last tab moves onto the close button.
**Down** or **Left** from the close button returns to the active tab.
**A** then closes Settings.

## Related pages

| Topic | Page |
| --- | --- |
| Pause button labels | [menus.md](menus.md) |
| Save file + controller issues | [players-and-saves.md](../player/players-and-saves.md) |
| Full API | [nsmbu-agent skill](../../../.cursor/skills/nsmbu-agent/SKILL.md) |
