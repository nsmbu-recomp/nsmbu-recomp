"""Record the TV window frame while the game starts at two render scales.

    nsmbu-agent py -s winsize probes/window/window_size_geom.py
"""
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
    out = subprocess.check_output(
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
    )
    return out.strip()


def boot(scale):
    try:
        nsmbu.close()
    except nsmbu.GameError:
        pass
    nsmbu.boot_settings(
        resScale=str(scale),
        windowWidth="1280",
        windowHeight="720",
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
    while time.monotonic() < deadline:
        sample = geom()
        if not seen or seen[-1] != sample:
            print(f"scale {scale} {sample}", flush=True)
            seen.append(sample)
        if thread.is_alive() is False and "buf" in sample and "0x0" not in sample:
            break
        time.sleep(0.1)
    thread.join(timeout=90)
    if error:
        raise error[0]
    nsmbu.wait_frames(90)
    settled = geom()
    print(f"scale {scale} settled {settled}", flush=True)
    path = __import__("os").path.join(
        nsmbu.ROOT, "nsmbu", "sessions", nsmbu.name(), "logs", "nsmbu.log"
    )
    with open(path, encoding="utf-8", errors="replace") as handle:
        for line in handle:
            if "[display] TV" in line or "TV swapchain" in line or "internal resolution" in line:
                print(line.rstrip(), flush=True)
    nsmbu.close()
    return settled


def main():
    a = boot(1)
    b = boot(3)
    if a != b:
        raise SystemExit(f"window frame changed with render scale: {a} vs {b}")
    print("ok", a, flush=True)


if __name__ == "__main__":
    main()
