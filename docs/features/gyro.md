# Gyro aiming

On the Wii U, games can read the GamePad gyro for aiming and similar motion input.
This port maps that motion to a virtual GamePad when the game asks for it.
The port has no GamePad, so it turns a virtual GamePad from a source you pick in Settings.

Open Settings and go to Controls, then scroll to Gyro.

- **Off** (default).
  The GamePad lies still.
- **Controller gyro.**
  The gyro and accelerometer of a DualSense, DualShock 4, Switch Pro, Joy-Con, Steam Deck, Steam Controller, and other controllers SDL3 reads.
  The macOS app uses GameController.framework for DualSense, DualShock 4, Switch Pro, and Joy-Con.
- **Cemuhook (DSU).**
  A Cemuhook motion server over UDP, such as DS4Windows, BetterJoy, SteamDeckGyroDSU, or a phone app.
  The usual address is 127.0.0.1, port 26760, slot 1.
- **Mouse.**
  Mouse movement turns the GamePad while the game aims.
  This is for Steam Input's gyro-to-mouse output, and it also works with a plain mouse.

It works while the game uses the GamePad, a Pro Controller, or a Wii Remote (issue #71).
When the game is in Pro Controller mode, its own Options, then Gyroscope switch stays in the options menu and can be changed as usual.
Its help text still says it will have no effect when using the Wii U Pro Controller, which is the Wii U's behaviour.
In the port it does apply while a gyro source is on.

The same Gyro section sets:

- **Source**, as above.
  `NSMBU_GYRO=off|controller|cemuhook|mouse` overrides it for that start.
- **Turn left/right by**, for the controller and Cemuhook sources.
  These are the usual gyro aiming conventions, as in JoyShockMapper and Steam Input.
  - **Player space** (default).
    Turning the controller left or right about the real vertical, however you hold it (flat, tilted towards you, or upright).
    Rolling it does nothing.
  - **Yaw.**
    Turning it about its own vertical axis, as if it lay flat.
  - **Roll.**
    Tilting it to the side like a steering wheel.
  Tilting the controller's top up or down always looks up or down.
- **Sensitivity left/right** and **up/down** (0.05x to 5x, default 0.5x), each with Invert.
  1.0x turns the view as far as a real Wii U GamePad turned by the same angle would.
  The game turns its first-person view about 1.9 times the GamePad's left/right turn and 1.5 times its up/down tilt (measured in R3 look), so 0.5x lets the view follow the controller about one to one.
  Settings saved by v0.2.5 to v0.2.7 with the old default 1.0x start at the new default.
- **Mouse degrees per point.**
  How far one point of mouse movement turns the controller, before sensitivity applies.
- **Cemuhook** server, port, and controller slot (1 to 4).
  These fields appear when the source is Cemuhook.
- **Gyro Emulation.**
  Tilt up, down, left, and right use the same key and controller columns as the other controls.
  The arrow keys are the default keys, and the right stick is the default controller binding.
  The stick position sets the tilt, and the center is level.
  Holding one of them tilts the GamePad when the controller sends no gyro.
  Tilt platforms follow the same left and right angle.
  A controller that is sending motion keeps using that gyro.
  Clear the four tilt rows to use the right stick as a stick again.
- **Recalibrate** is a row in that group, with two keys and a controller button, plus **Recalibrate now**.
  If the view drifts while the controller rests, recalibrate and put it down for a second.
  The gyro's offset is learnt anew.
  The view itself never needs recentering: the game only follows the motion.
  The binding is saved as `gyro.recenterPad`, `gyro.recenterKey`, and `gyro.recenterKey2`.

Changes are saved with the other settings (`gyro.*` in `settings.ini`, or `display.plist` on the macOS app).
The game's own Options, then Gyro switch (on by default in the game) still decides whether the game uses the motion.
The game ignores that motion while the right stick is pushed outside a 0.1 dead zone.
A drifting stick does that too.
See Troubleshooting.
While a tilt binding is driving the GamePad, that stick or those arrow keys are not also sent as a stick.

Why off by default: the gyro moves the first-person camera with every hand movement, which surprises players who never asked for it, and a controller lying on a desk works fine either way.
The `[gyro]` log lines say when a connected controller has a gyro.

## How the game reads the GamePad

From the decompilation (`nsmbu_src`):

- The game imports `VPADRead` and no VPAD gyro setup function, so it runs with the library defaults.
- `ControllerMgr::calc` (02617AF4) copies the direction matrix of the newest `VPADStatus` sample (+0x6C, +0x78, +0x84: the GamePad's X, Y and Z axes) every frame (026173B0).
  The gyro rate (+0x38), angle (+0x44) and accelerometer (+0x1C) are not read.
- Its only reader is `dCamera_c::CalcSubjectAngle` (02506964), the first-person ("subject") camera.
  `R = Cᵀ·M` with `C` the matrix of the previous frame (`calibrate`, 026185BC, runs every frame and when first person starts).
  Yaw input is `(R[2][0] − R[1][0])·30` (rotation about the GamePad's Y or Z, so flat and upright holding both work, and rolling a flat GamePad turns too).
  Pitch input is `R[2][1]·30`.
  Both are used like a right-stick value.
  It runs only when the options byte `+5` (the in-game Gyro switch, default on) is set, the controller mode is not 0, and the right stick is within its 0.1 dead zone.
- The controller mode (ControllerMgr +0x1D0) is 0 when the game plays with a Pro Controller, 1 or 2 with the GamePad, and 3 with both.
  `02618604`, which hands the camera the calibrated orientation, returns the identity (no motion) in mode 0.
  A real Pro Controller has no gyro and the GamePad lies on the table.
  The matrix is still copied every frame in that mode.
- Every item aim goes through that camera.
  No item code reads the gyro itself.

So what matters is how the direction matrix turns from one frame to the next, in the GamePad's own
frame.

## How the port does it

`runtime/src/input/motion/`:

- `fusion.cpp` maps the SDL and Cemuhook axes into one frame.
  The signs follow the GamePad conventions Cemu recorded from real hardware.
  Cemu is MPL-2.0, as this port.
  Gyro bias is estimated while the controller rests, so it does not drift slowly.
  There is a noise floor and a gravity direction from the accelerometer, carried along by the gyro.
  The aim is how far the player turned left/right and up/down under the chosen axis mode.
  Player space is the turn about gravity with JoyShockMapper's relax factor, so a tilted hold still turns easily.
  The aim, after sensitivity and invert, turns one virtual GamePad about its own axes (yaw about its Y axis, pitch about its X axis).
  The game reads exactly that turn whatever pose the virtual GamePad is in, so the view follows the same way however the controller is held.
  Nothing jumps when a controller connects or disconnects or the source changes, and no pose can make a turn read as something else.
  Versions 0.2.5 to 0.2.7 mirrored the controller's whole pose instead.
  The game then also turned on rolling, and slowly found the controller's tilt.
  See issue #45.
- `dsu.cpp` is a small Cemuhook client.
  One background thread, a 100 ms receive timeout, and a data request per second, because servers drop quiet clients.
  Packets are CRC-checked.
  The client never blocks the game.
- `motion.cpp` holds the sources, the settings, the recalibrate binding, and what `VPADRead` gets.
  With several controllers, the one that moves drives the GamePad.
  Another takes over when it turns while the active one rests.
  Sensor timestamps that do not advance (a driver without them, or a clock that stalls) fall back to the arrival times, so the motion never stops because of them.
  The mouse source only takes movement while the game aims.
  `motion::set_aiming` records that state.
  The pointer is captured then (`platform/mouse_sdl.cpp`, `mods/mouse.mm`).
- `runtime/src/hle/system_stubs.cpp` fills GamePad motion in `VPADRead` from `motion::vpad`.
  The game then uses the same camera code, the in-game Gyro switch, its stick dead zone, and its per-frame calibration.
  In Pro Controller mode that path still reads the virtual GamePad while a gyro source is on.
- `runtime/src/hooks/game_hooks.cpp` (`hook_0250ECAC`): tilt bindings write the platform angle that `InputMgr::Controller::getTilt` returns.
  When those bindings are off, the hook leaves the guest angle unchanged.
- Hosts are `platform/input_sdl.cpp` (SDL3 sensors, on only for the controller source; a watchdog turns a controller's sensors off and on again when they stay silent for 2 s while the game window has the focus), `gfx/metal/input.mm` (GameController.framework, macOS 11+; sensors that the system switched off are switched on again), `platform/mouse_sdl.cpp`, and `mods/mouse.mm` (mouse).

## Troubleshooting

- **The gyro stops working after a while.**
  The log (`[gyro]` lines) says what happened.
  "no motion from controller N for 1 s" and "motion from ... again" mean the samples stopped and came back.
  The window losing focus does this too, because SDL pauses controller events then.
  "turning its sensors off and on again" is the watchdog.
  "motion from controller N" means another controller took over.
  "the right stick has rested at x, y for 2 s while aiming" means the game ignores the gyro while the right stick is outside its 0.1 dead zone.
  A drifting stick does this.
  Raise the stick dead zone on the Controls tab.
  The `[gyro]` log shows the same.
- **More detail.**
  `NSMBU_GYRO_LOG=1` logs, twice a second and for every source, the raw gyro and accelerometer samples, the sample rate, the bias, the gravity direction, and the aim, plus what the virtual GamePad gets.
  On the macOS app it also logs the raw GameController values.

Debug: `NSMBU_TEST_GYRO=from-to:yaw:pitch,...` turns the virtual GamePad by yaw and pitch degrees per second during game-time seconds.
It works with any source, including off, and it skips sensitivity.
It uses game time, so it does not depend on how fast the machine runs.

## Testing with real hardware (wanted)

The axis modes are tested with simulated controllers (SDL and Cemuhook conventions, flat, tilted, and upright holds) and the game's reading with scripted game runs.
They are not yet tested with physical controllers.
Please report, with the log, if something is off:

1. **DualSense, DualShock 4, or Switch Pro** with Controller gyro.
   Enter first person (R3).
   In Player space, turning the controller right turns the view right and tilting its top up looks up, however you hold it.
   Rolling does nothing.
   Yaw and Roll behave as described above.
   With the controller on a desk the view must stay still after a second (bias calibration).
2. Same on the macOS app (GameController.framework, a different axis mapping).
   `NSMBU_GYRO_LOG=1` logs the raw values.
3. Steam Deck (SDL) and Joy-Con pairs.
4. Cemuhook: DS4Windows or BetterJoy with the server on, source Cemuhook.
   The `[gyro]` log says "Receiving motion."
   Stop the server.
   The game must keep running smoothly.
   Android needs network permission for this, which the app does not ask for yet.
5. Steam Input gyro to mouse, source Mouse.
   In first person the pointer is captured and the controller's gyro turns the view.
   After leaving first person the pointer is free again.
6. **1-5 Players** on the boot cards: the same, with the game's Pro Controller or Wii Remote controls.
7. Long sessions: the gyro keeps working.
   If it does not, the `[gyro]` log lines say why.
