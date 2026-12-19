"""1 Player GamePad map HUD and Meteor Moat course pane.

    nsmbu-agent py -s repro1p repro/gamepad_one_player.py

Boots GamePad only, picks 1 Player, opens Meteor Moat (8-1), and leaves
to that node. The GamePad map must show Menu, Map View, and Items.
A on that node must open the parchment course pane.
The script exits 1 when the HUD is missing, or when A skips the pane.
"""

import nsmbu
from _gamepad import (
    boot_gamepad,
    hud_up,
    last_role,
    leave_to_moat,
    looks_like_course,
    looks_like_items,
    looks_like_map_view,
    pad_lines,
    pane_up,
    shot,
    tmpdir,
    wait_hud,
    wait_map,
)

OUT = tmpdir.path("repro-one-player")


def describe(tag, im):
    st = nsmbu.status()
    print(
        f"{tag} hud={int(hud_up(im))} pane={int(pane_up(im))} "
        f"mapview={int(looks_like_map_view(im))} items={int(looks_like_items(im))} "
        f"course={int(looks_like_course(im))} node={st.node_name} "
        f"pack={st.pack} scene={st.scene}",
        flush=True,
    )


def catch_after_a():
    last = None
    for press in range(2):
        nsmbu.press("A", frames=8)
        for i in range(16):
            nsmbu.wait_frames(9)
            tag = f"after-a-{press}-{i:02d}"
            path, im = shot(OUT, f"{tag}.png", True)
            describe(tag, im)
            last = (path, im)
            if pane_up(im) or looks_like_course(im) or looks_like_items(im):
                shot(OUT, f"{tag}-tv.png", False)
                return path, im
            if looks_like_map_view(im) and i >= 8:
                shot(OUT, f"{tag}-tv.png", False)
                return path, im
    if last:
        shot(OUT, "after-a-last-tv.png", False)
        return last
    raise SystemExit("no GamePad frame after A")


try:
    boot_gamepad(OUT, "one")
    boot = wait_map()
    print(f"boot map node={boot.node_name}", flush=True)
    _path, boot_im = wait_hud(OUT, "boot-map")
    shot(OUT, "boot-map-drc.png", True)
    shot(OUT, "boot-map-tv.png", False)
    describe("boot-map", boot_im)
    leave_to_moat(OUT)
    wait_map()
    _path, moat = wait_hud(OUT, "moat")
    shot(OUT, "moat-drc.png", True)
    shot(OUT, "moat-tv.png", False)
    describe("moat", moat)
    print(last_role(), flush=True)
    bugs = []
    if not hud_up(boot_im):
        bugs.append("boot map GamePad HUD is missing")
        print("BUG: boot map GamePad HUD is missing", flush=True)
    if not hud_up(moat):
        bugs.append("Meteor Moat GamePad HUD is missing after leave")
        print("BUG: Meteor Moat GamePad HUD is missing after leave", flush=True)
    path, im = catch_after_a()
    print("pad log:", flush=True)
    for line in pad_lines(24):
        print(line, flush=True)
    if pane_up(im):
        print(f"course pane shot {path}", flush=True)
    elif looks_like_course(im) or (not hud_up(im) and not pane_up(im)):
        bugs.append("A on Meteor Moat skipped the GamePad course pane")
        print("BUG: A on Meteor Moat skipped the GamePad course pane", flush=True)
    elif looks_like_map_view(im):
        bugs.append("A on Meteor Moat opened Map View instead of the GamePad course pane")
        print("BUG: A on Meteor Moat opened Map View instead of the GamePad course pane", flush=True)
    elif looks_like_items(im):
        bugs.append("A on Meteor Moat opened Items instead of the GamePad course pane")
        print("BUG: A on Meteor Moat opened Items instead of the GamePad course pane", flush=True)
    else:
        bugs.append("A on Meteor Moat did not open the GamePad course pane")
        print("BUG: A on Meteor Moat did not open the GamePad course pane", flush=True)
    if bugs:
        raise SystemExit("; ".join(bugs))
    print("1 Player GamePad map HUD and course pane stayed up", flush=True)
except BaseException:
    try:
        nsmbu.close()
    except Exception as exc:
        print(f"close failed: {exc}", flush=True)
    raise
else:
    nsmbu.close()