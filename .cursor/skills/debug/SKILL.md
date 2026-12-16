---
name: debug
description: "Pick the smallest loop that can fail a change, then read its log and screenshots. Use when deciding how to check a change, for a live game picture, for a scenario compare, or when debugging a port bug. A live script names levels, scenes, power-ups, and menus from docs/game/."
---

# Debug

Pick the smallest loop that can fail the change.
The four loops are the inventory in `.cursor/skills/debug/agent-debug.md`.
Walk that list from the top and stop at the first loop that can fail this change.

1. Name the failure this change can show.
   Done when you can point at the bad result.

2. Read `.cursor/skills/debug/agent-debug.md` and choose the first loop that can show that failure.
   Done when one loop is named.

3. Run that loop as the inventory describes.
   A command that starts the game follows Stop in the scripting skill before it starts.
   Read the log the script prints.
   Read each screenshot the script writes.
   When the script writes no screenshot, the log is the result.
   Done when that log or picture shows the change, or shows the failure.
   If it cannot fail this change, go back to step 2.
   Take the next loop.

4. If a live game is open, close that session from the repo root.

   ```bash
   python tools/scripting/close.py -s NAME
   ```

   Done when that game is closed.
