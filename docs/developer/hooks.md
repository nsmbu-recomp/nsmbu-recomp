# Hooks

A hook is a runtime intercept of one USA v1.3.0 address.
The recompiler reads every `recomp/hooks/*.ini`.
A listed function entry becomes `hook_XXXXXXXX`, and the game body becomes `f_XXXXXXXX_orig`.
A listed instruction site becomes `site_XXXXXXXX`, and generated C calls that site immediately before the original instruction.
The hooks files list 79 intercepts: 49 function hooks and 30 instruction sites.
USA 1.3.0, Europe 1.3.0, and both combo packs skip the `0252D9C0` hook in `course.ini`, so each applies 78 of those intercepts.
A base disc also skips the site sections at `024B814C` and `025A4C5C`, so it lists 77 intercepts.
Translation then skips `0252F900` and the site at `02512088` on a base disc, because those canonical functions are missing there.
Addresses in this page are those canonical USA addresses.
A regional rebuild shifts them through [builds.md](builds.md) and keeps the `hook_` and `site_` names.
Function names and the naming rules are in [names.md](names.md).

The guest null page is the first 64 KiB of guest memory.
`runtime/src/core/core.cpp` leaves that page unreadable.
Apple, Linux, and Android map it `PROT_NONE`.
Windows marks it `PAGE_NOACCESS`.
A load or store there faults.
Crash-guard hooks redirect a null-page pointer to a zero stand-in, or they return before the game reads that pointer.
The port leaves that page unreadable and keeps those guards.

A body named `hook_` or `site_` runs only when its address is on a hooks list.
`just recomp` regenerates guest C after a hooks-list change.
`just build` then links the runtime.

## Hook files

Each `.ini` file holds one group of intercepts.

| File | Builds | Intercepts |
| --- | --- | --- |
| [recomp/hooks/cheats.ini](../../recomp/hooks/cheats.ini) | Every supported build | 3 |
| [recomp/hooks/course.ini](../../recomp/hooks/course.ini) | Every supported build; `0252D9C0` only on base discs, site `024B814C` off base discs | 11 |
| [recomp/hooks/crash_guards.ini](../../recomp/hooks/crash_guards.ini) | Every supported build | 18 |
| [recomp/hooks/host_replacements.ini](../../recomp/hooks/host_replacements.ini) | Every supported build | 1 |
| [recomp/hooks/input.ini](../../recomp/hooks/input.ini) | Every supported build | 4 |
| [recomp/hooks/interpolation.ini](../../recomp/hooks/interpolation.ini) | Every supported build | 12 |
| [recomp/hooks/map_actor_spawn.ini](../../recomp/hooks/map_actor_spawn.ini) | Every supported build | 4 |
| [recomp/hooks/performance.ini](../../recomp/hooks/performance.ini) | Every supported build | None yet |
| [recomp/hooks/quick_save.ini](../../recomp/hooks/quick_save.ini) | Every supported build | 8 |
| [recomp/hooks/widescreen.ini](../../recomp/hooks/widescreen.ini) | Every supported build | 11 |
| [recomp/hooks/world_map_settings.ini](../../recomp/hooks/world_map_settings.ini) | Every supported build; site `025A4C5C` off base discs | 7 |

`performance.ini` has no intercept yet.
The recompiler still reads that file.

Each file has one INI section per intercept.
A section name is an 8-digit address.
`site = true` marks the address as an instruction site inside a function.
Text after `#` is a comment.
A section may set optional keys:

```ini
[0252D9C0]
builds = USA_V0 EU_V0
same = true

[02631DD4]
site = true
word = 880A0044
```

`builds` lists the builds that read that hook.
`site = true` makes the hook an instruction site inside a function.
`same = true` keeps a whole-function replacement on a build whose body differs; it says that the replacement was checked against every body.
`word` keeps a site when the mapped instruction equals that word.
`02631DD4` with `site = true` pins `880A0044`: the site stays only when the mapped word is `lbz r0, 0x44(r10)`.

## Version-specific hooks

The recompiler names every hook by its USA 1.3.0 address.
A build map shifts that address for the other builds.
An unguarded hook patches the wrong instruction when the mapped function is missing or compiled differently.
A `builds` key keeps that hook off those builds.

USA 1.3.0, Europe 1.3.0, and both combo packs share these bodies.
Europe 1.3.0 was checked against its executable and the build maps.
The combo dumps on this machine have no `red-pro2.rpx`, so those executables were not disassembled.

| Hook | 1.3.0 and combo packs | Base discs |
| --- | --- | --- |
| Course HUD | `0252F900` | `0252D9C0` |
| Directed course return | `@024B814C` | No hook |
| Menu cursor | `@025A4C5C` | No hook |
| Pro controller hold | `@02512088` | Function is missing |

There is not always a matching 1.3.0 or combo hook for a base-disc hook, or the reverse.

The course HUD is the one real pair.
The 1.3.0 update moved that 400-byte body to `0252F900`.
The base discs still keep it at `0252D9C0`.
On 1.3.0, `0252D9C0` is a different 732-byte function, so its `builds = USA_V0 EU_V0` section in `course.ini` stays off those builds.

`AreaTask::setCourseOut` still exists on a base disc, at `0249F358`.
It stores the course-out flag at `AreaTask+0x749`.
USA 1.3.0 stores that flag at `+0x74D`.
The `024B814C` site section in `course.ini` skips the base discs because the function body differs.

The menu site runs inside `CourseSelectMenu::execute` before the menu animates.
The base-disc function at the mapped address is a different body, and the map has no instruction for `025A4C5C`.
The shared menu hooks still wrap the mapped base functions.
Those wraps are not restricted by a `builds` key.

`02512088` is an instruction site in `input.ini`.
`SysController::calcRemote_URCC_` does not exist on a base disc.
Translation skips that site because the mapped address sits inside a different function.

Most hooks stay in the shared files.
A whole-function hook on a changed body can stay, and `same = true` marks a wrap that was checked.
A site can name its instruction word and stay only when that word is still there.
The version-specific sections cover the cases where the 1.3.0 address is the wrong function on a base disc.

## Crash guards

These intercepts stop a fault while the guest null page stays unreadable.
Issue numbers name the reports those guards cover.

| Address | Kind | Body | Effect |
| --- | --- | --- | --- |
| `02ACD218` | function | `runtime/src/hooks/heap_wait.cpp` | On a nested grow, the frame allocator waits until the ring at `this+0x4A8` is set. The first wait logs `[heap] frame allocator waits for its buffer`. |
| `024D752C` | function | `runtime/src/hooks/null_model_queue.cpp` | Before the draw-queue walk, the hook drops items whose model pointer at `node+0x28` is null. `same` keeps the hook on builds whose body differs. The first drop logs `[gfx] drop draw item with null model`. |
| `0252F900` | function | `runtime/src/hooks/cs_probe.cpp` | The course HUD returns when `AreaTask` at `0x101D1598` is null during a course change. A base disc does not have this function, so translation skips the hook there. |
| `0252D9C0` | function | `runtime/src/hooks/cs_probe.cpp` | Base-disc course HUD. Same null-`AreaTask` skip as `0252F900`. |
| `025CF020` | function | `runtime/src/hooks/cs_probe.cpp` | Course HUD helper. When `AreaTask` is null, the hook returns 0 and skips the original. |
| `024E25F4` | function | `runtime/src/hooks/cs_probe.cpp` | Light-field copy. Arguments `r4` through `r10` in the null page become 0, so the copies treat them as absent. `CANNON_RAW` leaves the arguments unchanged. This guard covers the World 1 castle cannon (#82). |
| `024E29B8` | function | `runtime/src/hooks/cs_probe.cpp` | Light teardown on course exit. A null-page object returns before the original. `CANNON_RAW` leaves that path unchanged. |
| `@029B00D8` | site | `runtime/src/hooks/zoom_null.cpp` | `ZoomHio::getZoomHioData` loads `0x18(r12)`. A null-page `r12` becomes the zero stand-in at `kFixedStart+0xF000`. |
| `@029A9A48` | site | `runtime/src/hooks/zoom_null.cpp` | Zoom child lookup loads a flag at `1(r31)`. Pointer `0x11D` would fault at `0x11E` (#102). A null-page `r31` reads the zero flag. |
| `@029ACB5C` | site | `runtime/src/hooks/zoom_null.cpp` | Zoom-update caller loads the same flag at `arg+0x10` through `r22`. |
| `@029B03C4` | site | `runtime/src/hooks/zoom_null.cpp` | Zoom update loads that flag through `r31`. |
| `@029B03C8` | site | `runtime/src/hooks/zoom_null.cpp` | Zoom update then loads `ZoomHioData` through `r3`. A null-page pointer reads zoom type 0. |
| `@0267236C` | site | `runtime/src/hooks/layout_null.cpp` | `Multi2D::getPartsLayoutObj_` loads `0xAC(r3)` after a name lookup. A missing part returns through the function's own not-found path (#101). |
| `@02672514` | site | `runtime/src/hooks/layout_null.cpp` | `Multi2D::PaRootPaneRegister` loads `0xC(r3)`. A missing part stores null. |
| `@02672568` | site | `runtime/src/hooks/layout_null.cpp` | `PaTPaneRegister` reads a pane count. A missing part writes a zero count and clears the output slots. |
| `@026725DC` | site | `runtime/src/hooks/layout_null.cpp` | `PaBPaneRegister` uses the same missing-part skip. |
| `@02672650` | site | `runtime/src/hooks/layout_null.cpp` | `PaPPaneRegister` uses the same missing-part skip. |
| `@026726C4` | site | `runtime/src/hooks/layout_null.cpp` | `PaNPaneRegister` uses the same missing-part skip. |
| `@02631DD4` | site | `runtime/src/hooks/layout_null.cpp` | File select loads a flag at `0x44(r10)`. A missing menu part reads flag 0, and the following store writes that stand-in (#126). |
| `024EFE58` | function | `runtime/src/hooks/cs_probe.cpp` | `ModelFFL::drawOpa` skips the draw while the Mii central object or its shader program is null. |
| `024F009C` | function | `runtime/src/hooks/cs_probe.cpp` | `ModelFFL::drawXlu` uses the same Mii skip. |

`layout_guard`, `zoom_guard`, `cannon_guard`, and `mii_draw` are the host tests for those pointer checks.
The first missing-part skip logs `[layout] missing parts layout; skip pane register`.
The first missing file-select flag logs `[layout] missing menu part; skip its flag`.

## Widescreen

Player aspect choices are in [aspect-ratio.md](../features/aspect-ratio.md).
These intercepts keep the camera, the background, and the HUD on the chosen shape.

| Address | Kind | Body | Effect |
| --- | --- | --- | --- |
| `@022A79C4` | site | `runtime/src/hooks/distant_view.cpp` | Inside `DistantViewMgr::calcView_`, the site scales the flicker by `1 / res_scale` before the add into the projection. Scale 1 leaves the flicker unchanged. |
| `022A7760` | function | `runtime/src/hooks/aspect.cpp` | `DistantViewMgr::calcView_` keeps the distant-view projection on the chosen aspect. |
| `029A6170` | function | `runtime/src/hooks/bg_scroll_wide.cpp` | After `BgScrollMgr` rebuilds the screen edges, the hook widens the scalar X edges and the background X boxes with the camera. The title course widens the background boxes and leaves the screen boxes at 16:9. A picture no wider than 16:9 skips the widen. |
| `029B85C8` | function | `runtime/src/hooks/aspect_cover.cpp` | Layer draw. Fader layers 17 and 29 emit a cover so the fade fills the wide picture. |
| `02A06818` | function | `runtime/src/hooks/aspect.cpp` | `sead::OrthoProjection::setTBLR` widens or heightens a 16:9 screen rect. |
| `02A061AC` | function | `runtime/src/hooks/aspect.cpp` | `sead::PerspectiveProjection` ctor replaces a baked 16:9 aspect. |
| `02A062EC` | function | `runtime/src/hooks/aspect.cpp` | `sead::PerspectiveProjection::set` applies the same replacement on the per-frame setter. |
| `02ABC054` | function | `runtime/src/hooks/aspect.cpp` | `nw::lyt::Pane::CalculateMtx` shifts edge anchors once per pane. |
| `02ABCAE8` | function | `runtime/src/hooks/aspect.cpp` | `nw::lyt::Pane::Draw` reports the layout root's target and skips parked HUD. The first TV root is also where FXAA runs. |
| `@02ABCB34` | site | `runtime/src/hooks/aspect.cpp` | Before `DrawSelf`, the site tags edge HUD so the clip stays off the 16:9 box. Edge text panes also take a scaled projection for that draw. |
| `@02ABCB38` | site | `runtime/src/hooks/aspect.cpp` | Before the child walk, the site clears that edge-HUD tag and restores the text projection. |

`NSMBU_ASPECT_LOG` writes the root and child placement lines from `aspect.cpp`.

## Interpolation and the GamePad picture

Guest logic stays at 60 steps a second.
Pictures above that rate are extra draws between those steps.
[framerate.md](framerate.md) describes the blend and the present cap.

| Address | Kind | Body | Effect |
| --- | --- | --- | --- |
| `029C52CC` | function | `runtime/src/hooks/interp.cpp` | `ApplicationFramework::procCalc_` starts a frame. The hook restores the host GamePad flag, runs cheats around each logic step, and holds an in-between pass without another task-tree logic step. It also aligns the map camera after the logic pass. |
| `029C4FE4` | function | `runtime/src/hooks/interp.cpp` | `ApplicationFramework::procDraw_` draws the picture. A course hold with more than one queued frame draws no frame. A map frame after a hold also skips the map draw. During course play with blending on, the hook applies the blended camera and models, then restores the logic view box before the game draw. |
| `024FBF6C` | function | `runtime/src/hooks/interp.cpp` | `RenderObjRenderMgr::calcView` bakes the in-between camera projection for the draw. |
| `@0269110C` | site | `runtime/src/hooks/interp.cpp` | Course-tile path. The site remembers the projection before the shared vertex-uniform store. |
| `0268B70C` | function | `runtime/src/hooks/interp.cpp` | Bg grass and flower `TexQuad` draw. A course hold uses the in-between camera and the blended deco arrays. |
| `024F30DC` | function | `runtime/src/hooks/interp.cpp` | `ModelG3d::calcGPU` records the pose after the original. The record runs when interpolation is on and either pictures are unlocked or the picture rate is above 60 fps. |
| `028F4898` | function | `runtime/src/hooks/interp.cpp` | `PlayerBase::calcPlayerSpeedXY` scales gravity, acceleration, and the position step when **Frame rate delta time** is on, so collision sees the scaled pose. `same` keeps the hook on builds whose body differs. |
| `024DEF04` | function | `runtime/src/hooks/interp.cpp` | `FrameCtrl::play` advances the animation frame by the measured 60 Hz fraction when **Frame rate delta time** is on. |
| `024DF0B8` | function | `runtime/src/hooks/interp.cpp` | `FrameCtrl::checkFrame` tests animation events against that same fraction. |
| `029AEC60` | function | `runtime/src/hooks/interp.cpp` | `TrackingMgr::calc` keeps the camera frame counter and countdown on 60 Hz ticks when **Frame rate delta time** is on. |
| `02AB8920` | function | `runtime/src/hooks/interp.cpp` | `nw::lyt::Animator::UpdateFrame` advances the layout frame by the measured 60 Hz fraction when **Frame rate delta time** is on. |
| `029FD94C` | function | `runtime/src/hooks/interp.cpp` | `DualScreenMethodTreeMgr::drawBtm` draws the GamePad picture only while that screen is in use. A hidden GamePad screen skips the original. |

## Scenes, story leave, and map return

`--open` map return is in [intro-skip.md](../modding/intro-skip.md).
Story leave needs `024BD86C`, `024BE4FC`, and `024BFA50` together.
Map return needs `024B8324`, `024B814C`, `0226FBC4`, and `021E0288`.
A pause-menu quit from `--open` does not pass `@024B8324`.

| Address | Kind | Body | Effect |
| --- | --- | --- | --- |
| `02994164` | function | `runtime/src/hooks/cs_probe.cpp` | `Scene::setNextScene` notes the next factory, logs FileSelect and the save-continue scenes, and tells the mod API about the change. CourseTask clears the map-return flags. Menu navigation turns on outside CourseTask. |
| `024BD86C` | function | `runtime/src/hooks/cs_probe.cpp` | `CourseTask::prepare` skips while a story load is leaving the live course. Otherwise the hook brackets the original with interpolation course setup. `same` keeps the hook on builds whose body differs. |
| `024BE4FC` | function | `runtime/src/hooks/cs_probe.cpp` | Course enter after setup. The same story-leave skip. The original calls `InputMgr::setupCourseControllers_`. |
| `024BFA50` | function | `runtime/src/hooks/cs_probe.cpp` | Course enter follow-up. The same story-leave skip. The original reads `InputMgr`. |
| `@024B8324` | site | `runtime/src/hooks/cs_probe.cpp` | Course out. The site marks the course left and seeds the map pose once. |
| `@024B814C` | site | `runtime/src/hooks/cs_probe.cpp` | `AreaTask::setCourseOut`. On a directed open, the site marks the course left and seeds that map pose once. |
| `0226FBC4` | function | `runtime/src/hooks/cs_probe.cpp` | Map entry. The hook seeds the map pose before and after the original. `r3` is the tower actor, so the seed passes player 0. |
| `021E0288` | function | `runtime/src/hooks/cs_probe.cpp` | Map camera. The hook seeds the opened course rail into `MainGame+0x1B4` once when that rail lookup succeeds, then runs the original path select. |

## Quick save

File select can resume a quick record.
These intercepts keep that record when a map save snapshots the story slot.

| Address | Kind | Body | Effect |
| --- | --- | --- | --- |
| `029D8304` | function | `runtime/src/hooks/save_probe.cpp` | `startWriteGame`. When a map save asked to fill the quick record, the hook copies the story record into the quick slot, then runs the original. |
| `029D8478` | function | `runtime/src/hooks/save_probe.cpp` | Clear of the opened file's quick record. The hook first copies that quick progress into the story record. |
| `029D8C10` | function | `runtime/src/hooks/save_probe.cpp` | `SaveMgr::startSaveGame`. The hook remembers the main record and the quick record before the live snapshot. |
| `@029D8C48` | site | `runtime/src/hooks/save_probe.cpp` | After that snapshot. A save while `CourseSelectTask` is live and the course is not in play arms the quick-record fill. If the snapshot left the same progress and the quick record differs, the site keeps the quick record in main. |
| `@029D71A4` | site | `runtime/src/hooks/save_probe.cpp` | File-select course flags. A quick-path caller with a live quick record reads that record. |
| `@02631BE4` | site | `runtime/src/hooks/save_probe.cpp` | File-select completion byte in slot builder `0x02631B50`. A live quick record shifts the completion read onto that record. |
| `@0263ADD8` | site | `runtime/src/hooks/save_probe.cpp` | Same completion shift in slot builder `0x0263AD40`. |
| `@02641A4C` | site | `runtime/src/hooks/save_probe.cpp` | Same completion shift in slot builder `0x02641974`. |

A kept quick record logs `[save] startSaveGame kept quick file`.
Opening a file that commits the quick record logs `[save] open file`.

## World-map Settings

The world-map start menu gains a native Settings button.
`runtime/src/hooks/map_menu_settings.cpp` owns the layout, the hit box, and the open request.

| Address | Kind | Body | Effect |
| --- | --- | --- | --- |
| `@026730C4` | site | `runtime/src/hooks/map_menu_settings.cpp` | Layout build. The site adds the Settings button to the world-map start menu. |
| `@02AB7040` | site | `runtime/src/hooks/map_menu_settings.cpp` | Anim parse. The Settings button gets the same open and close curves as the other buttons. |
| `@02682674` | site | `runtime/src/hooks/map_menu_settings.cpp` | Cursor hit refresh. The site keeps Settings in the right column. |
| `@025A4C5C` | site | `runtime/src/hooks/map_menu_settings.cpp` | `CourseSelectMenu::execute`. The site places the cursor before the menu animates. Base discs skip this file. |
| `025A4218` | function | `runtime/src/hooks/map_menu_settings.cpp` | `CourseSelectMenu` destructor. The hook drops the settings button, then runs the original. |
| `025A42CC` | function | `runtime/src/hooks/map_menu_settings.cpp` | `CourseSelectMenu::create`. After the original, the hook binds Settings and moves Quick Save and Main Menu into the left and middle columns. |
| `025A4B98` | function | `runtime/src/hooks/map_menu_settings.cpp` | `CourseSelectMenu::execute`. The hook keeps that grid, handles the pad, and opens Settings from the new button. |

## Input

Gyro aiming itself is filled in `VPADRead` from `motion::vpad`.
That path is in [gyro.md](../features/gyro.md).
These intercepts cover tilt bindings and host controller quirks.

| Address | Kind | Body | Effect |
| --- | --- | --- | --- |
| `0250ECAC` | function | `runtime/src/hooks/game_hooks.cpp` | `InputMgr::Controller::getTilt`. Stick tilt or a tilt binding writes the platform angle at `+0x130`, then the hook runs the original. The mouse and Cemuhook sources leave the angle alone. The center is level. |
| `@02512088` | site | `runtime/src/hooks/game_hooks.cpp` | `SysController::calcRemote_URCC_`. The site adds the L, ZL, and ZR results that the Pro style table leaves clear, and it maps analog directions onto the hold. A base disc does not have this canonical function, so translation skips the site there. |
| `@029F3B24` | site | `runtime/src/hooks/game_hooks.cpp` | `ControllerWrapper` reads the style-table hold. In a menu, Back drops the shared Jump bit so east does not accept. |
| `@02512DB0` | site | `runtime/src/hooks/game_hooks.cpp` | SysController shake check. A Spin button sets the shake bit on the hold at `+0x10C`. The channel id is at `+0x168`. |

## Cheats and scripting

| Address | Kind | Body | Effect |
| --- | --- | --- | --- |
| `02930858` | function | `runtime/src/hooks/cheats.cpp` | `PlayerObject::setDamage2`. Invincible and Noclip return 0 before a hit, lava, or crush. `same` keeps the hook on base discs, whose body differs. Return 0 is still no damage. |
| `029376B8` | function | `runtime/src/hooks/cheats.cpp` | `PlayerObject::setFallDownDemo`. Invincible and Noclip skip the pit below the screen. That pit does not call `setDamage2`. |
| `02900B68` | function | `runtime/src/hooks/cheats.cpp` | `PlayerBase::isBossDemoLand`. Scripting can force true so FinalKoopa BattleEd phase 2 advances without a grounded Mario. Noclip fails that gate on the original. |

## MapObj spawn order

Area enter and the per-frame MapActor walk create actors in MapActor index order.
A ground enemy can then snap to tiles before a later platform exists.
These hooks hold non-MapObj spawns until the MapObj actors from the same walk exist.

| Address | Kind | Body | Effect |
| --- | --- | --- | --- |
| `02004C84` | function | `runtime/src/hooks/map_actor_spawn.cpp` | `ActorCreateMgr::spawnFromMapActorData_`. Inside a deferred walk, a spawn whose create-info flag is not MapObj is queued and returns 0. |
| `0200684C` | function | `runtime/src/hooks/map_actor_spawn.cpp` | `ActorCreateMgr::createForAreaEnter_`. The hook runs the original inside the defer, then flushes the held spawns. |
| `02006F18` | function | `runtime/src/hooks/map_actor_spawn.cpp` | `ActorCreateMgr::createForAreaEnterB_`. Same MapObj-first spawn as area-enter path A. |
| `02007A5C` | function | `runtime/src/hooks/map_actor_spawn.cpp` | `ActorCreateMgr::update_`. Newly visible MapObj actors spawn before the other MapActors. |

## Host replacements

These function hooks replace a guest call that this port does not run.

| Address | Kind | Body | Effect |
| --- | --- | --- | --- |
| `029CBBB4` | function | `runtime/src/hooks/cs_probe.cpp` | Error viewer. This port does not draw that viewer, so the hook returns and the call does not pause the game. `same` keeps the replacement on builds whose body differs. |

## Lookup

The address is in a hooks file, and the body is the file named in the tables above.
From `recomp/`, `python3 test_coverage.py` checks that each USA 1.3.0 intercept maps to itself.
`python3 test_builds.py` checks which hooks files each supported build reads.
A new function hook also needs `f_XXXXXXXX_orig` in the runtime, and a hooks-list change needs `just recomp`.
