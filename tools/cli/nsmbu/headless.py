"""Hidden exit-at-frame boots (NSMBU_PRESS timelines, frame dumps).

Unlike open(), this runs the game process to completion with no scripting listener.
"""
import os
import shutil
import subprocess
import sys

from . import paths

sys.path.insert(0, os.path.join(paths.ROOT, "tools", "lib"))
import devdata  # noqa: E402

sys.path.insert(0, os.path.join(paths.ROOT, "tools", "run"))
import launch  # noqa: E402

_USER_FILES = ("settings.ini", "controls.json")


def _find_binary():
    path = launch.nsmbu_exe(prefer_release=False)
    if os.path.isfile(path):
        return path
    print(f"missing {path}; run: just build", file=sys.stderr)
    return None


def scripted_boot(name="survey", *launch):
    """Run one headless boot. Requires NSMBU_EXIT_AT_FRAME in the environment."""
    launch = [str(arg) for arg in launch]
    if launch and launch[0] == "--":
        launch = launch[1:]
    if not os.environ.get("NSMBU_EXIT_AT_FRAME"):
        print("Set NSMBU_EXIT_AT_FRAME", file=sys.stderr)
        return 2

    user_tree, save_src = devdata.paths(paths.ROOT)
    legacy = os.path.join(paths.ROOT, devdata.LEGACY_NAME)
    if not os.path.isdir(user_tree) and os.path.isdir(legacy):
        user_tree = legacy
        save_src = os.path.join(user_tree, "save")
    if not os.path.isdir(save_src):
        print(
            f"missing {save_src}; run: just launch once, or copy a save there",
            file=sys.stderr,
        )
        return 2

    exe = _find_binary()
    if not exe:
        return 2

    run_dir = paths._temp(name)
    shutil.rmtree(run_dir, ignore_errors=True)
    run_user = os.path.join(run_dir, "user")
    run_save = os.path.join(run_dir, "save")
    os.makedirs(run_user, exist_ok=True)
    shutil.copytree(save_src, run_save, dirs_exist_ok=True)
    for fname in _USER_FILES:
        src = os.path.join(user_tree, fname)
        if os.path.isfile(src):
            shutil.copy2(src, os.path.join(run_user, fname))

    print(f"run {run_dir}")

    env = os.environ.copy()
    env.setdefault("NSMBU_USER_DIR", run_user)
    env["NSMBU_HIDDEN_WINDOWS"] = "1"
    env["NSMBU_NO_HOST_INPUT"] = "1"
    env["NSMBU_VK_PRESENT_MODE"] = "immediate"
    env["NSMBU_NO_AUDIO"] = "1"
    env.setdefault("NSMBU_RES_SCALE", "1")
    env["NSMBU_GAME_DIR"] = os.path.join(paths.ROOT, "game")
    env["NSMBU_SAVE_DIR"] = run_save

    return subprocess.call([exe, *launch], cwd=run_dir, env=env)
