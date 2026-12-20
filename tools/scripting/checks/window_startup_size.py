"""Check that the TV window starts at one size for each internal resolution.

    nsmbu-agent py -s winsize checks/window_startup_size.py

The check fails when the startup window size changes with Internal resolution,
or when a window that opened off the primary display does not return to the
saved size on the primary display.
"""

import os
import subprocess
import threading
import time

import nsmbu
import tmpdir

OUT = tmpdir.path("window-startup")
WIDTH = 1880
HEIGHT = 1080
SESSION = "winsize"


def cinnamon(script):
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
            script,
        ],
        text=True,
    ).strip()


def eval_text(reply):
    # (true, 'value') or (true, '"value"')
    start = reply.find(",")
    text = reply[start + 1 :].strip()
    if text.endswith(")"):
        text = text[:-1].strip()
    if len(text) >= 2 and text[0] == text[-1] and text[0] in "'\"":
        text = text[1:-1]
    if len(text) >= 2 and text[0] == '"' and text[-1] == '"':
        text = text[1:-1]
    return text


def pointer():
    return eval_text(cinnamon("global.get_pointer()"))


def primary_monitor():
    return int(eval_text(cinnamon("global.display.get_primary_monitor()")))


def window_geom():
    script = (
        'var a=global.get_window_actors(); var s="none"; '
        "for (var i=0;i<a.length;i++){ var w=a[i].meta_window; var t=w.get_title(); "
        'if (t && t.indexOf("[winsize]")>=0) { var b=w.get_buffer_rect(); '
        's="m"+w.get_monitor()+" "+b.width+"x"+b.height; } } s'
    )
    return eval_text(cinnamon(script))


def move_off_primary(other):
    script = (
        'var a=global.get_window_actors(); var s="none"; '
        "for (var i=0;i<a.length;i++){ var w=a[i].meta_window; var t=w.get_title(); "
        'if (t && t.indexOf("[winsize]")>=0) { w.move_to_monitor(%d); '
        's="m"+w.get_monitor(); } } s' % other
    )
    return eval_text(cinnamon(script))


def desktop_shot(path):
    subprocess.check_call(
        [
            "gdbus",
            "call",
            "--session",
            "--dest",
            "org.cinnamon.Screenshot",
            "--object-path",
            "/org/cinnamon/Screenshot",
            "--method",
            "org.cinnamon.Screenshot.Screenshot",
            "false",
            path,
            "false",
        ]
    )


def wait_geom(ready, timeout, label):
    deadline = time.monotonic() + timeout
    last = ""
    while time.monotonic() < deadline:
        last = window_geom()
        print(label, last, flush=True)
        if ready(last):
            return last
        time.sleep(0.1)
    raise SystemExit(f"{label} timed out: {last}")


def parse_geom(text):
    if not text.startswith("m") or "x" not in text:
        return None
    monitor, size = text.split(" ", 1)
    width, height = size.split("x", 1)
    return int(monitor[1:]), int(width), int(height)


def boot(scale):
    try:
        nsmbu.close()
    except nsmbu.GameError:
        pass
    nsmbu.boot_settings(
        resScale=str(scale),
        windowWidth=str(WIDTH),
        windowHeight=str(HEIGHT),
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
    return thread, error


def log_text():
    path = os.path.join(nsmbu.ROOT, "nsmbu", "sessions", nsmbu.name(), "logs", "nsmbu.log")
    with open(path, encoding="utf-8", errors="replace") as handle:
        return handle.read()


def wait_log(needle, timeout=8):
    deadline = time.monotonic() + timeout
    text = ""
    while time.monotonic() < deadline:
        text = log_text()
        if needle in text:
            return text
        time.sleep(0.1)
    raise SystemExit(f"log missing {needle}")


def run_scale(scale, primary, other, relocate):
    thread, error = boot(scale)
    try:
        wait_geom(lambda text: parse_geom(text) is not None and parse_geom(text)[1] > 0, 20, f"scale {scale} map")
        if relocate:
            print("move", move_off_primary(other), flush=True)
            wait_log("TV window returning to the primary display", timeout=8)
        thread.join(timeout=90)
        if error:
            raise error[0]
        settled = wait_geom(
            lambda text: parse_geom(text) == (primary, WIDTH, HEIGHT),
            12,
            f"scale {scale} settled",
        )
        nsmbu.wait_frames(30)
        log = wait_log(f"TV startup size {WIDTH}x{HEIGHT}")
        shot = nsmbu.screenshot(os.path.join(OUT, f"scale-{scale}.png"))
        desk = os.path.join(OUT, f"scale-{scale}-desktop.png")
        desktop_shot(desk)
        print(shot, flush=True)
        print(desk, flush=True)
        for line in log.splitlines():
            if "[display] TV" in line or "TV swapchain" in line or "internal resolution" in line:
                print(line, flush=True)
        settings = os.path.join(nsmbu.ROOT, "nsmbu", "sessions", nsmbu.name(), "settings.ini")
        saved = open(settings, encoding="utf-8").read()
        parsed = parse_geom(settled)
        if parsed != (primary, WIDTH, HEIGHT):
            raise SystemExit(f"scale {scale} settled at {settled}")
        if f"windowWidth={WIDTH}" not in saved or f"windowHeight={HEIGHT}" not in saved:
            raise SystemExit(f"scale {scale} saved a different window size")
        if relocate and "TV window returning to the primary display" not in log:
            raise SystemExit(f"scale {scale} did not return the window to the primary display")
        return parsed
    finally:
        try:
            nsmbu.close()
        except nsmbu.GameError:
            pass


def main():
    os.makedirs(OUT, exist_ok=True)
    before = pointer()
    print("pointer", before, flush=True)
    primary = primary_monitor()
    other = 0 if primary != 0 else 1
    print("primary", primary, "other", other, flush=True)
    user_settings = os.path.join(nsmbu.ROOT, "nsmbu", "settings.ini")
    user_before = open(user_settings, encoding="utf-8").read()
    first = run_scale(1, primary, other, True)
    second = run_scale(3, primary, other, False)
    after = pointer()
    print("pointer", after, flush=True)
    user_after = open(user_settings, encoding="utf-8").read()
    if first[1:] != second[1:]:
        raise SystemExit(f"window size changed with internal resolution: {first} vs {second}")
    if user_before != user_after:
        raise SystemExit("user settings.ini changed")
    print(f"startup window {WIDTH}x{HEIGHT} on monitor {primary}", flush=True)


if __name__ == "__main__":
    main()
