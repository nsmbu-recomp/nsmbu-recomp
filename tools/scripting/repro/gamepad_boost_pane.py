"""Boost Mode course pane on Meteor Moat.

    nsmbu-agent py -s reproboost repro/gamepad_boost_pane.py

Boots GamePad only, picks 1-5 Players so the GamePad is Boost Mode,
opens Meteor Moat (8-1), and leaves to that node. A on that node must
open the course pane on the TV. The GamePad can show the Boost Mode
prompt. The script exits 1 when A opens Map View or Items, or when
the TV pane stays missing.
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
    looks_like_tv_prompt,
    pad_lines,
    pane_up,
    shot,
    tmpdir,
    wait_hud,
    wait_map,
)

OUT = tmpdir.path("repro-boost-pane")


def describe(tag, im, screen):
    st = nsmbu.status()
    print(
        f"{tag} {screen} hud={int(hud_up(im))} pane={int(pane_up(im))} "
        f"mapview={int(looks_like_map_view(im))} items={int(looks_like_items(im))} "
        f"course={int(looks_like_course(im))} prompt={int(looks_like_tv_prompt(im))} "
        f"node={st.node_name} pack={st.pack} scene={st.scene}",
        flush=True,
    )


def leave_map_view(im):
    if not looks_like_map_view(im):
        return im
    nsmbu.press("B", frames=12)
    nsmbu.wait_frames(48)
    _path, im = shot(OUT, "map-view-left-b.png", False)
    return im


def catch_after_a():
    last = None
    for press in range(2):
        nsmbu.press("A", frames=8)
        for i in range(16):
            nsmbu.wait_frames(9)
            tag = f"after-a-{press}-{i:02d}"
            path, im = shot(OUT, f"{tag}-tv.png", False)
            describe(tag, im, "tv")
            drc_path, drc = shot(OUT, f"{tag}.png", True)
            describe(tag, drc, "drc")
            last = (path, im, drc_path, drc)
            if pane_up(im) or looks_like_course(im):
                return last
            if looks_like_items(im) or (looks_like_map_view(im) and i >= 8):
                return last
    if last:
        return last
    raise SystemExit("no TV frame after A")


try:
    boot_gamepad(OUT, "boost")
    boot = wait_map()
    print(f"boot map node={boot.node_name}", flush=True)
    _path, boot_im = wait_hud(OUT, "boot-map", drc=False)
    describe("boot-map", boot_im, "tv")
    shot(OUT, "boot-map-tv.png", False)
    shot(OUT, "boot-map-drc.png", True)
    leave_map_view(boot_im)
    leave_to_moat(OUT)
    wait_map()
    _path, moat = wait_hud(OUT, "moat", drc=False)
    shot(OUT, "moat-drc.png", True)
    shot(OUT, "moat-tv.png", False)
    describe("moat", moat, "tv")
    print(last_role(), flush=True)
    moat = leave_map_view(moat)
    path, im, drc_path, drc = catch_after_a()
    print("pad log:", flush=True)
    for line in pad_lines(24):
        print(line, flush=True)
    if pane_up(im) or looks_like_course(im):
        print(f"course pane shot {path}", flush=True)
        print(f"GamePad shot {drc_path} prompt={int(looks_like_tv_prompt(drc))}", flush=True)
        print("Boost Mode TV course pane opened", flush=True)
    elif looks_like_map_view(im):
        print("BUG: A on Meteor Moat opened Map View instead of the TV course pane", flush=True)
        raise SystemExit("A on Meteor Moat opened Map View instead of the TV course pane")
    elif looks_like_items(im):
        print("BUG: A on Meteor Moat opened Items instead of the TV course pane", flush=True)
        raise SystemExit("A on Meteor Moat opened Items instead of the TV course pane")
    else:
        print("BUG: A on Meteor Moat did not open the TV course pane", flush=True)
        raise SystemExit("A on Meteor Moat did not open the TV course pane")
except BaseException:
    try:
        nsmbu.close()
    except Exception as exc:
        print(f"close failed: {exc}", flush=True)
    raise
else:
    nsmbu.close()
