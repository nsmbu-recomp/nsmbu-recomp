"""Check that the TV window presents at the display pixel size.

    nsmbu-agent py -s hidpi checks/hidpi_present.py

A scaled desktop must give the game a high-density swapchain.
The check fails when the presented window stays at the logical size and the
desktop would stretch it.
"""

import ctypes
import os
import time

from PIL import Image

import nsmbu
import tmpdir

OUT = tmpdir.path("hidpi-present")
PRESENT = os.path.join(OUT, "present.png")
WINDOW_W = 1280
WINDOW_H = 720
CAPTURE_FRAME = 900

SDL_INIT_VIDEO = 0x00000020
SDL_WINDOW_HIDDEN = 0x0000000000000008
SDL_WINDOW_HIGH_PIXEL_DENSITY = 0x0000000000002000
SDL_WINDOW_VULKAN = 0x0000000010000000


def sdl_library():
    names = [
        os.path.join(nsmbu.ROOT, "build", "debug", "_deps", "sdl3-build", "libSDL3.so.0"),
        os.path.join(nsmbu.ROOT, "build", "linux", "_deps", "sdl3-build", "libSDL3.so.0"),
        "libSDL3.so.0",
    ]
    for name in names:
        try:
            return ctypes.CDLL(name)
        except OSError:
            continue
    raise SystemExit("libSDL3 is missing, so the display pixel size cannot be read")


def expected_pixels(width, height):
    sdl = sdl_library()
    sdl.SDL_Init.argtypes = [ctypes.c_uint32]
    sdl.SDL_Init.restype = ctypes.c_bool
    sdl.SDL_CreateWindow.argtypes = [ctypes.c_char_p, ctypes.c_int, ctypes.c_int, ctypes.c_uint64]
    sdl.SDL_CreateWindow.restype = ctypes.c_void_p
    sdl.SDL_GetWindowSizeInPixels.argtypes = [
        ctypes.c_void_p,
        ctypes.POINTER(ctypes.c_int),
        ctypes.POINTER(ctypes.c_int),
    ]
    sdl.SDL_GetWindowSizeInPixels.restype = ctypes.c_bool
    sdl.SDL_GetWindowPixelDensity.argtypes = [ctypes.c_void_p]
    sdl.SDL_GetWindowPixelDensity.restype = ctypes.c_float
    sdl.SDL_DestroyWindow.argtypes = [ctypes.c_void_p]
    sdl.SDL_Quit.argtypes = []
    if not sdl.SDL_Init(SDL_INIT_VIDEO):
        raise SystemExit("SDL_Init failed")
    flags = SDL_WINDOW_VULKAN | SDL_WINDOW_HIDDEN | SDL_WINDOW_HIGH_PIXEL_DENSITY
    window = sdl.SDL_CreateWindow(b"hidpi-probe", width, height, flags)
    if not window:
        sdl.SDL_Quit()
        raise SystemExit("SDL_CreateWindow failed")
    pw = ctypes.c_int()
    ph = ctypes.c_int()
    if not sdl.SDL_GetWindowSizeInPixels(window, ctypes.byref(pw), ctypes.byref(ph)):
        sdl.SDL_DestroyWindow(window)
        sdl.SDL_Quit()
        raise SystemExit("SDL_GetWindowSizeInPixels failed")
    density = float(sdl.SDL_GetWindowPixelDensity(window))
    size = (int(pw.value), int(ph.value), density)
    sdl.SDL_DestroyWindow(window)
    sdl.SDL_Quit()
    return size


def wait_capture(path, timeout=90):
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        status = nsmbu.status()
        print(status, flush=True)
        if os.path.isfile(path) and os.path.getsize(path) > 0:
            return status
        nsmbu.wait_frames(20)
    raise SystemExit(f"missing present capture {path}")


def main():
    os.makedirs(OUT, exist_ok=True)
    if os.path.isfile(PRESENT):
        os.remove(PRESENT)
    expect_w, expect_h, density = expected_pixels(WINDOW_W, WINDOW_H)
    print(
        f"display pixels {expect_w}x{expect_h} density={density:.2f} "
        f"for window {WINDOW_W}x{WINDOW_H}",
        flush=True,
    )
    nsmbu.boot_settings(
        windowWidth=str(WINDOW_W),
        windowHeight=str(WINDOW_H),
        resScale="2",
        drcMode="off",
        audioMute="1",
        tvFullScreen="0",
        perfOverlay="fps",
    )
    os.environ["NSMBU_TEST_OVERLAY"] = "open"
    os.environ["NSMBU_PRESENT_CAPTURE_FRAME"] = str(CAPTURE_FRAME)
    os.environ["NSMBU_PRESENT_CAPTURE_PATH"] = PRESENT
    nsmbu.open()
    try:
        status = wait_capture(PRESENT)
        print(status, flush=True)
        overlay = nsmbu.overlay()
        print(overlay, flush=True)
        present = Image.open(PRESENT)
        print(f"present {PRESENT} {present.size[0]}x{present.size[1]}", flush=True)
        log_path = os.path.join(nsmbu.ROOT, "nsmbu", "sessions", nsmbu.name(), "logs", "nsmbu.log")
        with open(log_path, encoding="utf-8", errors="replace") as handle:
            log = handle.read()
        for line in log.splitlines():
            if "TV pixels" in line or "swapchain" in line:
                print(line, flush=True)
        shot = nsmbu.screenshot(os.path.join(OUT, "tv-scan.png"))
        print(shot, flush=True)
    finally:
        nsmbu.close()
    if present.size != (expect_w, expect_h):
        raise SystemExit(
            f"present {present.size[0]}x{present.size[1]} != display pixels "
            f"{expect_w}x{expect_h}"
        )
    pixel_line = ""
    for line in str(log).splitlines():
        if "TV pixels" in line:
            pixel_line = line
    if f"TV pixels {expect_w}x{expect_h}" not in pixel_line:
        raise SystemExit(f"log pixel size missed {expect_w}x{expect_h}: {pixel_line}")
    if f"TV swapchain {expect_w}x{expect_h}" not in log:
        raise SystemExit(f"swapchain log missed {expect_w}x{expect_h}")
    if not overlay.open:
        raise SystemExit("Settings overlay was not open on the present capture")
    print("TV present matches the display pixel size", flush=True)


if __name__ == "__main__":
    main()
