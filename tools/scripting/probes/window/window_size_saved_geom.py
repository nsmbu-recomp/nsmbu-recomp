"""See whether a saved 1880x1080 window keeps that size at startup.

    nsmbu-agent py -s winsize probes/window/window_size_saved_geom.py
"""
import os
import subprocess
import threading
import time

import nsmbu


EVAL = (
    'var a=global.get_window_actors(); var s="none"; '
    'for (var i=0;i<a.length;i++){ var w=a[i].meta_window; var t=w.get_title(); '
    'if (t && t.indexOf("winsize")>=0) { var r=w.get_frame_rect(); var b=w.get_buffer_rect(); '
    's = "m" + w.get_monitor() + " frame " + r.x + "," + r.y + " " + r.width + "x" + r.height + '
    '" buf " + b.x + "," + b.y + " " + b.width + "x" + b.height; } } s'
)


def geom():
    return subprocess.check_output(
        [
            "gdbus",
            "call",
            "--session",
            "--dest",
            "org.Cinnamon",
            "--object-path",
            "/org/Cinnamon",
            "--method",
            "org.Cinnamon.Eval",
            EVAL,
        ],
        text=True,
    ).strip()


def main():
    try:
        nsmbu.close()
    except nsmbu.GameError:
        pass
    nsmbu.boot_settings(
        resScale="2",
        windowWidth="1880",
        windowHeight="1080",
        drcMode="off",
        audioMute="1",
        tvFullScreen="0",
    )
    error = []

    def start():
        try:
            nsmbu.open()
        except Exception as exc:
            error.append(exc)

    thread = threading.Thread(target=start)
    thread.start()
    seen = []
    deadline = time.monotonic() + 25
    while time.monotonic() < deadline and (thread.is_alive() or not seen or "0x0" in seen[-1] or seen[-1].endswith("none\"')")):
        sample = geom()
        if not seen or seen[-1] != sample:
            print(sample, flush=True)
            seen.append(sample)
        if not thread.is_alive() and seen and "1280x" not in seen[-1] and "0x0" not in seen[-1] and "none" not in seen[-1]:
            break
        time.sleep(0.1)
    thread.join(timeout=90)
    if error:
        raise error[0]
    nsmbu.wait_frames(120)
    print("settled", geom(), flush=True)
    settings = os.path.join(nsmbu.ROOT, "nsmbu", "sessions", nsmbu.name(), "settings.ini")
    print(open(settings, encoding="utf-8").read(), flush=True)
    log = os.path.join(nsmbu.ROOT, "nsmbu", "sessions", nsmbu.name(), "logs", "nsmbu.log")
    with open(log, encoding="utf-8", errors="replace") as handle:
        for line in handle:
            if "[display] TV" in line or "TV swapchain" in line or "window" in line and "[settings]" in line:
                print(line.rstrip(), flush=True)
    nsmbu.close()


if __name__ == "__main__":
    main()
