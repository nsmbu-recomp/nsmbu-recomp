import os
import shutil

USER_NAME = "nsmbu"
LEGACY_NAME = "user"


def paths(root):
    user = os.path.join(root, USER_NAME)
    save = os.path.join(user, "save")
    return user, save


def ensure(root):
    user, save = paths(root)
    legacy = os.path.join(root, LEGACY_NAME)
    if os.path.isdir(legacy) and not os.path.isdir(user):
        shutil.move(legacy, user)
    os.makedirs(user, exist_ok=True)
    os.makedirs(save, exist_ok=True)
    return user, save


def sync_example_mods(_root):
    return


def apply_env(env, root):
    user, save = ensure(root)
    env.setdefault("NSMBU_USER_DIR", user)
    os.environ.setdefault("NSMBU_USER_DIR", env["NSMBU_USER_DIR"])
    sync_example_mods(root)
    return user, save


def pop_save_dir_arg(args):
    out = []
    save = None
    i = 0
    while i < len(args):
        arg = args[i]
        if arg == "--save-dir" and i + 1 < len(args):
            save = os.path.abspath(args[i + 1])
            i += 2
            continue
        if arg.startswith("--save-dir="):
            save = os.path.abspath(arg.split("=", 1)[1])
            i += 1
            continue
        out.append(arg)
        i += 1
    return save, out


def pop_save_arg(args):
    return pop_save_dir_arg(args)


def apply_game_save(env, game, save):
    env["NSMBU_GAME_DIR"] = os.path.abspath(game)
    env["NSMBU_SAVE_DIR"] = os.path.abspath(save)