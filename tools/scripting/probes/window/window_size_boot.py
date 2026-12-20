"""Boot at two internal resolutions and compare the settled TV swapchain.

    nsmbu-agent py -s winsize probes/window/window_size_boot.py
"""
import os
import subprocess

import nsmbu


OUT = "/tmp/nsmbu-recomp/window-desk"


def log_path():
    return os.path.join(nsmbu.ROOT, "nsmbu", "sessions", nsmbu.name(), "logs", "nsmbu.log")


def lines_with(*needles):
    found = []
    with open(log_path(), encoding="utf-8", errors="replace") as handle:
        for line in handle:
            if any(needle in line for needle in needles):
                found.append(line.rstrip())
    return found


def desktop(path):
    os.makedirs(OUT, exist_ok=True)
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
    return path


def boot(scale, saved):
    try:
        nsmbu.close()
    except nsmbu.GameError:
        pass
    keys = dict(resScale=str(scale), drcMode="off", audioMute="1", tvFullScreen="0")
    if saved:
        keys["windowWidth"] = "1280"
        keys["windowHeight"] = "720"
    nsmbu.boot_settings(**keys)
    if not saved:
        settings = os.path.join(nsmbu.ROOT, "nsmbu", "sessions", nsmbu.name(), "settings.ini")
        rows = []
        if os.path.isfile(settings):
            with open(settings, encoding="utf-8") as handle:
                for line in handle:
                    if line.startswith("windowWidth=") or line.startswith("windowHeight="):
                        continue
                    rows.append(line)
        with open(settings, "w", encoding="utf-8") as handle:
            handle.writelines(rows)
    nsmbu.open()
    nsmbu.wait_frames(180)
    tag = f"{'saved' if saved else 'default'}-{scale}x"
    shot = desktop(os.path.join(OUT, f"boot-{tag}.png"))
    scan = nsmbu.screenshot(os.path.join(OUT, f"scan-{tag}.png"))
    print("case", tag, flush=True)
    print(nsmbu.status(), flush=True)
    for line in lines_with(
        "TV pixels",
        "TV swapchain",
        "internal resolution",
        "TV window on the primary",
        "display refresh",
        "BenQ",
        "AOC",
    ):
        print(line, flush=True)
    settings = os.path.join(nsmbu.ROOT, "nsmbu", "sessions", nsmbu.name(), "settings.ini")
    print(open(settings, encoding="utf-8").read(), flush=True)
    print("desktop", shot, flush=True)
    print("scan", scan, flush=True)
    swaps = [line for line in lines_with("TV swapchain")]
    nsmbu.close()
    return swaps[-1] if swaps else ""


def main():
    results = []
    for saved in (False, True):
        for scale in (1, 3):
            results.append((saved, scale, boot(scale, saved)))
    print("results", flush=True)
    for saved, scale, swap in results:
        print(saved, scale, swap, flush=True)
    sizes = {swap for _, _, swap in results}
    if len(sizes) != 1:
        raise SystemExit(f"startup swapchain varied: {results}")
    print("ok", flush=True)


if __name__ == "__main__":
    main()
