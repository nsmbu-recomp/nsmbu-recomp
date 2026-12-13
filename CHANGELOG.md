# Changelog

What changed in each update of the New Super Mario Bros. U native port.
The same notes are on [Releases](https://github.com/nsmbu-recomp/nsmbu-recomp/releases).

[Unreleased](#unreleased) is the next update.
Releases through 0.13.3 keep the lists they shipped with.
From the next release on, each update opens with a short summary, then New, Changed, and Fixed.

## [Unreleased]

The next update: setup compiles course shaders before you play, the sound keeps its highs, and the cannon close-up before Morton no longer closes the game (#133).

### New

- **Course shaders before you play.** Setup compiles the shaders for the course entrances in worlds 1 through 9, so the first visit to those courses waits on fewer shaders. A shader that is not in the game files, or a room the entrance did not draw, can still wait once the first time it appears. After a graphics driver update, **Recompile shaders** builds those pipelines again. The translated shaders from the last run stay.
- **Settings → Debug lists each switch.** Turn one on there, then restart the game. Automation switches (`NSMBU_TEST_*`) stay hidden until you turn on **Show automation variables**.

### Fixed

- **The game's sound has its highs back.** Each voice was mixed with a straight line between two samples, and the step from 32 kHz to 48 kHz used that same line. Highs were quieter, and the top of the sound was gritty. The mix now uses the audio chip's own sample-rate conversion.
- **The cannon close-up before Morton no longer closes the game** (#133). That shot read an empty spot in memory, and the game closed. The close-up plays, and the game stays open.
- **A shader that crashes while it compiles no longer stops the next start.** The game leaves that shader out and starts. A later update can try it again.
- **A graphics card you chose that cannot show the window goes back to the automatic choice.** The game tells you, then uses the automatic card. On Windows and iOS it shows that notice and stops, because those systems cannot restart the game for you.
- **On Wayland, an NVIDIA card shows the picture without a stall.** The game turns off a sync step that card waits on. A value you set yourself is kept.
- **On Android, low memory frees pictures the game can draw again, and a save does not start.** The save says that slot was not saved because memory is low.
- **Above 60 fps, the ground stays with the characters when the camera moves.** Some ground was drawn from an older camera moment than the characters, so it slid. Both now use the same moment.
- **`--open` starts the course, and leaving it returns you to that spot on the world map.** `--open 1-1` skips the intro and starts at that course's entrance with the players from save file 1. `--open 1-1:2` uses save file 2, and `:3` uses save file 3. After you leave, the map takes the stick, the tower is open, and the coin row does not show a checkpoint you did not collect. For a course numbered 42 or higher, the map camera frames that course.
- **A loaded save state on the world map frames that course.** Loading the state puts the map camera on the course in that state.

## [0.13.3] - 2026-12-10

### Changed

- The game log records the pace about every 5 seconds. The line has swaps per second, logic steps per second, the slowest swap, and how many swaps were slow.
- A swap that is much slower than the recent pace writes one line. The log writes at most one of those lines each second.

### Fixed

- The world map is faster again. It slowed down in 0.13.0 because every graphics command did extra work (#125).
- The game log no longer writes a block of null bytes that hides the later lines (#125).
- On a GPU with no depth clamp, the game draws the picture after the first cinematic (#124).
- File select no longer crashes when a content mod leaves out a menu part (#126).

## [0.13.2] - 2026-12-10

### Added

- Settings shows the recomp version and game region and version above the tabs (for example `0.13.2 USA 1.3.0`).
- Setup can skip shader precompile. Leave "Compile shaders before you play" off, or choose Skip while that step runs. The game compiles a shader the first time a scene needs it.
- In Recomp Launcher, turn on "Skip shader precompile" before setup. The launcher setup screen has no Skip button (#123).

### Changed

- The window title is only the game name. Version and region details are in Settings.
- Display settings choose the performance readout: Off, FPS, or Full.
  Shader recompile time is no longer measured or shown.
- Settings, Debug, Logs can record performance, graphics, input, audio, or stalls.
  These logs slow the game and the log file grows quickly. Turn the box off after you save the log.
- The log lists every saved setting when the game starts. The log records each later change.

### Fixed

- Shader precompile finishes, and setup continues. It no longer stops or closes when that step ends.
- Shader precompile counts the shaders for this computer first, then compiles that number. The bar shows how many of that count are done. The step ends if that count stops moving, or if the game stops responding. On Android, the bar uses that same count (#123).
- On Android, shader precompile is the last setup step. The setup progress screen stays up, and the game stays hidden. The bar is a normal progress bar, and the count is the shaders saved for this device. Gamepad and stick input do not reach the game during that step.
- On Android, Settings shows the recomp and game version on the same row as the close button, on the right, the same as on desktop. The tabs start on the next row.
- On Linux, the TV window no longer stays black when it opens without keyboard focus.
- Above 720p, the TV picture shows. The higher-detail TV target no longer stops the frame.
- The game no longer hangs or closes after a graphics copy fails during a course, including the Ludwig airship boss (#110).
- Above 720p, cloud shadows stay smooth. The TV picture keeps more color detail for those surfaces (#69).
- Setup downloads the compiler again when a saved copy has no compiler program.
  If that program is still missing, the error names it (#113, #121).
- On Windows, setup continues past the start of translation when RecompLauncher starts it (#116).

## [0.13.1] - 2026-12-09

### Added

- Controls lists Back. The default keys are J and Esc, so keyboard menus can go back.
  A saved key is kept. When Back has no keys, they become J and Esc.
  When the second key is empty, it becomes Esc.

### Fixed

- On Android, Play starts the game after setup. The app no longer stops with an SDL version error (#112).
- On older Intel graphics in Windows, shader precompile finishes, and the game picture shows in the window (#104).
- In a menu, the south button accepts and the east button goes back on the GamePad, Pro Controller, and Wii Remote.
  East does not also accept, including on a second controller.
  On a Wii Remote, east jumps in a level, and Run still dashes.
- Setup continues when a New Super Mario Bros. U + New Super Luigi U pack is given an extra Luigi U folder.
  That pack already includes Luigi U, so the extra folder is left unused.

## [0.13.0] - 2026-12-07

### Added

- Controllers can act as a Wii Remote.
  The original game disc uses that for every player after the first (#98).
- Setup stops a raw .iso or .wud that is the size of a known disc but is not a copy of that disc.
- A mod that the launcher turns on is on when the game starts.
- The on-screen controls have a Settings button at the top of the screen.
- On Android, the first Play compiles shaders for that device before the game starts (#83).
  Back or Skip leaves this step.
  The game can compile other shaders during play.

### Changed

- Jump uses the south button by default.
  Left Shift is the Run key.
  A saved control file keeps its old keys until you reset controls.
- Pictures that use the same settings are drawn together, so each frame does less work.
- Solid shapes that cover the window take less graphics work.
- On Mali and PowerVR, each frame does less graphics work.
- A frame that finishes just after its screen refresh is shown then.
  It no longer waits for the next refresh.
- On Android, a 60 fps frame that is ready early waits so the pictures stay evenly spaced.
- On Mac, the first start compiles fewer copies of the same shader.

### Fixed

- The world map stays open when course zoom data is missing (#102).
- File select stays open when a content mod leaves out a layout part (#101).
- Spin works from a shoulder button when the controller acts as a Wii Remote.
- Run keys dash when the game uses a Wii Remote.
  The original disc has no Pro Controller, so that setting uses a Wii Remote.
- Sharing a key with the other button for the same action no longer turns that row orange.
  Orange still means the key is also used for a different action.
- On Windows, player 2 uses the controller that was already found, instead of a second entry with a guessed button map (#98).
  Closing Settings returns that controller to the game menus.
- Back in Settings closes an open list.
  Settings stays open.
- The left stick moves you by how far you push it (#98).
- A controller still drives the GamePad when that screen is off (#98).
- A second controller uses the same directions and face buttons as the first (#98).
- On the original USA and Europe discs, a second controller's directions and face buttons match the GamePad (#98).
- On Mac, a picture that writes depth still appears when that frame has no depth buffer.

## [0.12.0] - 2026-11-29

### Changed

- After a crash, attach the crash file to the bug report.
  The form no longer has a From the app box.
- Walk up is now called Climb.
- Jump, Run, and Spin are each one line, the same as the other controls.
  The other button for that move still works.
- On Controls, each action has its own line, such as Climb or Pause.
  The lines are grouped under Movement, Actions, Misc, and Gyro Emulation.
  Each line has two keyboard keys and one controller button.
  A dash means that spot is empty.
- The D-pad is not on this list.
  You can still move with the D-pad, and with the 1, 2, 3, and 4 keys.
- The left stick click is not on this list.
  The X key still presses it.
- The right stick click is named Settings.
- Bubble, zoom out is not on this list.
- A live view of your sticks and shoulder triggers sits at the top right.
  The circle on a stick shows how far you must push it before the game reacts.
- Copy to other players sits next to Reset to defaults.
  It copies this player's controller setup to the others one time.
  The keyboard stays with Player 1.
- Each player can choose which controller they use.
- On Controls, only Player 1 can be the Wii U GamePad.
  Players 2–4 always use Pro Controllers.
- The GamePad / Pro Controller choice sits at the bottom of Controls.
  Player 1 defaults to the Wii U GamePad.
- In Settings, the left stick moves the highlight the same way the D-pad does.
- When you change a control, the game waits for the new key or button.
  A quick tap of Back does not cancel this.
  Hold Start to cancel.
  Push a stick most of the way across to set that direction.
- If you clear Jump, the game asks you before Settings closes.
  Before you enter a level, the A, B, X, and Y buttons, the D-pad, the left stick, and Start still work in menus.
- You can tilt the GamePad with the arrow keys or the right stick.
  Set these under Gyro Emulation, next to Recalibrate.
  When you let go, the tilt returns to flat.
- A controller button shows its letter, its PlayStation shape, and where it sits.
  For example: A / Cross / South.
- Cheats are off the first time you play.
  Turn them on with Enable cheats on the Cheats page.
- Setup asks you to pick the key file for your game disc.
  The file can have any name.
  You can skip this if your game is one packed file, or a folder of game files.
  If you skip it and a key file has the same name as your game, setup uses that key.

### Removed

- The pictures of the controller are gone from Controls.
  The Nintendo or Xbox button-name choice is gone too.

### Fixed

- Cemu content packs (such as level replacements) work again.
  Drop a folder with `rules.txt` and a `content/` tree into the mods folder, enable it in the Mods tab, then restart.
- Reset to defaults is on the screen, so you can press it.
  Confirming that question puts this player's controls back to the defaults.
- Platforms that you tilt now follow your tilt controls.
  When you are not pushing the stick or holding an arrow key, the platform sits flat.
  Push left or right to lean it.
- When the picture updates faster than 60 times a second, the ground stays under Mario.
  It no longer slides away from him.
- Entering a pipe, finishing a level, opening a course from the world map, or dying in Boost Rush no longer closes the game when the picture updates faster than 60 times a second (#92, #93, #97).
- The opening story cinematics on Android no longer sit on a black screen for a long time on the first run while new shaders compile (#83).
  The last picture stays up until the new shaders are ready.
- Plug in a second controller and it joins as the next player.
  It no longer moves Player 1.
  The game uses it when you play with two people (#68, #76).

## [0.11.1] - 2026-11-27

### Changed

- At 60 fps, course drawing and character models do less extra work.

### Removed

- Settings → Graphics no longer has Async shader compile.

### Fixed

- A new shader or graphics pipeline no longer freezes the picture while it compiles.
  That draw appears once the compile finishes.
- After you leave a course, the world map no longer pins Mario to that course.

## [0.11.0] - 2026-11-25

### Added

- RecompLauncher can set the game up and start it.
  Pick your own copy on the game's page.
  Setup runs once without a window, then Play starts the game.
  The page includes the picture, frame rate, and sound settings.
- A raw disc image (`.iso`) is accepted the same way as a `.wud`.

### Changed

- The first start saves the default controls.
- Setup keeps a compiler it has already downloaded.
  The next setup of that version does not download it again.

### Fixed

- On the world map, the stick and + work while the GamePad screen is off.
- Quick Save on the world map keeps the spot you saved (#14).

## [0.10.1] - 2026-11-24

### Added

- The settings menu has a Cheats tab next to Mods.
  Turn cheats off with Enable cheats to stop every cheat and gray out the tab.
  Infinite lives keeps Mario at 99 lives.
  Invincible stops hits from hurting him.
  Click a power-up in a course to give that power-up to Mario.

### Removed

- RecompLauncher is not in this release.
- The course pause menu no longer has a Settings button.

### Fixed

- The game no longer closes when you take the cannon from the World 1 castle to the airship (#82).
- Mario can walk again after going through a door in a course.
- When Play cannot find the game folder, the message shows the full path and asks you to run setup again (#85).

## [0.10.0] - 2026-11-21

### Added

- Press M to mute or unmute the game.
  The game keeps that choice for the next start.
- RecompLauncher support: a `recomplauncher.json` in every release.
  The launcher checks the player's copy, runs the setup once without a window
  (extracting the game files and building the game code from them), shows the
  port's settings on the game's page, and starts the game directly.
  The copy can be a Cemu archive (.wua), a disc image (.wud or .wux), or the
  extracted game folder; the setup takes a folder through `--image` too.
  An extracted folder stays where it is, and Play still opens that folder.
  An update runs the setup again so the game is built for that release.
  The setup prints `progress` lines for the launcher's setup screen
  (`installer/setup.py --launcher-progress`, also used with `--console-setup`
  on Windows and `installer/recomplauncher-prepare.sh` on macOS and Linux).
- The README links to the game's page on RecompLauncher.
- On the course pause menu, Change Controller is Settings.
  A or Enter plays the pause click and the button press, then opens this overlay.
  The pause buttons stay hidden until the overlay closes.
  Closing the overlay returns to the pause menu.
  Start the game with `--ingame-settings` and that press hides the pause menu.
  Closing the overlay shows the pause menu again, including its buttons.
  Continue from that menu returns to the course, and Settings opens this overlay again.
  The blue panel keeps its original height.
  Settings → Debug can turn that button off.

### Changed

- `nsmbu open` starts with the sound off.
- The README lists more of the port's features.
- The README lists the game program's command-line options.
- The README credits [NSMBU-Headers](https://github.com/aboood40091/NSMBU-Headers) for the headers and the decompilation.
- The New Super Luigi U story-map notice appears again when that add-on is installed.

### Fixed

- Mario takes the controller in a course opened with `nsmbu run 1-1`.
- Dying or quitting a course opened with `nsmbu open 1-1` returns you to that course on the world map with Mario's normal model.
- Settings opens again after that overlay closes, and again from the next pause menu.
- After Settings, Continue returns to the course without the controller page or the broken cursor.
  The yellow cursor stays the size of the selected button, and the stick moves that cursor.
  The player stays still while the pause menu is open.
  Closing that menu and opening it again shows one panel with Continue, Quit, and Settings.
- Back closes the pause-menu settings overlay and leaves that pause menu up.
  The yellow cursor does not stay on the course.
  Up and Down move the selection again after that close.
  That close leaves the normal pause menu.
  Continue then returns to the course.
- A or Enter on the pause menu Settings row opens this overlay.
  It does not open the controller menu.
  Closing the overlay does not open that menu either.
- Pressing Settings again after that overlay closes plays the click and the button press again.
- The pause menu Settings click and the button press start together.
- Closing that overlay fades the pause menu back in.
- The installer save screen imports an NSMBU save folder that contains `rp_personal_savedata.dat`.
- Settings → Debug → **Settings button on the start menu** adds that button under Change Controller when the world map loads.
  The button stays off unless the game is started with `--ingame-settings`.
- With that same option, the course pause Settings button opens this overlay and hides the pause menu.
  That press does not open the controller menu.
  Closing the overlay shows the pause menu again, and the course stays paused.
  Continue from that menu returns to the course.
  Settings opens this overlay again.
- The world-map start menu still moves after you select that Settings button.
- The world-map Settings button shows its label without the Main Menu icon.
- Pressing that Settings button plays the same click as the other buttons, then opens the overlay.
  Button Settings stays closed.
- The six start-menu buttons stay hidden until the settings overlay closes.
- The yellow selection cursor hides with those buttons, and it can move again after the overlay closes.
- Left from Settings moves the yellow cursor onto Main Menu after that overlay closes.
- A start-menu button drops its selected look when the cursor moves to another button.
- The cursor plays its move sound when it lands on Settings.

### Removed

- The per-system pages under the user docs.
- The terminal installer page.
- The keys, files, and blocked-app pages under the user docs.
- The leftover Lua scripting runtime is gone.

## [0.9.1] - 2026-11-07

### Fixed

- Setup finishes on the USA or Europe base disc (#67).

## [0.9.0] - 2026-11-07

### Added

- The installer can add a New Super Luigi U folder on the Keys screen, next to a disc image, or with an extracted game folder.
  A Cemu archive that already contains the matching add-on installs it with the game.
- Settings → Graphics has **Async shader compile**, off by default.
  Turn it on so a burst of new shaders does not freeze the picture.
  An object can be missing for a moment while its shader compiles.
- Settings → Display has **Stretch picture instead of widening the view**, on by default.
  Turn it off to keep the wider view on screens that are not 16:9.
- Settings → Debug can add a **Settings** button on the world-map start menu.
  It is off by default, and the menu becomes two rows of three the next time you open it.

### Changed

- Vulkan starts in **Vsync (smooth)** when you have not chosen a presentation mode.
- A new shader keeps the last picture on screen until that shader is ready.
  The shader you can see compiles before shaders that are off screen.
- Each shader compiles once, and the shader cache stores that program once.
  An existing cache still loads, then it is saved in the smaller form.
- Courses draw faster when the frame rate is uncapped.
- The world map draws faster once the picture has settled.
- The hidden GamePad picture is not drawn, so the world map can hold a higher frame rate.
- The New Super Luigi U story-map notice does not appear at startup.
- The performance overlay shows logic steps per second above the frame graph, and shader recompile time with the CPU and GPU lines.
- The performance overlay frame graph is green when the frame time meets your frame rate, shows the line only, and keeps each hitch until it scrolls off.

### Removed

- Lua mods and file-replacement packs no longer install.
  The Mods tab installs Cemu graphics and shader packs only.
- `T` no longer switches between 60 fps and 120 fps.
  Choose the frame rate in the frame menu.
- `R` no longer cycles the internal resolution.
  Change it in Settings.

### Fixed

- Phones and PCs whose Vulkan driver is 1.1 or 1.2, and has no dynamic rendering, can start the game (#63).
- **Stretch picture instead of widening the view** stretches the 16:9 TV picture into the chosen shape, such as 21:9.
  The GamePad picture keeps its own shape.
- 60 fps on a high-refresh display keeps 60 logic steps a second.
- Foreground grass and flowers follow the camera between frames, including an up or down pan.
  That pan no longer crashes the course.
- Foreground grass wave and sway follow the in-between pictures at high frame rates.
- The ground and bricks follow the camera between frames, so they stay smooth with pipes and enemies.
- The ground and the characters share one camera sample between frames, so the picture no longer jitters when the camera moves.
- The shader cache loads while the game starts, so the first frames no longer wait on that read.
- Crash recovery stays off until you turn it on in Save States.
  A crash does not turn it on.
- The performance overlay averages its numbers over the same two-second window as the frame graph.
  The numbers refresh every half second, and the graph keeps scrolling when the frame rate drops.
- A steady 60 fps no longer shows as 59.5 on the performance overlay.
- When New Super Luigi U is installed, the eShop prompt stays off.

## [0.8.4] - 2026-11-03

### Added

- The performance overlay shows 1% low FPS in an FPS / AVG / 1% row.

### Changed

- Controls always load from the controls file in your user folder.
- Install and first-run help in the online docs is grouped under user-facing guides; README install steps are unchanged on each platform.
- Mods and the Mods tab work on base-disc builds, not only on 1.3.0 update dumps.
- New desktop setup and release packages use a top-level `installer/` folder.
  Older release zips still unpack `tools/installer/`.

### Fixed

- Windows on older Intel graphics no longer crashes on the title screen after the intro (#60).
- Quitting a course you opened from the map returns you on that course's node, with the world map still showing the world entrance.
- Opening a course from the map shows that course name on the loading card, and quitting frames the opened course on the world map.
- After an intro skip, quitting puts the map player on the course you opened instead of only the save start.

## [0.8.3] - 2026-11-01

### Fixed

- Opening the settings menu on the Controls tab no longer crashes when the controller diagram is shorter than its layout needs.
- The settings menu scrolls on desktop when tab content does not fit (it no longer hides the scrollbar).

## [0.8.2] - 2026-11-01

### Changed

- Once a game is ready, the Android app icon starts the game.
  The installer opens again only when you open a new version of the app.
  Long-press the icon and choose **Game setup** to open the installer.
- On Android, **Settings > Android > Quit to the installer** leaves the game and opens the installer.
- On Android, **Rebuild the game** is under **Play**.
  It runs setup again for this version of the app.

### Fixed

- Windows on older Intel graphics no longer crashes after the intro when the title screen loads.
- Android setup finishes translating the game instead of stopping.
- Setup finishes translating a USA or Europe base disc.
- On Android, **Quit to the installer** leaves the installer open.
  Closing the game no longer closes that screen.
- On Android, the Controls tab no longer draws overlapping binding chips and leader lines.
  Touch option rows wrap cleanly.
- On Android, Controls uses one page scroll.
- On Android, the controller drawing is shown again.
  It grows until the binding columns fit.
- On Android, Controls **List view** stays off unless you turn it on.
- On Android, a touch on a settings tab opens that tab.
  Only the open tab is colored.
- On Android, settings text shows arrow characters.
- On Android, drag on the settings page to scroll.
- On Android, **Share log** includes the setup log.
  You can send a failed setup before the game has run.

## [0.8.1] - 2026-10-31

### Added

- Mods work on the USA and Europe base disc (title version 0), not only on the 1.3.0 update or combo packs.
- iOS and iPadOS build: the Metal renderer in a UIKit app with on-screen controls, game controllers, and hardware keyboards.
  Picture-in-picture puts the GamePad picture over the TV picture, where it takes touches.
- Press `T` in the game window to toggle between 60 fps and 120 fps frame interpolation (Vulkan SDL and macOS Metal).
- Metal decodes BC1–5 textures on upload when the GPU cannot sample them.

### Changed

- The performance overlay uses a clearer layout with labeled rows for output FPS, logic rate, CPU and GPU timing, and presentation settings.
  Debug overlay sections are independent (output, graph, presentation, waits, and more).
  It no longer repeats the GPU name, driver, and Vulkan version in the corner (those stay in Copy performance report).
- Settings uses a compact header: tabs sit on the same row as the close button, without the controller help line under the title.
- Graphics card choice for the next start is at the bottom of the Graphics tab instead of Debug.
- In-between frames blend every player's head and course model animation with the camera.
  Mario's head, Luigi, and both Toads move with the rest of the body instead of staying on the 60 Hz step.
  Moving with the camera no longer leaves models half a step behind the view.
- Setup and a full recompile pick up hook changes again, so fixes that rely on new hooks ship after you rebuild.
- A full recompile no longer stops on save-debug hooks after hook files change.

### Fixed

- Boost Rush no longer crashes when a Mii is drawn before its shader exists, and Boost Rush on a USA or Europe base disc no longer crashes while the course loads.
- Android setup finishes translating when the phone's Python has no multiprocessing module.
  It uses one process instead of stopping.
- Course tiles stay visible on Metal when internal resolution is above 1x.
- World-map shadows no longer flicker at 120 fps.
  The picture is taken on the in-between present, after the light maps are ready.
- 120 fps no longer steps the camera backward on the in-between frame.
  Changing the frame rate drops saved poses instead of blending across the gap.
- iOS: the on-screen stick works while the GamePad picture fills the screen, as on the world map.
- The performance overlay frame graph uses green for good frame times and fills under the line correctly when a spike appears.
- The Settings close button sits higher in the header row.

## [0.8.0] - 2026-10-30

### Added

- Android setup app for phones and emulators.
  You add your own game; the download does not include game code.
  Touch controls, full screen, and save import and export are included.
- Frame rate choices: unlocked, a custom rate from 60 to 1000, a 30 fps preset, and 360p and 540p internal resolution.
- Start and Select together, or R3, open Settings, as well as `` ` `` or F12.
- Windows on ARM64 builds.

### Changed

- The GamePad screen starts off.
- High frame rates keep normal game speed.
- Android Settings is larger and easier to use with touch or a controller.
- Setup and a full recompile use every CPU core, so they finish sooner.

### Fixed

- High frame rates no longer stall on black loading screens or make Mario jitter, and they hold the rate you pick.
  A logic step that runs a little long no longer drops the picture rate back to 60.
- On Android, the Controls diagram no longer overlaps the options.
- 30 fps no longer crashes on some screen changes, and switching back to 60 fps stays at 60.
- Settings text fields accept keyboard input while the overlay is open.
- You can pick which graphics card Vulkan uses.
  On Metal, used ? blocks stay visible.
  The window title no longer shows garbled punctuation.

## [0.7.2] - 2026-10-27

### Fixed

- On 21:9, enemies, blocks, bushes, and other course scenery no longer pop in at the old 16:9 edge.
  The title parade stays centered.

## [0.7.1] - 2026-10-27

### Changed

- Aspect ratio is under Settings → Display and is marked experimental.
- Ultrawide layouts keep edge HUD on the screen with the same side margin as 16:9.
  Centered menus and title UI stay in a 16:9 frame while the world view expands.

### Fixed

- The aspect ratio chosen in Settings is restored on the next launch.
  A set `NSMBU_ASPECT` value still overrides the saved choice.
- Setup lets you choose **Copy saves and settings from another NSMBU folder** when no earlier install is detected.
- Install and setup work when the install path contains square brackets.
- On 21:9, world-map Menu, Map View, and Items labels stay on their buttons instead of clipping at the screen edge.
- On 21:9, title characters stay centered under the logo.
- On 21:9, fades fill the wide picture.
- On 21:9, file-select full-width art fills the frame; buttons and cards stay 16:9.
- On 21:9, title-screen scenery at the edges no longer pops in late.
- On 21:9, the title screen no longer shows a one-pixel bright column on the far right.
- On 21:9, the world map no longer shows dark bars just outside the old 16:9 frame.
- Ultrawide no longer stretches the GamePad picture; only the TV view grows.

## [0.7.0] - 2026-10-26

### Added

- Settings → Saves shows a short preview of the real game save (files, world, lives, play time) and opens that saves folder from the top of the tab.
- The performance overlay shows average fps and logic steps/s, plus GPU and CPU timing.
  Reset clears those averages; Copy performance report includes them.

### Changed

- Wider and taller windows show more of the scene instead of stretching a 16:9 picture.
  The HUD stays in its original frame.
- Settings language and content-mod Restart relaunches the app, the same way as switching Metal and Vulkan.
- Setup precompiles shaders as part of install, repair, and update after the game is built.
  Menu and Ready to play keep a Recompile shaders button to run that pass again.
- Settings → Language lists only the text languages on the installed disc.
  A USA dump shows English, French, and Spanish; a European dump adds the other European languages.
- Settings tabs: Controls is first; Saves sits between Audio and Mods; Debug is capitalized.
- The window title no longer shows a live frame rate.
  Use the performance overlay for fps.
- The performance overlay no longer shows the renderer, scale, and frame-mode footer under the graph.

### Fixed

- World-map shadows no longer flicker at 120/144 fps frame interpolation.
- 144 and 165 fps keep the rate you select when a frame runs early or late.
  Late frames no longer restart the schedule and settle well below the selection.
  Early world-map frames show on the next time slot instead of being dropped.
- High frame rates keep normal game speed (60 steps a second).
  Dropping every in-between frame no longer leaves the game running about twice as fast.
- The Settings restart confirmation stays centered on screen.
- The performance overlay shows the frame rate once, above the frame-time graph.

## [0.6.3] - 2026-10-25

### Fixed

- Entering another course from the world map at a high frame rate no longer crashes.
- A Quick Save is still there after you quit and start the game again.
  The file shows that course progress, and opening the file keeps it.
- Save states can be taken on the world map and inside a course.

### Changed

- A portable save state that does not match your game save is refused instead of loading.
  Use a state file from the same save slot on this machine.

### Removed

- The published game no longer accepts the live control link that `nsmbu` uses to press buttons and read status while you play.
  Builds you compile yourself still support it.

## [0.6.2] - 2026-10-24

### Fixed

- The screen no longer freezes while the music keeps playing if a frame's pictures are different sizes.

## [0.6.1] - 2026-10-24

### Removed

- Opening a course directly no longer rewrites the loading card's world name or green level number.

### Fixed

- The world map accepts input after the opening cinematic.
- The world map shows the course number after the opening cinematic.
- Loading another course while you are already playing one no longer crashes.
- Quitting to the world map from a course you opened no longer crashes.

## [0.6.0] - 2026-10-24

### Added

- The Europe base disc runs without the 1.3.0 update.
  Mods still need that update.
- Up to four controllers work as separate players, with per-player bindings and an option to keep one layout for every player.
- Setup can precompile shaders before you play, with a progress bar.
  You can skip it, and shaders still compile during play which may cause stutters.

### Changed

- Higher frame rates keep normal game speed and draw in-between frames, so characters move between the game's 60 steps.
  144 fps is available, and these options are experimental.
- The renderer uses less CPU each frame, so busy scenes and high frame rate settings hold their speed better.
- Save states are small again.
  Turn on Full save states in the Saves tab for an exact copy of the running game.
  A full state already in a slot still loads when it is the newest file there.
- The settings overlay is wider, and its title bar matches the panel with no separator line so it no longer looks like a movable window.

### Removed

- The frame rate is removed from the window title.

### Fixed

- Quitting to the world map from a course you started in puts Mario on that course's node.
- Frames stay evenly spaced while the game is waiting for the display.
- The Keys screen takes the disc key and the Wii U common key typed or pasted as 32 hex digits.
  A key file saved by Notepad or a Cemu `keys.txt` works too.

## [0.5.0] - 2026-10-19

### Added

- Europe NSMBU 1.3.0 works.
- The USA and Europe NSMBU + NSLU packs work.
- The USA base disc runs without the 1.3.0 update.
  Mods still need that update.
- Crash and setup error dialogs stay compact and offer Report crash / Report issue.
- Cemu content mods are supported drop them into the mods folder and enable them in F12 menu then reboot.

### Changed

- Report crash and Report issue leave Logs empty for you to attach, fill Platform from this machine, and put the error dialog text in From the app.
- You can install from the base disc alone.
  The 1.3.0 update folder is optional.
- Setup refuses update-only dumps with a clear message.
- The Keys screen accepts a pasted disc key.
- Save states use `.nsstate` names and a new full-state format.
  Older full states no longer load.
- Mod settings live in one `mods.json`.
- Mods can use radio options.
- Number options in the Mods tab honour their step.
- Installer progress layout is clearer.
- The Keys screen layout is clearer.
- Save import looks for the real NSMBU save files.
- Bug-report copy names the real NSMBU save files.

### Fixed

- Large courses run smoother.
- World-map paths stay above the hill.
- Report crash closes the error dialog after opening GitHub and the logs folder.
- Closing the error viewer no longer pauses or slows the map.

## [0.4.2] - 2026-10-14

### Changed

- Install progress gives space to the steps.
  Details stays readable.
- Translating the game code shows live progress.

### Fixed

- The setup window follows the system theme.
- Setup buttons and long labels no longer clip.

## [0.4.1] - 2026-10-14

### Fixed

- The first-run game build no longer fails while translating the game code.

## [0.4.0] - 2026-10-14

### Added

- Drop-in Cemu content packs work without a player `manifest.json`.
- Keep running in the background when the window is not focused.

### Changed

- Mod packages live under **Mods → Open mods folder**.
  The Mods tab opens that folder and rescans while every package is disabled.
- The TV window size is remembered across launches.
- Guest texture decode is faster.

### Removed

- The old `ModManager/` tree is removed with no migration.
- Bloom and ambient-occlusion controls are removed from Graphics.

## [0.3.0] - 2026-10-13

### Added

- Luau mods with optional game content and hot reload.
- Mods can list and spawn live level actors, and use high-level level and player helpers.
- Settings Audio tab: mute, volume, and TV / GamePad / Auto output.
- Performance overlay lag breakdown for GPU, renderer CPU, vsync, waits, and idle.

### Changed

- The settings overlay opens with `` ` `` or F12.
- F1–F5 load save-state slots.
- The Controls stick dead zone applies to gamepad input.
- Faster texture decode.
- Faster save-state load and restore.
- The port is USA 1.3.0 only.

### Fixed

- Boot and draw-queue crashes are fixed.
- The overworld path seam is fixed.
- Save states load reliably after a rebuild.

## [0.2.0] - 2026-10-10

### Added

- World 1-1 through 1-3 are playable.
  Performance is low and frame rate often stays below 60 fps.

### Changed

- Default keyboard maps run to Y and spin jump to ZR.
- Controls UI sizing is more consistent.

### Fixed

- World 1-1 no longer crashes.
- Background flicker is fixed.
- Starting at 2× resolution no longer corrupts textures.
- Save states load correctly.
- Audio playback is more reliable.

## [0.1] - 2026-10-09

### Added

- The download is the runtime and installer only.
  The first start builds the game from your dump.
- The frame menu offers 60–240 fps.
  Game logic stays at 60 steps a second.

### Changed

- The TV and GamePad present together on one vsync.

[Unreleased]: https://github.com/nsmbu-recomp/nsmbu-recomp/compare/v0.13.3...HEAD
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
