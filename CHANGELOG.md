# Changelog

What changed in each update of the New Super Mario Bros.
U native port.
The same notes are on [Releases](https://github.com/nsmbu-recomp/nsmbu-recomp/releases).

[Unreleased](#unreleased) is the next update.
Each update opens with a short summary, then New, Changed, and Fixed.

## [Unreleased]

The game shows a picture on GPUs that use classic render passes (#147).
**Settings → Graphics → Frame rate** has **Frame rate delta time**.
Jump leaves the ground on that choice, and animations keep the original speed.
Settings → Controls lists every game button with a gameplay name, and the same rows drive the GamePad, the Pro Controller, and the Wii Remote.
Settings → Controls can follow Player 1, or show Nintendo, Xbox, or PlayStation button names.
**Glyphs** on that page starts on Nintendo and keeps the original pictures, or shows Xbox, PlayStation, or keyboard pictures, or follows Player 1.
Xbox, PlayStation, and keyboard pictures keep the original badge and change the label.
Tab uses the stored item and zooms the world map out.
On the USA or Europe base disc, Map View closes again with L or B (#146).

### New

- **Frame rate delta time.**
  **Settings → Graphics → Frame rate** has **Frame rate delta time** beside the earlier choices.
  The earlier 30, 60, 120, 144, 165, 240, **Match display**, and **Custom** choices stay.
  **Frame rate delta time** follows the display refresh rate.
  Each picture is one game step.
  The game keeps its original speed.
  When the refresh rate is known, the setting shows it in parentheses, for example **Frame rate delta time (144)**.
  The choice is saved.

- **Auto, Nintendo, Xbox, and PlayStation button names.**
  **Settings → Controls** has **Button names**.
  **Auto** is the default.
  It follows the Player 1 controller, and it shows the bound key while Player 1 uses the keyboard.
  **Nintendo** shows names such as **B**, **L**, and **+**.
  While Player 1 uses the keyboard, controller rows use those Nintendo names.
  **Xbox** shows names such as **A**, **LB**, and **Start**.
  **PlayStation** shows names such as **Cross**, **L1**, and **Options**.
  The choice is saved.
  Controller rows, the trigger view, and the rebind prompt use the names you pick.

- **Nintendo, Xbox, PlayStation, Keyboard, and Auto glyphs.**
  **Settings → Controls** has **Glyphs**.
  **Nintendo** is the default.
  The radios are **Nintendo**, **Xbox**, **PlayStation**, **Keyboard**, and **Auto**.
  **Nintendo** keeps the original game pictures.
  **Keyboard** shows the bound key.
  Keyboard pictures use letters, digits, and marks.
  Left shows a left arrow.
  Slash shows a slash.
  Space shows a space-bar mark.
  Enter, Shift, and the other named keys show icons.
  **Auto** follows the Player 1 controller, and it shows the bound key while Player 1 uses the keyboard.
  **Xbox** shows pictures such as **A**, **LB**, and **Start**.
  **PlayStation** shows pictures such as **Cross**, **L1**, and **Options**.
  The choice is saved.
  In-game button pictures follow this choice and the current bind.
  Xbox, PlayStation, and keyboard pictures keep the original badge, outline, and shadow, and they change the label.
  Shoulder labels such as **LB** and **L1** use the same letter size and upright stance as the original badge.
  If Jump is on **B**, the GamePad A picture shows **B**.
  Keyboard pictures cover every key you can bind in **Controls**.
  Xbox Select uses the View icon.
  PlayStation Select uses the Share icon.

### Changed

- **Default Jump keys.**
  Jump is **Space**, then **K**.
  Keyboard pictures show the first Jump key, so the title **Press** prompt shows **Space**.
  A saved control file that still has Jump as **K**, then **Space**, loads as **Space**, then **K**.

- **Controls lists every button.**
  **Settings → Controls** now has a row for both **Run** buttons, each **Spin** shoulder, the D-pad, **Bubble, zoom out**, and **Click left stick**.
  Each row has its own key and controller bind.
  Changing **Spin** no longer copies that bind onto the other shoulders.
  An overlap still binds, and the rows turn orange.
  The same list works when the game uses the GamePad, a Wii U Pro Controller, or a Wii Remote.

- **Controls Gyro and Sticks.**
  **Settings → Controls** groups motion under **Gyro**.
  The source choices sit on one row.
  Sensitivity labels sit to the left of the sliders, with **Invert** beside each slider.
  Stick dead zone, invert, and rumble sit under **Sticks**.
  The game's controller prompt is explained under **Controller type**.

- **`nsmbu.log` is quieter during normal play.**
  The repeating GX2 frame-pace and slow-frame lines, and interpolation lines such as logic steps per second, print only when Settings → Debug → Logs → Performance is on.

- **Settings → Graphics has Fast shader compile again.**
  The checkbox is off by default.
  Off waits for each shader so the picture stays complete.
  Fast can skip a draw for a moment while its shader compiles, for smoother frame pacing in new places.

### Fixed

- **Frame rate delta time jump.**
  **Frame rate delta time** ran each picture as a full 60 Hz step, then pulled Mario back toward the last pose.
  Collision treated that short step as still on the ground, so Jump did not leave the floor.
  The player step now scales before collision, and Jump leaves the ground at the original height.

- **Frame rate delta time animation.**
  Model animations advanced once per picture, so they played too fast above 60 Hz.
  Animation frames and animation events now follow the measured frame time, and they keep the original speed.

- **Reset to defaults.**
  **Settings → Controls → Reset to defaults** opened a confirm dialog.
  **Keep** and **Reset** did not close that dialog.
  Those buttons now close it.
  **Reset** restores the default binds.

- **Map View on the base disc (#146).**
  On the USA or Europe base disc, L opened Map View and a second L or B did not leave it.
  The wide map stayed zoomed.
  L or B now leaves Map View on those discs, the same as on 1.3.0.

- **Black screen on some older GPUs (#147).**
  On a GPU whose driver has no dynamic rendering, the game opened to a black window.
  The picture now appears on those GPUs.

- **Bubble, zoom out on Tab.**
  **Settings → Controls** showed **Bubble, zoom out** with no keyboard key.
  **Tab** now uses the stored item, zooms the world map out, and on the GamePad switches Off-TV Play.

- **Title Press picture.**
  With **Keyboard** glyphs, the title **Press** prompt showed **V**.
  **V** is the right-stick click key.
  The title now shows the Jump key from **Controls**.
  Other unused button pictures, such as **R**, **Y**, **ZL**, **ZR**, **Home**, **1**, and **2**, now follow the same bind.
  A saved control file with no Bubble key gets **Tab**.
  A saved Bubble key stays as you set it.

- **Run on RT / R2 after Spin moves.**
  **Settings → Controls** turned the **Run** row orange after **Run** was set to **RT**, even when **Spin** was on another button.
  **Spin (ZR)** stayed on **RT** in the background.
  That shoulder now has its own row, so **Run** on **RT** is clear once **Spin (ZR)** moves.
  Two actions can still share a button or key.
  The rows turn orange, and both binds stay.

## [0.17.0] - 2026-12-23

**Settings → Mods** can create and edit content mods, **Settings → Saves** has a save file editor, and a controller can quit or open Settings with **Start** and **Select** (#145).
Full save states are gone; shortcuts and **Settings → Saves** keep portable states only.
Course entry and save-state thumbnails hitch less, scaled desktop windows stay sharp, and soft clouds above 720p stay smooth (#69).

### Removed

- **Settings → Debug environment groups.**
  The **Advanced** filter, automation toggle, and grouped environment-variable controls are gone from Settings → Debug.
  Logs, world-map settings, and the collision viewer stay on that tab.
  Set a `dbg.*` value in `settings.ini` or the shell when a developer doc names a variable.

- **Full save states and crash recovery.**
  Settings no longer offers full-memory snapshots or automatic crash-recovery slots.
  Save/load shortcuts and the saves tab keep portable states only (progress and position, no game data).
  Older `slot#.bin` files in the states folder are ignored; you can delete them to free space.

### New

- **Quit from a controller.**
  Hold **Start** and **Select** together for about half a second.
  A confirmation appears over the game while those buttons stay down, and it warns you when a save file is open.
  A shorter tap of both buttons opens Settings when you let go.
  Settings does not open from the hold that opens quit (#145).

- **Save file editor.**
  **Settings → Saves** shows the three story files as **File 1**, **File 2**, and **File 3**.
  The page lists lives, coins, score, map position, and each course as a card with its star coins.
  Editing is enabled only while **Enable cheats** is on in **Settings → Cheats**.
  **Save to disk** writes `rp_savedata.dat`.
  **Apply to game** copies the edits into the running game.

- **Invincible cheat.**
  **Settings → Cheats** has **Invincible**.
  Mario takes no damage and pits do not kill him.
  He keeps normal movement and collision.
  There is no star music and no rainbow.
  That is still **Super Star**.

- **New mod.**
  **Settings → Mods** has **New mod**.
  A dialog asks for **Name**, **Author**, **Version**, and **Description**.
  **Create** writes an empty content mod with those values and turns it on.
  **Edit Mod Metadata** on that mod reopens the same dialog with the current values.
  **Save** updates the name, author, version, and description.
  The mod folder stays the same.
  **Add level** inside that mod copies a stock level from your game files.
  The expanded row lists every level in that mod, with the English name beside the pack token.
  **Edit mod** starts off.
  While it is off, **Edit**, **Open**, **Reload**, and **Hot reload level on change** stay hidden.
  Check **Edit mod** to show those controls.
  On desktop, **Edit** opens that copied level in Pyamoto.
  **Open** starts that course the same way `--open` does.
  **Hot reload level on change** sits under **Edit mod** and starts off.
  Turn it on to reload the live course when that pack changes.
  The game waits until the file stops changing.
  The reload stays in place.
  The world-map transition does not play.
  **Reload** leaves the live course, plays the world-map transition, and enters that pack again.

### Changed

- **Start and Select quit hold.**
  The quit question appears after about half a second of holding both buttons, not two seconds (#145).

- **Confirmation dim.**
  A confirmation such as the Start and Select quit question used to wash the game in transparent white.
  That dim is now transparent black.

- **Settings tabs for saves and pictures.**
  Portable save states are on **Settings → Saves** via the **Save States** button (same row as File 1–3, after File 3).
  Game progress and the save file editor use the **File** buttons on that row.
  Screenshot options moved to **Settings → Display**.
  `overlay_open(tab="save-states")` still selects **Save States** there.

- **Script internal resolution.**
  A script `setting` write of `resScale` used to save the value and leave the live picture at the old scale.
  That write now changes Internal resolution while the game is running.

- **Mods tab.**
  The Mods tab lists **Level files**, **Game files**, or **Graphics pack**.
  A content pack turns on without a restart.
  A graphics pack still asks you to restart.

- **Course shaders.**
  Setup and **Recompile shaders** used to compile only the shaders drawn at each course entrance in worlds 1 through 9.
  They now also compile shaders drawn while flying through later rooms, towers, ghost houses, and castles.
  A shader that those visits did not draw can still wait once the first time it appears.
  An existing install keeps its old cache until **Update** or **Recompile shaders**.

### Fixed

- **Select and Settings.**
  Pressing **Select** closed the Settings overlay.
  Select now leaves Settings open.
  Close Settings with the close button, the grave key, F12, Home, or R3.

- **Settings close button.**
  From a Settings tab, the D-pad could not move onto the close button.
  Up from a tab, or Right from the last tab, now highlights close.
  Down or Left from close returns to the active tab instead of jumping into the page.
  A then closes Settings.

- **Soft cloud hatch above 720p (#69).**
  At 1440p and 4K, soft course clouds showed a diamond hatch that was absent at 720p.
  The hatch followed the cloud when the camera moved.
  Those clouds stay smooth above 720p.

- **Course enter freeze.**
  Entering a course, or entering the same course again from Course Select, froze the picture for about a third of a second.
  The host hashed the live level pack on the game thread as soon as the course came up.
  That hash now runs in the background, and only while **Hot reload level on change** is on.

- **Course first picture.**
  At 2x Internal resolution, the first picture of a course hitched while the host unpacked and scaled each color buffer.
  The host now unpacks the guest picture, the GPU scales it, and the first picture hitch is shorter.

- **Save thumbnail.**
  Saving a state froze the picture for about a third of a second while the host copied the TV frame and wrote the slot picture.
  That copy now finishes in the background, and play keeps moving.

- **Level hot reload.**
  A Mods tab reload of the live course left to the world map and entered the course again.
  Repeated saves did that until the file settled.
  The course now stays on screen while the new level bytes load.
  A Goomba or other ground enemy that you move onto a platform stayed on the ground under that platform.
  The enemy now stands on the platform after **Open** and after a hot reload.
  Terrain, background items, and tileset pictures stayed as they were after that in-place reload.
  Those parts of the course now update with the rest of the level.
  A hot reload of a level saved from Pyamoto crashed the game.
  That reload now keeps the course on screen and respawns the actors.

- **Soft picture and Settings on a scaled display.**
  On a desktop with display scaling, the window drew at the smaller logical size and the desktop stretched it.
  The picture and Settings text looked soft.
  The window now draws at the display pixel size.

- **Startup window size.**
  The TV window could start at a different size from one launch to the next.
  The window could open on another display and shrink to fit that display.
  Internal resolution does not set the window size.
  The window now starts on the primary display at the saved size.

## [0.16.1] - 2026-12-19

The GamePad world map keeps its HUD and course pane in 1 Player, the GamePad window starts shown, Boost Mode A opens the course on the TV, the game asks which controller to use, Boost Mode touch works when the GamePad is not player 1, Windows setup can get the compiler when the secure connection check fails (#142), and setup can unpack the compiler when a leftover compiler folder is locked (#143).
Sprites, backgrounds, and menus stay correct after a pipe exit, a level finish, death, or a return to the world map on phones with low memory (#137).

### Changed

- **Controller choice.**
  **Settings → Controls** no longer asks each player for a controller type.
  The boot cards **Which controller will you play with?**
  choose **1 Player** with the Wii U GamePad, or **1-5 Players** with a Wii Remote or a Wii U Pro Controller.
  The disc picks Remote or Pro.
  In multiplayer the GamePad is Boost Mode and does not control Mario.
  Pause **Change Controller** follows that same choice.
  When the game asks you to pick up the Wii Remote or Wii U Pro Controller, the switch finishes once that controller is connected.

- **GamePad window.**
  The GamePad window starts shown for **1 Player** and for **1-5 Players**.
  In **1-5 Players** the GamePad is Boost Mode, so that picture stays on.

### Fixed

- **Garbage or missing graphics after a scene change (#137).**
  On a phone with low memory, sprites could turn black or show noise.
  Backgrounds and menu panels could go blank.
  This could happen after a pipe exit, a level finish, or a return to the world map.
  The game now reloads each picture when it needs it again.

- **Boost Mode touch.**
  A click or touch on the GamePad picture now reaches the game when the GamePad is not player 1.
  Pause **Continue** can close from that picture.
  After **Change Controller**, the GamePad picture still takes that touch.

- **GamePad map HUD and course pane.**
  In **1 Player**, the world map hid Menu, Map View, and Items until Minus.
  **A** on a course node then skipped the parchment pane and started the course.
  In **1-5 Players**, **A** opened Map View on the GamePad while the TV stayed on the map.
  The **1 Player** GamePad map now keeps that HUD, and **A** opens the course pane.
  In **1-5 Players**, **A** opens the course pane on the TV.
  Pause **Change Controller** still finishes when the pickup prompt sees the Wii Remote or Pro Controller.

- **Windows setup compiler download (#142).**
  Setup stopped when it could not check the certificate for the compiler download.
  On Windows, setup now downloads with Windows curl when that check fails.
  If the download is interrupted, setup retries and continues from where it stopped.
  If setup still cannot download the compiler, put the file in the NSMBU folder and run setup again.
  Setup checks the file and uses it.

- **Windows setup compiler unpack (#143).**
  Setup could stop with a permission error while it unpacked the compiler.
  A leftover compiler folder from an earlier try could stay locked, and setup then failed.
  Setup now retries that unpack.
  If the folder stays locked, setup names the folder and asks you to close programs that use it, then run setup again.
  The downloaded compiler zip stays in place, so the next run does not download it again.

## [0.16.0] - 2026-12-17

Press <kbd>L</kbd> for a debug dump, the Peach's Castle finale intro starts when you walk in, directed course boots use `--open` with `--save` only, the game no longer crashes mid-course on some actor updates, and Mali phones skip render-target mip chains that corrupted backgrounds after pipes (#77, #137).

### New

- **Press L for a debug dump.**
  In a game window, <kbd>L</kbd> writes `debug.txt` in the logs folder next to `nsmbu.log`.
  The file has scene, pack, course file, entrance, player state, UI, nearby actors, and recent log lines.
  It also takes a screenshot.

### Changed

- **Frame rate settings label.**
  **Settings → Graphics → Frame rate** no longer says experimental.

- **Noclip keeps Mario alive.**
  With **Noclip** on, hits and pits do not kill Mario.
  This is not **Super Star**.
  There is no star music and no rainbow.

- **`--open` takes only the course pack.**
  Use `--open 1-1` with `--save 2` or `--save 3` for the other Mario save files.
  Forms like `1-1:2` on `--open` no longer work.

### Fixed

- **Peach's Castle finale intro (#77).**
  Walking into the final arena now starts the Bowser intro cutscene instead of leaving Mario stuck before the fight.

- **Mid-course crash.**
  The game no longer stops with a crash while actors update during a course.
  That includes a long finale session and chaining courses.

- **Backgrounds after a pipe or a level finish on Mali (#137).**
  On Mali GPUs, the game skips render-target mip chains that left backgrounds and terrain corrupted after a pipe exit or a level finish.
  Set `NSMBU_NO_RT_MIPS=0` only when you need those chains for debugging.
  A Mali phone retest is still open.

## [0.15.1] - 2026-12-15

Edge smoothing leaves the HUD text sharp.
Graphics adds Sharpening and Colour.
On Android, Graphics can keep the game off the fastest cores.
On Android, compiling shaders opens the game (#135).

### New

- **Keep off the fastest cores.**
  **Settings → Graphics** on Android has this control under Heat guard.
  It starts off.
  When it is on, the game runs on the next cores and leaves the fastest ones free.

- **Sharpening and Colour.**
  **Settings → Graphics** has Sharpening and Colour under edge smoothing.
  Both start off.
  100% colour is the original picture.
  **Vivid** sets colour to 130%.
  The HUD stays as drawn.

### Changed

- **Edge smoothing leaves the HUD sharp.**
  Edge smoothing still softens the edges of the course and the world.
  The score, the timer, the lives count, and the labels on the world map stay sharp.

### Fixed

- **Compiling shaders opens the game (#135).**
  On Android, that screen closed and then opened again.
  The compile had finished, and the app did not save it.
  The app now saves the compile and opens the game.

## [0.15.0] - 2026-12-15

On Windows and Linux, Settings can send the TV window as HDR.
Cheats can put a rideable Yoshi next to player 1, Settings lets the game show through, and the Lives buttons change the number in a level.
Noclip leaves the characters on the title screen, and Map View closes again from L or B.
On Android, Play starts the game after setup (#134, #135).

### New

- **HDR output.**
  On Windows and Linux, **Settings → Graphics → HDR output** can send the TV window as HDR.
  The control stays off until you turn it on.

- **Spawn a Yoshi next to player 1.**
  **Settings → Cheats** has a Spawn section with a **Yoshi by player 1** button.
  It puts a rideable Yoshi beside player 1 in the course you are in.

### Changed

- **`--save` picks the Mario save file for `--open`.**
  Use `--save 2` or `--save 3` instead of `1-1:2` on `--open`.
  `--save` alone is save file 1.
  Save data still comes from `nsmbu/save` or `NSMBU_SAVE_DIR`.

- **Settings lets the game show through.**
  The settings window is a little transparent.
  Labels stay solid.
  A confirm window or a drop-down list stays darker so you can read it.

### Fixed

- **Noclip leaves the title characters on screen.**
  With Noclip on, the title screen showed the hill and the tree.
  Mario, Luigi, and the Toads never ran in.
  Noclip now waits until a course, so that intro plays.

- **Map View closes again from L or B.**
  On the world map, the Map View line asks for L.
  After opening it, that button could stop working on keyboard or a Pro-style pad.
  The zoom could drift on its own, keep the scroll sound going, and leave you stuck even with Posts on screen.
  Press L or B again to leave the zoom, or A when the game shows **Hide Posts**.

- **Play starts the game on Android (#134, #135).**
  After setup, **Play** closed the app.
  The app icon did the same.
  The game screen asked for the app before Android had finished opening it.
  **Play** and the icon now open the game.

- **Lives buttons change the number in a level.**
  The number on screen reads the course's own life count.
  The buttons changed a different copy, so the number stayed put.
  They now change the number you see.

## [0.14.0] - 2026-12-13

Frame rate can follow the display, setup compiles course shaders before you play, the sound keeps its highs, and the cannon close-up before Morton no longer closes the game (#133).

### New

- **Match display frame rate.**
  **Settings → Graphics → Frame rate (experimental)** can follow your monitor refresh rate.
  The button shows the detected rate in parentheses, for example **Match display (120)**.
  The cap updates when the game window moves to another display.

- **Course shaders before you play.**
  Setup compiles the shaders for the course entrances in worlds 1 through 9, so the first visit to those courses waits on fewer shaders.
  A shader that is not in the game files, or a room the entrance did not draw, can still wait once the first time it appears.
  After a graphics driver update, **Recompile shaders** builds those pipelines again.
  The translated shaders from the last run stay.

### Changed

- **Settings → Debug keeps a short Advanced list.**
  Useful switches for bug reports and special setups stay there.
  Logs, collision viewer, and world-map settings stay.
  **Advanced** keeps a small curated set (for example no GamePad window, save states on disk, dump each presented picture, Vulkan validation).
  The long developer catalog is docs-only unless you turn on **Show automation variables** or filter by name.
  Saved `dbg.*` lines still apply on the next start when you set them by hand.

### Removed

- **Unlocked frame rate.**
  Settings and the launcher no longer offer drawing as fast as the device can while logic stays at 60 steps per second.
  A saved choice there goes back to 60 fps.
  Presets, custom caps, and Fast forward (debug) are unchanged.

### Fixed

- **The game's sound has its highs back.**
  Each voice was mixed with a straight line between two samples, and the step from 32 kHz to 48 kHz used that same line.
  Highs were quieter, and the top of the sound was gritty.
  The mix now uses the audio chip's own sample-rate conversion.
- **The cannon close-up before Morton no longer closes the game** (#133).
  That shot read an empty spot in memory, and the game closed.
  The close-up plays, and the game stays open.
- **A shader that crashes while it compiles no longer stops the next start.**
  The game leaves that shader out and starts.
  A later update can try it again.
- **A graphics card you chose that cannot show the window goes back to the automatic choice.**
  The game tells you, then uses the automatic card.
  On Windows and iOS it shows that notice and stops, because those systems cannot restart the game for you.
- **On Wayland, an NVIDIA card shows the picture without a stall.**
  The game turns off a sync step that card waits on.
  A value you set yourself is kept.
- **On Android, low memory frees pictures the game can draw again, and a save does not start.**
  The save says that slot was not saved because memory is low.
- **Above 60 fps, the ground stays with the characters when the camera moves.**
  Some ground was drawn from an older camera moment than the characters, so it slid.
  Both now use the same moment.
- **`--open` starts the course, and leaving it returns you to that spot on the world map.**
  `--open 1-1` skips the intro and starts at that course's entrance with the players from save file 1.
  `--open 1-1:2` uses save file 2, and `:3` uses save file 3.
  After you leave, the map takes the stick, the tower is open, and the coin row does not show a checkpoint you did not collect.
  For a course numbered 42 or higher, the map camera frames that course.
  The game opened that course again while the first open was still loading, and the game closed.
  The course now opens once.
- **A loaded save state on the world map frames that course.**
  Loading the state puts the map camera on the course in that state.

## [0.13.3] - 2026-12-10

The world map is fast again after the slowdown in 0.13.0 (#125).
The picture shows after the first cinematic on a graphics card with no depth clamp (#124), and file select stays open when a content mod leaves out a menu part (#126).

### Changed

- **The game log records the pace.**
  About every 5 seconds it writes swaps per second, logic steps per second, the slowest swap, and how many swaps were slow.
  A swap that is much slower than the recent pace writes one line.
  The log writes at most one of those lines each second.

### Fixed

- **The world map is fast again** (#125).
  It slowed down in 0.13.0 because every graphics command did extra work.
- **The game log no longer hides later lines** (#125).
  It had been writing a block of empty bytes over them.
- **On a graphics card with no depth clamp, the picture shows after the first cinematic** (#124).
  Before, that card drew nothing after the cinematic.
- **File select stays open when a content mod leaves out a menu part** (#126).
  Before, the game closed.

## [0.13.2] - 2026-12-10

Shader compile finishes and shows its progress (#123), Settings shows the version, and setup keeps going on Windows when Recomp Launcher starts it (#116).
A failed graphics copy during a course no longer closes the game (#110).

### New

- **Settings shows the version.**
  Above the tabs you see the recomp version and the game region and version, for example `0.13.2 USA 1.3.0`.
  On Android that line sits on the same row as the close button, on the right, and the tabs start on the next row.
  The window title is only the game name.
- **You can skip shader compile.**
  Leave "Compile shaders before you play" off, or choose Skip while that step runs.
  The game compiles a shader the first time a scene needs it.
  In Recomp Launcher, turn on "Skip shader precompile" before setup.
  That setup screen has no Skip button (#123).

### Changed

- **The performance readout is Off, FPS, or Full.**
  Display settings choose it.
  Shader recompile time is no longer measured or shown.
- **Debug can record a log.**
  Settings → Debug → Logs can record performance, graphics, input, audio, or stalls.
  These logs slow the game and the file grows quickly.
  Turn the box off after you save the log.
  The log lists every saved setting when the game starts, and it records each later change.

### Fixed

- **Shader compile finishes, and setup continues** (#123).
  It counts the shaders for this computer first, then compiles that number.
  The bar shows how many of that count are done.
  The step ends if that count stops moving, or if the game stops responding.
  It no longer stops or closes when the step ends.
  On Android this is the last setup step.
  The progress screen stays up, the game stays hidden, and the bar is a normal progress bar for the shaders saved on that device.
  Gamepad and stick input do not reach the game during that step.
- **On Linux, the TV window shows a picture when it opens without keyboard focus.**
  Before, that window stayed black.
- **Above 720p, the TV picture shows.**
  The higher-detail TV picture no longer stops the frame.
  Cloud shadows stay smooth, and that picture keeps more color detail for those surfaces (#69).
- **A failed graphics copy during a course no longer hangs or closes the game** (#110).
  That includes the Ludwig airship boss.
- **Setup downloads the compiler again when a saved copy has no compiler program** (#113, #121).
  If that program is still missing, the error names it.
- **On Windows, setup continues when Recomp Launcher starts it** (#116).
  It used to stop at the start of translation.

## [0.13.1] - 2026-12-09

Keyboard menus can go back, Play starts the game on Android after setup (#112), and shader compile finishes on older Intel graphics in Windows (#104).

### New

- **Controls lists Back.**
  The default keys are J and Esc, so keyboard menus can go back.
  A saved key is kept.
  When Back has no keys, they become J and Esc.
  When the second key is empty, it becomes Esc.

### Fixed

- **On Android, Play starts the game after setup** (#112).
  The app used to stop with an SDL version error.
- **On older Intel graphics in Windows, shader compile finishes, and the picture shows in the window** (#104).
- **In a menu, the south button accepts and the east button goes back.**
  This is the GamePad, the Pro Controller, and the Wii Remote.
  East does not also accept, including on a second controller.
  On a Wii Remote, east jumps in a level, and Run still dashes.
- **Setup continues when a New Super Mario Bros.
  U + New Super Luigi U pack is given an extra Luigi U folder.**
  That pack already includes Luigi U, so the extra folder is left unused.

## [0.13.0] - 2026-12-07

Controllers can act as a Wii Remote for players after the first (#98), the world map stays open when course zoom data is missing (#102), and file select stays open when a content mod leaves out a layout part (#101).

### New

- **Controllers can act as a Wii Remote.**
  The original game disc uses that for every player after the first (#98).
  Spin works from a shoulder button in that mode.
  Run keys dash, because the original disc has no Pro Controller, so that setting uses a Wii Remote.
- **Setup rejects a disc image that is the right size but is not that disc.**
  This applies to a raw `.iso` or `.wud`.
- **A mod the launcher turns on is on when the game starts.**
- **The on-screen controls have a Settings button at the top of the screen.**
- **On Android, the first Play compiles shaders for that device before the game starts** (#83).
  Back or Skip leaves this step.
  The game can compile other shaders during play.

### Changed

- **Jump uses the south button by default.**
  Left Shift is the Run key.
  A saved control file keeps its old keys until you reset controls.
- **Each frame does less graphics work.**
  Pictures that use the same settings are drawn together.
  Solid shapes that cover the window take less work.
  On Mali and PowerVR, each frame does less work.
  On Mac, the first start compiles fewer copies of the same shader.
- **A frame that finishes just after its screen refresh is shown then.**
  It no longer waits for the next refresh.
  On Android, a 60 fps frame that is ready early waits so the pictures stay evenly spaced.

### Fixed

- **The world map stays open when course zoom data is missing** (#102).
- **File select stays open when a content mod leaves out a layout part** (#101).
- **Sharing a key with the other button for the same action no longer turns that row orange.**
  Orange still means the key is also used for a different action.
- **On Windows, player 2 uses the controller that was already found** (#98).
  It no longer appears as a second entry with a guessed button map.
  Closing Settings returns that controller to the game menus.
- **Back in Settings closes an open list.**
  Settings stays open.
- **The left stick moves you by how far you push it** (#98).
- **A controller still drives the GamePad when that screen is off** (#98).
- **A second controller uses the same directions and face buttons as the first** (#98).
  On the original USA and Europe discs, those directions and face buttons match the GamePad.
- **On Mac, a picture that writes depth still appears when that frame has no depth buffer.**

## [0.12.0] - 2026-11-29

Controls is a list you can read, content packs work again, and a high frame rate no longer closes the game when you enter a pipe, finish a level, open a course, or die in Boost Rush (#92, #93, #97).
A second controller joins as the next player (#68, #76).

### Changed

- **After a crash, attach the crash file to the bug report.**
  The form no longer has a From the app box.
- **Controls is a list.**
  Walk up is called Climb.
  Jump, Run, and Spin are each one line, and the other button for that move still works.
  Each action has its own line, such as Climb or Pause, grouped under Movement, Actions, Misc, and Gyro Emulation.
  Each line has two keyboard keys and one controller button.
  A dash means that spot is empty.
  The D-pad is not on this list.
  You can still move with the D-pad, and with the 1, 2, 3, and 4 keys.
  The left stick click is not on this list.
  The X key still presses it.
  The right stick click is named Settings.
  Bubble, zoom out is not on the list.
  A live view of your sticks and shoulder triggers sits at the top right.
  The circle on a stick shows how far you must push it before the game reacts.
  Copy to other players sits next to Reset to defaults.
  It copies this player's controller setup to the others one time.
  The keyboard stays with Player 1.
  Each player can choose which controller they use.
  Only Player 1 can be the Wii U GamePad.
  Players 2, 3, and 4 always use Pro Controllers.
  That choice sits at the bottom of Controls.
  Player 1 starts as the Wii U GamePad.
  In Settings, the left stick moves the highlight the same way the D-pad does.
  A controller button shows its letter, its PlayStation shape, and where it sits, for example A / Cross / South.
- **Changing a control.**
  The game waits for the new key or button.
  A quick tap of Back does not cancel this.
  Hold Start to cancel.
  Push a stick most of the way across to set that direction.
  If you clear Jump, the game asks you before Settings closes.
  Before you enter a level, the A, B, X, and Y buttons, the D-pad, the left stick, and Start still work in menus.
- **You can tilt the GamePad with the arrow keys or the right stick.**
  Set these under Gyro Emulation, next to Recalibrate.
  When you let go, the tilt returns to flat.
  A platform you tilt follows those controls.
  When you are not pushing the stick or holding an arrow key, the platform sits flat.
  Push left or right to lean it.
- **Cheats are off the first time you play.**
  Turn them on with Enable cheats on the Cheats page.
- **Setup asks you to pick the key file for your game disc.**
  The file can have any name.
  You can skip this if your game is one packed file, or a folder of game files.
  If you skip it and a key file has the same name as your game, setup uses that key.

### Removed

- **The pictures of the controller are gone from Controls.**
  The Nintendo or Xbox button-name choice is gone too.

### Fixed

- **Cemu content packs work again.**
  That includes a level replacement.
  Drop a folder with `rules.txt` and a `content/` tree into the mods folder, enable it in the Mods tab, then restart.
- **Reset to defaults is on the screen, so you can press it.**
  Confirming that question puts this player's controls back to the defaults.
- **Above 60 fps, the ground stays under Mario.**
  It no longer slides away from him.
- **Above 60 fps, the game stays open when you enter a pipe, finish a level, open a course from the world map, or die in Boost Rush** (#92, #93, #97).
- **On Android, the opening story stays on the last picture while new shaders compile** (#83).
  The first run no longer sits on a black screen for a long time.
- **A second controller joins as the next player** (#68, #76).
  It no longer moves Player 1.
  The game uses it when you play with two people.

## [0.11.1] - 2026-11-27

A new shader no longer freezes the picture, and the world map no longer pins Mario to the course you just left.

### Changed

- **At 60 fps, course drawing and character models do less extra work.**

### Removed

- **Settings → Graphics no longer has Async shader compile.**

### Fixed

- **A new shader or graphics pipeline no longer freezes the picture while it compiles.**
  That draw appears once the compile finishes.
- **After you leave a course, the world map no longer pins Mario to that course.**

## [0.11.0] - 2026-11-25

Recomp Launcher can set the game up and start it, and Quick Save on the world map keeps the spot you saved (#14).

### New

- **Recomp Launcher can set the game up and start it.**
  Pick your own copy on the game's page.
  Setup runs once without a window, then Play starts the game.
  The page includes the picture, frame rate, and sound settings.
- **A raw disc image (`.iso`) is accepted the same way as a `.wud`.**

### Changed

- **The first start saves the default controls.**
- **Setup keeps a compiler it has already downloaded.**
  The next setup of that version does not download it again.

### Fixed

- **On the world map, the stick and + work while the GamePad screen is off.**
- **Quick Save on the world map keeps the spot you saved** (#14).

## [0.10.1] - 2026-11-24

Settings has a Cheats tab, the cannon from the World 1 castle to the airship no longer closes the game (#82), and a missing game folder names the full path (#85).

### New

- **Settings has a Cheats tab next to Mods.**
  Turn cheats off with Enable cheats to stop every cheat and gray out the tab.
  Infinite lives keeps Mario at 99 lives.
  Invincible stops hits from hurting him.
  Click a power-up in a course to give that power-up to Mario.

### Removed

- **Recomp Launcher is not in this release.**
- **The course pause menu no longer has a Settings button.**

### Fixed

- **The cannon from the World 1 castle to the airship no longer closes the game** (#82).
- **Mario can walk again after going through a door in a course.**
- **When Play cannot find the game folder, the message shows the full path and asks you to run setup again** (#85).

## [0.10.0] - 2026-11-21

Press M to mute, Recomp Launcher can set the game up, and the course pause menu opens Settings instead of the controller page.

### New

- **Press M to mute or unmute the game.**
  The game keeps that choice for the next start.
  `nsmbu open` starts with the sound off.
- **Recomp Launcher can set the game up and start it.**
  Every release includes `recomplauncher.json`.
  The launcher checks your copy, runs setup once without a window, shows this port's settings on the game's page, and starts the game.
  The copy can be a Cemu archive (`.wua`), a disc image (`.wud` or `.wux`), or the extracted game folder.
  Setup also takes a folder with `--image`.
  An extracted folder stays where it is, and Play still opens that folder.
  An update runs setup again so the game is built for that release.
  Setup prints progress lines for the launcher's setup screen.
  The README links to the game's page on Recomp Launcher.
- **On the course pause menu, Change Controller is Settings.**
  A or Enter plays the pause click and the button press together, then opens this overlay.
  It does not open the controller menu.
  The pause buttons stay hidden until the overlay closes, and the menu fades back in.
  Closing it returns to the pause menu.
  Continue returns to the course.
  The blue panel keeps its original height.
  Settings → Debug can turn that button off.
  Start with `--ingame-settings` and that press hides the pause menu until the overlay closes.
  The course stays paused.
  The same option adds a Settings button on the world-map start menu, under Change Controller, the next time the map loads.
  It stays off unless you start with that option.

### Changed

- **The README lists more of the port's features and the game program's command-line options.**
  It credits [NSMBU-Headers](https://github.com/aboood40091/NSMBU-Headers) for the headers and the decompilation.
- **The New Super Luigi U story-map notice appears again when that add-on is installed.**

### Fixed

- **Mario takes the controller in a course opened with `nsmbu run 1-1`.**
- **Dying or quitting a course opened with `nsmbu open 1-1` returns you to that course on the world map.**
  Mario uses his normal model there.
- **Pause-menu Settings returns you to the course.**
  After the overlay closes, Settings opens again, including from the next pause menu.
  Continue does not open the controller page, and the cursor is not left broken.
  The yellow cursor stays the size of the selected button, and the stick moves that cursor.
  The player stays still while the pause menu is open.
  Closing that menu and opening it again shows one panel with Continue, Quit, and Settings.
  Back closes the overlay and leaves that pause menu up.
  The yellow cursor does not stay on the course.
  Up and Down move the selection again.
  Pressing Settings again plays the click and the button press again.
- **The installer save screen imports an NSMBU save folder that contains `rp_personal_savedata.dat`.**
- **The world-map Settings button shows its own label, without the Main Menu icon.**
  It plays the same click as the other buttons, then opens the overlay.
  Button Settings stays closed.
  The six start-menu buttons and the yellow cursor stay hidden until the overlay closes.
  The cursor can move again, and it plays its move sound when it lands on Settings.
  Left from Settings moves the cursor onto Main Menu.
  A button drops its selected look when the cursor moves to another button.
  The start menu still moves after you select Settings.

### Removed

- **The old user-doc pages are gone.**
  That is the per-system pages, the terminal installer page, and the keys, files, and blocked-app pages.
- **The leftover Lua scripting runtime is gone.**

## [0.9.1] - 2026-11-07

Setup finishes on the USA or Europe base disc (#67).

### Fixed

- **Setup finishes on the USA or Europe base disc** (#67).

## [0.9.0] - 2026-11-07

You can add New Super Luigi U during setup, a burst of new shaders can compile without freezing the picture, and phones and PCs with an older Vulkan driver can start the game (#63).

### New

- **Setup can add a New Super Luigi U folder.**
  You can add it on the Keys screen, next to a disc image, or with an extracted game folder.
  A Cemu archive that already contains the matching add-on installs it with the game.
- **Settings → Graphics has Async shader compile, off by default.**
  Turn it on so a burst of new shaders does not freeze the picture.
  An object can be missing for a moment while its shader compiles.
- **Settings → Display has Stretch picture instead of widening the view, on by default.**
  Turn it off to keep the wider view on screens that are not 16:9.
  On, it stretches the 16:9 TV picture into the chosen shape, such as 21:9.
  The GamePad picture keeps its own shape.
- **Settings → Debug can add a Settings button on the world-map start menu.**
  It is off by default, and the menu becomes two rows of three the next time you open it.

### Changed

- **Vulkan starts in Vsync (smooth) when you have not chosen a presentation mode.**
- **A new shader keeps the last picture on screen until that shader is ready.**
  The shader you can see compiles before shaders that are off screen.
  Each shader compiles once, and the shader cache stores that program once.
  An existing cache still loads, then it is saved in the smaller form.
  The cache loads while the game starts, so the first frames no longer wait on that read.
- **Courses and the world map draw faster.**
  Courses draw faster when the frame rate is uncapped.
  The world map draws faster once the picture has settled.
  The hidden GamePad picture is not drawn, so the world map can hold a higher frame rate.
- **The New Super Luigi U story-map notice does not appear at startup.**
  When that add-on is installed, the eShop prompt stays off.
- **The performance overlay shows logic steps per second above the frame graph, and shader recompile time with the CPU and GPU lines.**
  The frame graph is green when the frame time meets your frame rate, shows the line only, and keeps each hitch until it scrolls off.
  It averages its numbers over the same two-second window as the frame graph.
  The numbers refresh every half second, and the graph keeps scrolling when the frame rate drops.
  A steady 60 fps no longer shows as 59.5.

### Removed

- **Lua mods and file-replacement packs no longer install.**
  The Mods tab installs Cemu graphics and shader packs only.
- **T no longer switches between 60 fps and 120 fps.**
  Choose the frame rate in the frame menu.
- **R no longer cycles the internal resolution.**
  Change it in Settings.

### Fixed

- **Phones and PCs whose Vulkan driver is 1.1 or 1.2, and has no dynamic rendering, can start the game** (#63).
- **60 fps on a high-refresh display keeps 60 logic steps a second.**
- **Foreground grass and flowers follow the camera between frames, including an up or down pan.**
  That pan no longer closes the course.
  The grass wave and sway follow the in-between pictures at high frame rates.
- **The ground and bricks follow the camera between frames, so they stay smooth with pipes and enemies.**
  The ground and the characters share one camera sample between frames, so the picture no longer jitters when the camera moves.
- **Crash recovery stays off until you turn it on in Save States.**
  A crash does not turn it on.

## [0.8.4] - 2026-11-03

The performance overlay shows 1% low FPS, and Windows on older Intel graphics no longer closes on the title screen after the intro (#60).

### New

- **The performance overlay shows 1% low FPS** in an FPS / AVG / 1% row.

### Changed

- **Controls always load from the controls file in your user folder.**
- **Install and first-run help in the online docs is grouped under the player guides.**
  The README install steps are unchanged on each platform.
- **Mods and the Mods tab work on base-disc builds, not only on 1.3.0 update dumps.**
- **New desktop setup and release packages use a top-level `installer/` folder.**
  Older release zips still unpack `tools/installer/`.

### Fixed

- **Windows on older Intel graphics no longer closes on the title screen after the intro** (#60).
- **Quitting a course you opened from the map returns you on that course's node.**
  The world map still shows the world entrance.
- **Opening a course from the map shows that course name on the loading card.**
  Quitting frames the opened course on the world map.
  After an intro skip, quitting puts the map player on the course you opened, not only on the save start.

## [0.8.3] - 2026-11-01

Settings no longer closes when you open Controls, and the menu scrolls when a tab does not fit.

### Fixed

- **Opening Settings on the Controls tab no longer closes the game** when the controller diagram is shorter than its layout needs.
- **Settings scrolls on desktop when a tab does not fit.**
  The scrollbar stays visible.

## [0.8.2] - 2026-11-01

On Android the app icon starts the game once setup is done, and Controls no longer draws on top of itself.

### Changed

- **Once a game is ready, the Android app icon starts the game.**
  The installer opens again only when you open a new version of the app.
  Long-press the icon and choose **Game setup** to open the installer.
- **On Android, Settings → Android → Quit to the installer leaves the game and opens the installer.**
  Closing the game no longer closes that screen.
- **On Android, Rebuild the game is under Play.**
  It runs setup again for this version of the app.

### Fixed

- **Windows on older Intel graphics no longer closes after the intro when the title screen loads.**
- **Android setup finishes translating the game.**
  It used to stop.
  Setup also finishes translating a USA or Europe base disc.
- **On Android, Controls is one page you can read.**
  Binding chips and leader lines no longer overlap, and touch option rows wrap.
  The page uses one scroll.
  The controller drawing is shown again, and it grows until the binding columns fit.
  List view stays off unless you turn it on.
- **On Android, a touch on a settings tab opens that tab.**
  Only the open tab is colored.
  Settings text shows arrow characters.
  Drag on the page to scroll.
- **On Android, Share log includes the setup log.**
  You can send a failed setup before the game has run.

## [0.8.1] - 2026-10-31

Mods work on the USA and Europe base disc, there is an iOS and iPadOS build, and press T to switch between 60 fps and 120 fps.

### New

- **Mods work on the USA and Europe base disc** (title version 0), not only on the 1.3.0 update or the combo packs.
- **iOS and iPadOS.**
  The Metal renderer runs in the app, with on-screen controls, game controllers, and hardware keyboards.
  Picture-in-picture puts the GamePad picture over the TV picture, and that picture takes touches.
- **Press T in the game window to switch between 60 fps and 120 fps.**
  This is frame interpolation on Vulkan and on macOS Metal.
- **Metal decodes BC1 to BC5 textures on upload** when the graphics card cannot sample them.

### Changed

- **The performance overlay has labeled rows** for output FPS, logic rate, CPU and GPU timing, and presentation settings.
  The debug sections are independent: output, graph, presentation, waits, and more.
  It no longer repeats the GPU name, driver, and Vulkan version in the corner.
  Those stay in Copy performance report.
  The frame graph uses green for a good frame time and fills under the line when a spike appears.
- **Settings uses a compact header.**
  The tabs sit on the same row as the close button, without the controller help line under the title.
  The close button sits higher in that row.
  The graphics card choice for the next start is at the bottom of the Graphics tab, not under Debug.
- **In-between frames blend every player's head and course model with the camera.**
  Mario's head, Luigi, and both Toads move with the rest of the body.
  They no longer stay on the 60 Hz step.
  Moving with the camera no longer leaves models half a step behind the view.
- **A full rebuild picks up the latest hook changes,** so a fix that needs a new hook is in the game after you rebuild.
  That rebuild no longer stops on the save-debug hooks after those files change.

### Fixed

- **Boost Rush no longer closes when a Mii is drawn before its shader exists.**
  On a USA or Europe base disc, Boost Rush no longer closes while the course loads.
- **Android setup finishes translating when the phone's Python has no multiprocessing module.**
  It uses one process instead of stopping.
- **Course tiles stay visible on Metal when internal resolution is above 1x.**
- **World-map shadows no longer flicker at 120 fps.**
  The picture is taken on the in-between frame, after the light maps are ready.
- **120 fps no longer steps the camera backward on the in-between frame.**
  Changing the frame rate drops the saved poses instead of blending across the gap.
- **On iOS, the on-screen stick works while the GamePad picture fills the screen,** as it does on the world map.

## [0.8.0] - 2026-10-30

There is an Android setup app, more frame rate choices, and a high frame rate holds the rate you pick.

### New

- **Android setup app for phones and emulators.**
  You add your own game.
  The download does not include game code.
  Touch controls, full screen, and save import and export are included.
- **More frame rate choices.**
  Unlocked, a custom rate from 60 to 1000, a 30 fps preset, and 360p and 540p internal resolution.
- **Start and Select together, or R3, open Settings,** as well as the backtick key or F12.
- **Windows on ARM64 builds.**

### Changed

- **The GamePad screen starts off.**
- **High frame rates keep normal game speed.**
- **On Android, Settings is larger and easier to use** with touch or a controller.
- **Setup and a full rebuild use every CPU core,** so they finish sooner.

### Fixed

- **A high frame rate no longer stalls on a black loading screen or makes Mario jitter, and it holds the rate you pick.**
  A logic step that runs a little long no longer drops the picture rate back to 60.
- **On Android, the Controls diagram no longer overlaps the options.**
- **30 fps no longer closes the game on some screen changes, and switching back to 60 fps stays at 60.**
- **Settings text fields accept keyboard input while the overlay is open.**
- **You can pick which graphics card Vulkan uses.**
  On Metal, used ?
  blocks stay visible.
  The window title no longer shows garbled punctuation.

## [0.7.2] - 2026-10-27

On a 21:9 screen, course scenery no longer pops in at the old 16:9 edge.

### Fixed

- **On 21:9, enemies, blocks, bushes, and other course scenery no longer pop in at the old 16:9 edge.**
  The title parade stays centered.

## [0.7.1] - 2026-10-27

Aspect ratio is under Settings → Display, and a 21:9 picture keeps menus and the HUD on screen.

### Changed

- **Aspect ratio is under Settings → Display, and it is marked experimental.**
- **An ultrawide layout keeps the edge HUD on the screen,** with the same side margin as 16:9.
  Centered menus and the title stay in a 16:9 frame while the world view expands.
  Only the TV view grows.
  The GamePad picture is not stretched.

### Fixed

- **The aspect ratio you choose in Settings is restored on the next launch.**
  A set `NSMBU_ASPECT` value still overrides the saved choice.
- **Setup lets you choose Copy saves and settings from another NSMBU folder** when no earlier install is detected.
- **Install and setup work when the install path contains square brackets.**
- **On 21:9, the picture fills the wide frame.**
  World-map Menu, Map View, and Items labels stay on their buttons.
  Title characters stay centered under the logo.
  Fades fill the wide picture.
  File-select art fills the frame, and the buttons and cards stay 16:9.
  Title-screen scenery at the edges no longer pops in late.
  The title screen no longer shows a one-pixel bright column on the far right.
  The world map no longer shows dark bars just outside the old 16:9 frame.

## [0.7.0] - 2026-10-26

Settings shows a preview of your save, a wider window shows more of the scene, and setup compiles shaders before you play.

### New

- **Settings → Saves shows a short preview of the real game save:** the files, the world, the lives, and the play time.
  It opens that saves folder from the top of the tab.
- **The performance overlay shows average fps and logic steps per second, plus GPU and CPU time.**
  Reset clears those averages.
  Copy performance report includes them.
  The frame rate is shown once, above the frame-time graph.

### Changed

- **A wider or taller window shows more of the scene** instead of stretching a 16:9 picture.
  The HUD stays in its original frame.
- **Changing the language, or Restart on a content mod, relaunches the app,** the same way as switching Metal and Vulkan.
  The restart confirmation stays centered on screen.
- **Setup compiles shaders as part of install, repair, and update,** after the game is built.
  Menu and Ready to play keep a Recompile shaders button to run that pass again.
- **Settings → Language lists only the text languages on the installed disc.**
  A USA dump shows English, French, and Spanish.
  A European dump adds the other European languages.
- **Settings tabs:** Controls is first.
  Saves sits between Audio and Mods.
  Debug is capitalized.
- **The window title no longer shows a live frame rate.**
  Use the performance overlay for fps.
  That overlay no longer shows the renderer, scale, and frame-mode footer under the graph.

### Fixed

- **World-map shadows no longer flicker at 120 or 144 fps.**
- **144 and 165 fps keep the rate you select** when a frame runs early or late.
  A late frame no longer restarts the schedule and settles well below the selection.
  An early world-map frame shows on the next time slot instead of being dropped.
- **A high frame rate keeps normal game speed,** 60 steps a second.
  Dropping every in-between frame no longer leaves the game running about twice as fast.

## [0.6.3] - 2026-10-25

Entering another course from the world map at a high frame rate no longer closes the game, and a Quick Save is still there after you quit.

### Changed

- **A portable save state that does not match your game save is refused.**
  Use a state file from the same save slot on this machine.

### Fixed

- **Entering another course from the world map at a high frame rate no longer closes the game.**
- **A Quick Save is still there after you quit and start the game again.**
  The file shows that course progress, and opening the file keeps it.
- **You can take a save state on the world map and inside a course.**

### Removed

- **The published game no longer accepts the live control link** that `nsmbu` uses to press buttons and read status while you play.
  A build you compile yourself still supports it.

## [0.6.2] - 2026-10-24

The picture no longer freezes while the music keeps playing.

### Fixed

- **The picture no longer freezes while the music keeps playing.**
  That freeze happened when one frame's pictures were different sizes.

## [0.6.1] - 2026-10-24

The world map accepts input after the opening cinematic, and loading or quitting a course no longer closes the game.

### Removed

- **Opening a course directly no longer rewrites the loading card's world name or green level number.**

### Fixed

- **The world map accepts input after the opening cinematic.**
  It also shows the course number.
- **Loading another course while you are already playing one no longer closes the game.**
- **Quitting to the world map from a course you opened no longer closes the game.**

## [0.6.0] - 2026-10-24

The Europe base disc runs without the 1.3.0 update, up to four controllers work as separate players, and setup can compile shaders before you play.

### New

- **The Europe base disc runs without the 1.3.0 update.**
  Mods still need that update.
- **Up to four controllers work as separate players,** with bindings for each player and an option to keep one layout for every player.
- **Setup can compile shaders before you play,** with a progress bar.
  You can skip it.
  Shaders still compile during play, which can stutter.

### Changed

- **A higher frame rate keeps normal game speed and draws in-between frames,** so characters move between the game's 60 steps.
  144 fps is available.
  These options are experimental.
- **The renderer uses less CPU each frame,** so a busy scene and a high frame rate hold their speed better.
- **Save states are small again.**
  Turn on Full save states in the Saves tab for an exact copy of the running game.
  A full state already in a slot still loads when it is the newest file there.
- **The settings overlay is wider, and its title bar matches the panel.**
  There is no separator line, so it no longer looks like a window you can drag.

### Removed

- **The frame rate is gone from the window title.**

### Fixed

- **Quitting to the world map from a course you started in puts Mario on that course's node.**
- **Frames stay evenly spaced while the game is waiting for the display.**
- **The Keys screen takes the disc key and the Wii U common key** typed or pasted as 32 hex digits.
  A key file saved by Notepad, or a Cemu `keys.txt`, works too.

## [0.5.0] - 2026-10-19

Europe 1.3.0, the USA and Europe combo packs, and the USA base disc run.
Crash dialogs offer Report crash and Report issue.

### New

- **Europe NSMBU 1.3.0 works.**
- **The USA and Europe NSMBU + NSLU packs work.**
- **The USA base disc runs without the 1.3.0 update.**
  Mods still need that update.
  You can install from the base disc alone.
  The 1.3.0 update folder is optional.
  Setup refuses an update-only dump and says why.
- **Crash and setup error dialogs stay compact and offer Report crash and Report issue.**
- **Cemu content mods work.**
  Drop them into the mods folder, enable them in the F12 menu, then restart.

### Changed

- **Report crash and Report issue leave Logs empty for you to attach.**
  They fill Platform from this machine, and they put the error dialog text in From the app.
  The copied report names the real NSMBU save files.
- **The Keys screen accepts a pasted disc key.**
  The screen is easier to read.
- **Save states use `.nsstate` names and a new full-state format.**
  An older full state no longer loads.
- **Mod settings live in one `mods.json`.**
  A mod can use radio options.
  A number option in the Mods tab honors its step.
- **Installer progress is easier to read.**
  Save import looks for the real NSMBU save files.

### Fixed

- **Large courses run more smoothly.**
- **World-map paths stay above the hill.**
- **Report crash closes the error dialog** after it opens GitHub and the logs folder.
- **Closing the error viewer no longer pauses or slows the map.**

## [0.4.2] - 2026-10-14

Install progress gives the steps room, and the setup window follows the system theme.

### Changed

- **Install progress gives space to the steps.**
  Details stays readable.
- **Translating the game code shows live progress.**

### Fixed

- **The setup window follows the system theme.**
- **Setup buttons and long labels no longer clip.**

## [0.4.1] - 2026-10-14

The first setup finishes translating the game code.

### Fixed

- **The first setup finishes translating the game code.**
  That step no longer fails on a new install.

## [0.4.0] - 2026-10-14

Cemu content packs work without a manifest, and the TV window size is remembered.

### New

- **A Cemu content pack works without a `manifest.json` from you.**
- **The game keeps running when the window is not focused.**

### Changed

- **Mod packages live under Mods → Open mods folder.**
  The Mods tab opens that folder and scans again while every package is off.
- **The TV window size is remembered** the next time you start.
- **Textures decode faster.**

### Removed

- **The old `ModManager/` folder is gone,** with no move of its files.
- **Bloom and ambient-occlusion controls are gone from Graphics.**

## [0.3.0] - 2026-10-13

Luau mods, an Audio tab, and the settings overlay opens with the backtick key or F12.
This version is USA 1.3.0 only.

### New

- **Luau mods,** with optional game content and reload while the game is running.
- **A mod can list and spawn live level actors,** and it can use level and player helpers.
- **Settings has an Audio tab:** mute, volume, and TV, GamePad, or Auto output.
- **The performance overlay breaks down where time went:** the GPU, renderer CPU, vsync, waits, and idle.

### Changed

- **The settings overlay opens with the backtick key or F12.**
- **F1 to F5 load save-state slots.**
- **The Controls stick dead zone applies to a gamepad.**
- **Textures decode faster.**
  A save state loads and restores faster.
- **This version is USA 1.3.0 only.**

### Fixed

- **The game no longer closes while it starts, or while it lines up a frame to draw.**
- **The path on the world map no longer shows a seam.**
- **A save state loads after a rebuild.**

## [0.2.0] - 2026-10-10

World 1-1 through 1-3 are playable.
The frame rate often stays below 60 fps.

### New

- **World 1-1 through 1-3 are playable.**
  Performance is low, and the frame rate often stays below 60 fps.

### Changed

- **The default keyboard maps Run to Y and the spin jump to ZR.**
- **Controls uses a more consistent size.**

### Fixed

- **World 1-1 no longer closes the game.**
- **The background no longer flickers.**
- **Starting at 2x resolution no longer corrupts textures.**
- **Save states load.**
- **Audio playback is more reliable.**

## [0.1] - 2026-10-09

The download is the program and the installer.
The first start builds the game from your dump.

### New

- **The download is the program and the installer.**
  The first start builds the game from your dump.
- **The frame menu offers 60 to 240 fps.**
  Game logic stays at 60 steps a second.

### Changed

- **The TV and the GamePad show their pictures together,** on one refresh of the screen.

[Unreleased]: https://github.com/nsmbu-recomp/nsmbu-recomp/compare/v0.17.0...HEAD
[0.17.0]: https://github.com/nsmbu-recomp/nsmbu-recomp/compare/v0.16.1...v0.17.0
[0.16.1]: https://github.com/nsmbu-recomp/nsmbu-recomp/compare/v0.16.0...v0.16.1
[0.16.0]: https://github.com/nsmbu-recomp/nsmbu-recomp/compare/v0.15.1...v0.16.0
[0.15.1]: https://github.com/nsmbu-recomp/nsmbu-recomp/compare/v0.15.0...v0.15.1
[0.15.0]: https://github.com/nsmbu-recomp/nsmbu-recomp/compare/v0.14.0...v0.15.0
[0.14.0]: https://github.com/nsmbu-recomp/nsmbu-recomp/compare/v0.13.3...v0.14.0
[0.13.3]: https://github.com/nsmbu-recomp/nsmbu-recomp/compare/v0.13.2...v0.13.3
[0.13.2]: https://github.com/nsmbu-recomp/nsmbu-recomp/compare/v0.13.1...v0.13.2
[0.13.1]: https://github.com/nsmbu-recomp/nsmbu-recomp/compare/v0.13.0...v0.13.1
[0.13.0]: https://github.com/nsmbu-recomp/nsmbu-recomp/compare/v0.12.0...v0.13.0
[0.12.0]: https://github.com/nsmbu-recomp/nsmbu-recomp/compare/v0.11.1...v0.12.0
[0.11.1]: https://github.com/nsmbu-recomp/nsmbu-recomp/compare/v0.11.0...v0.11.1
[0.11.0]: https://github.com/nsmbu-recomp/nsmbu-recomp/compare/v0.10.1...v0.11.0
[0.10.1]: https://github.com/nsmbu-recomp/nsmbu-recomp/compare/v0.10.0...v0.10.1
[0.10.0]: https://github.com/nsmbu-recomp/nsmbu-recomp/compare/v0.9.1...v0.10.0
[0.9.1]: https://github.com/nsmbu-recomp/nsmbu-recomp/compare/v0.9.0...v0.9.1
[0.9.0]: https://github.com/nsmbu-recomp/nsmbu-recomp/compare/v0.8.4...v0.9.0
[0.8.4]: https://github.com/nsmbu-recomp/nsmbu-recomp/compare/v0.8.3...v0.8.4
[0.8.3]: https://github.com/nsmbu-recomp/nsmbu-recomp/compare/v0.8.2...v0.8.3
[0.8.2]: https://github.com/nsmbu-recomp/nsmbu-recomp/compare/v0.8.1...v0.8.2
[0.8.1]: https://github.com/nsmbu-recomp/nsmbu-recomp/compare/v0.8.0...v0.8.1
[0.8.0]: https://github.com/nsmbu-recomp/nsmbu-recomp/compare/v0.7.2...v0.8.0
[0.7.2]: https://github.com/nsmbu-recomp/nsmbu-recomp/compare/v0.7.1...v0.7.2
[0.7.1]: https://github.com/nsmbu-recomp/nsmbu-recomp/compare/v0.7.0...v0.7.1
[0.7.0]: https://github.com/nsmbu-recomp/nsmbu-recomp/compare/v0.6.3...v0.7.0
[0.6.3]: https://github.com/nsmbu-recomp/nsmbu-recomp/compare/v0.6.2...v0.6.3
[0.6.2]: https://github.com/nsmbu-recomp/nsmbu-recomp/compare/v0.6.1...v0.6.2
[0.6.1]: https://github.com/nsmbu-recomp/nsmbu-recomp/compare/v0.6.0...v0.6.1
[0.6.0]: https://github.com/nsmbu-recomp/nsmbu-recomp/compare/v0.5.0...v0.6.0
[0.5.0]: https://github.com/nsmbu-recomp/nsmbu-recomp/compare/v0.4.2...v0.5.0
[0.4.2]: https://github.com/nsmbu-recomp/nsmbu-recomp/compare/v0.4.1...v0.4.2
[0.4.1]: https://github.com/nsmbu-recomp/nsmbu-recomp/compare/v0.4.0...v0.4.1
[0.4.0]: https://github.com/nsmbu-recomp/nsmbu-recomp/compare/v0.3.0...v0.4.0
[0.3.0]: https://github.com/nsmbu-recomp/nsmbu-recomp/compare/v0.2.0...v0.3.0
[0.2.0]: https://github.com/nsmbu-recomp/nsmbu-recomp/compare/v0.1...v0.2.0
[0.1]: https://github.com/nsmbu-recomp/nsmbu-recomp/releases/tag/v0.1
