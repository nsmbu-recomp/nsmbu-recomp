# Cheats

Open **Settings → Cheats**.

Cheats are off the first time you play.
Turn on **Enable cheats** to use the controls on this page.
While cheats are off, every cheat stops and the controls below are grayed out.

The switches on this page are saved with the other settings, so they come back on the next start.

## Lives and coins

- **Infinite lives** keeps Mario at 99 lives.
- The buttons next to it change the number on screen: **+1**, **+5**, **+10**, **-1**, **-5**, and **-10**.
- **Coins** has the same six buttons.
  They add to the coin count that you see and to the course total.
- Lives and coins work in a course and on the Story Mode world map.

## Course timer

- **Infinite time** stops the course timer at the value it holds when you turn the cheat on.
  Turn it off and the timer runs again from that value.
- **999** sets the timer to 999 seconds.
- **+100** and **-100** move the timer by 100 seconds.
- The timer buttons need an active course.

## Player cheats

- **Rapid fireballs** removes the cooldown between fireballs and the limit on how many can be on screen.
  It applies to fire Mario in a course.
- **Super Star** gives Mario invincibility, the star music, and the rainbow effect.
  The cheat keeps the star going until you turn it off or leave the course.
- **Invincible** stops damage, lava, crushing, and pit deaths.
  Mario keeps normal movement and collision.
  There is no star music and no rainbow.
- **Noclip** turns off gravity and collision.
  Left and right move Mario, and up and down float him, on the stick or the d-pad.
  Hits and pits do not kill him while it is on.
  There is no star music and no rainbow.
  That effect is **Super Star**.
  It works in a course.
  Turning the cheat off, or leaving the course, gives gravity, collision, and normal damage back.

## Spawn

**Yoshi by player 1** puts a rideable Yoshi beside player 1 in the course you are in.

The spawn needs a course, and it needs that course's Yoshi model in memory.
If the course does not draw a Yoshi, the spawn does nothing and the log says the resources are not loaded.
Try again later in the course, or in a course where a Yoshi appears.

## Power-up

Click one of the power-ups to give it to Mario in a course: **Small**, **Super**, **Fire**, **Mini**, **Propeller**, **Penguin**, **Ice**, **Squirrel**, or **P-Acorn**.

The button for the power-up that Mario currently has stays lit.
A click on another power-up changes Mario after the next frame of game logic.
The power-up click is not saved, so the next start does not repeat it.

## Files

The saved choices use these keys in `settings.ini`, in the configuration folder:

- `cheatsEnabled`
- `infiniteLives`
- `infiniteTime`
- `rapidFire`
- `superStar`
- `invincibility`
- `noclip`

Set a key to `0` or `1`.
The Cheats page and a hand edit of these keys have the same effect.
