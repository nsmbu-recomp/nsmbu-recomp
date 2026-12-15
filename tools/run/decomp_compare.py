#!/usr/bin/env python3
"""Run the recompiled game and the decomp build together and log status differences.

Both boots stay hidden. Each logic step appends one status line.
This tool writes each difference as soon as both boots have that step.

Set NSMBU_EXIT_AT_FRAME, or pass --exit-frame.
NSMBU_PRESS and NSMBU_STICK reach both boots.
--funcs sets NSMBU_DECOMP_FUNCS on the decomp boot only.
"""
import argparse
import os
import shutil
import signal
import subprocess
import sys
import time

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "lib"))
import devdata
import game_versions as gv
import tmpdir

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
FIELDS = ("scene", "map", "course", "pack", "pos")


def parse_status(line):
    parts = line.strip().split(" ", 5)
    if len(parts) != 6:
        return None
    try:
        step = int(parts[0])
    except ValueError:
        return None
    return {
        "step": step,
        "scene": parts[1],
        "map": parts[2],
        "course": parts[3],
        "pack": parts[4],
        "pos": parts[5],
    }


def format_field(step, field, recomp, decomp):
    return "[decomp-compare] step %s %s recomp=%s decomp=%s" % (step, field, recomp, decomp)


def format_missing(step, side):
    return "[decomp-compare] step %s missing on %s" % (step, side)


def format_bad(side, line):
    return "[decomp-compare] bad status line on %s: %s" % (side, line.strip())


def compare_maps(recomp, decomp):
    messages = []
    matched = 0
    for step in sorted(set(recomp) & set(decomp)):
        matched += 1
        left = recomp[step]
        right = decomp[step]
        for field in FIELDS:
            if left[field] != right[field]:
                messages.append(format_field(step, field, left[field], right[field]))
    return messages, matched


def _collapse_missing(steps, side):
    if not steps:
        return []
    if len(steps) == 1:
        return [format_missing(steps[0], side)]
    return [
        format_missing(steps[0], side),
        "[decomp-compare] %d further steps missing on %s" % (len(steps) - 1, side),
    ]


def missing_messages(recomp, decomp):
    only_recomp = sorted(set(recomp) - set(decomp))
    only_decomp = sorted(set(decomp) - set(recomp))
    return _collapse_missing(only_recomp, "decomp") + _collapse_missing(only_decomp, "recomp")


class LineBuf:
    def __init__(self):
        self.buf = b""

    def feed(self, data):
        self.buf += data
        lines = []
        while b"\n" in self.buf:
            raw, self.buf = self.buf.split(b"\n", 1)
            lines.append(raw.decode("utf-8", "replace"))
        return lines


class Tail:
    def __init__(self, path):
        self.path = path
        self.offset = 0
        self.lines = LineBuf()

    def poll(self):
        if not os.path.isfile(self.path):
            return []
        with open(self.path, "rb") as handle:
            handle.seek(self.offset)
            data = handle.read()
            self.offset += len(data)
        return self.lines.feed(data)


def take_lines(records, lines, side, emit):
    count = 0
    for line in lines:
        row = parse_status(line)
        if row is None:
            if line.strip():
                count += emit(format_bad(side, line))
            continue
        records[row["step"]] = row
    return count


def binary(kind):
    base = os.path.join(ROOT, "build", "debug" if kind == "recomp" else "decomp-debug")
    for name in ("nsmbu", "nsmbu.exe"):
        path = os.path.join(base, name)
        if os.path.isfile(path):
            return path
    return None


def prepare_run(out, name, save_src, user_src):
    run = os.path.join(out, name)
    if os.path.isdir(run):
        shutil.rmtree(run)
    save = os.path.join(run, "save")
    user = os.path.join(run, "user")
    os.makedirs(user, exist_ok=True)
    shutil.copytree(save_src, save)
    for filename in ("settings.ini", "controls.json"):
        src = os.path.join(user_src, filename)
        if os.path.isfile(src):
            shutil.copy2(src, os.path.join(user, filename))
    return run, save, user


def stop(proc):
    if proc.poll() is not None:
        return
    if os.name == "posix":
        try:
            os.killpg(proc.pid, signal.SIGTERM)
        except ProcessLookupError:
            return
    else:
        proc.terminate()
    try:
        proc.wait(timeout=5)
    except subprocess.TimeoutExpired:
        if os.name == "posix":
            try:
                os.killpg(proc.pid, signal.SIGKILL)
            except ProcessLookupError:
                return
        else:
            proc.kill()
        proc.wait(timeout=5)


def watch(recomp, decomp, recomp_tail, decomp_tail, emit):
    left = {}
    right = {}
    seen = set()
    divergences = 0

    def emit_new():
        nonlocal divergences
        messages, _matched = compare_maps(
            {step: left[step] for step in left if step not in seen},
            {step: right[step] for step in right if step not in seen},
        )
        for step in set(left) & set(right):
            seen.add(step)
        for message in messages:
            divergences += emit(message)

    while True:
        divergences += take_lines(left, recomp_tail.poll(), "recomp", emit)
        divergences += take_lines(right, decomp_tail.poll(), "decomp", emit)
        emit_new()
        recomp_done = recomp.poll() is not None
        decomp_done = decomp.poll() is not None
        if recomp_done and decomp_done:
            divergences += take_lines(left, recomp_tail.poll(), "recomp", emit)
            divergences += take_lines(right, decomp_tail.poll(), "decomp", emit)
            emit_new()
            break
        time.sleep(0.05)
    for message in missing_messages(left, right):
        divergences += emit(message)
    steps = len(set(left) | set(right))
    return steps, divergences


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--funcs", help="comma-separated addresses for NSMBU_DECOMP_FUNCS")
    parser.add_argument("--exit-frame", type=int, help="NSMBU_EXIT_AT_FRAME for both boots")
    parser.add_argument("--open", help="course pack passed as --open to both boots")
    parser.add_argument("--out", help="directory for status files, game logs, and diverge.log")
    args = parser.parse_args(argv)

    exit_frame = args.exit_frame
    if exit_frame is None and os.environ.get("NSMBU_EXIT_AT_FRAME"):
        try:
            exit_frame = int(os.environ["NSMBU_EXIT_AT_FRAME"])
        except ValueError:
            sys.exit("NSMBU_EXIT_AT_FRAME must be a number")
    if not exit_frame:
        sys.exit("Set NSMBU_EXIT_AT_FRAME or pass --exit-frame")

    recomp_bin = binary("recomp")
    decomp_bin = binary("decomp")
    if not recomp_bin:
        sys.exit("missing %s; run: just build" % os.path.join(ROOT, "build", "debug", "nsmbu"))
    if not decomp_bin:
        sys.exit(
            "missing %s; run: python3 tools/build/build.py --dir build/decomp-debug"
            " -- -DNSMBU_DECOMP=ON -DGEN_DIR=$PWD/build/gen-decomp"
            % os.path.join(ROOT, "build", "decomp-debug", "nsmbu")
        )
    try:
        game = gv.active_dir()
    except gv.GameVersionsError as exc:
        sys.exit(str(exc))
    if not os.path.isfile(os.path.join(game, "code", "red-pro2.rpx")):
        sys.exit("missing active dump; run: just extract / just game")

    user_src = os.path.join(ROOT, "nsmbu")
    if not os.path.isdir(user_src) and os.path.isdir(os.path.join(ROOT, "user")):
        user_src = os.path.join(ROOT, "user")
    save_src = os.path.join(user_src, "save")
    if not os.path.isdir(save_src):
        sys.exit("missing %s; run: just launch once, or copy a save there" % os.path.join(ROOT, "nsmbu", "save"))

    stamp = time.strftime("%Y%m%d-%H%M%S")
    out = os.path.abspath(args.out) if args.out else tmpdir.path("decomp-compare", stamp)
    os.makedirs(out, exist_ok=True)
    log_path = os.path.join(out, "diverge.log")
    log_file = open(log_path, "w", buffering=1)

    def emit(message):
        print(message, flush=True)
        log_file.write(message + "\n")
        return 1

    emit("[decomp-compare] out %s" % out)
    emit("[decomp-compare] recomp %s" % recomp_bin)
    funcs = args.funcs or os.environ.get("NSMBU_DECOMP_FUNCS")
    if funcs:
        funcs_label = funcs
    elif os.environ.get("NSMBU_DECOMP") == "none":
        funcs_label = "off"
    else:
        funcs_label = "all"
    emit("[decomp-compare] decomp %s funcs=%s" % (decomp_bin, funcs_label))

    procs = []
    consoles = []
    try:
        tails = {}
        for kind, exe in (("recomp", recomp_bin), ("decomp", decomp_bin)):
            run, save, user = prepare_run(out, kind, save_src, user_src)
            env = os.environ.copy()
            env["NSMBU_USER_DIR"] = user
            env["NSMBU_HIDDEN_WINDOWS"] = "1"
            env["NSMBU_NO_HOST_INPUT"] = "1"
            env["NSMBU_VK_PRESENT_MODE"] = "immediate"
            env["NSMBU_NO_AUDIO"] = "1"
            env["NSMBU_RES_SCALE"] = os.environ.get("NSMBU_RES_SCALE") or "1"
            env["NSMBU_EXIT_AT_FRAME"] = str(exit_frame)
            env["NSMBU_TEST_STATUS_TRACE"] = os.path.join(run, "status.txt")
            env["NSMBU_LOG_FILE"] = os.path.join(run, "nsmbu.log")
            env.pop("NSMBU_PROFILE", None)
            env.pop("NSMBU_VK_STATS", None)
            env.pop("NSMBU_SYNC_STATS", None)
            if kind == "decomp":
                if funcs:
                    env["NSMBU_DECOMP"] = "all"
                    env["NSMBU_DECOMP_FUNCS"] = funcs
            else:
                env.pop("NSMBU_DECOMP", None)
                env.pop("NSMBU_DECOMP_FUNCS", None)
                env.pop("NSMBU_DECOMP_EXCLUDE", None)
            devdata.apply_game_save(env, game, save)
            cmd = [exe]
            if args.open:
                cmd.extend(["--open", args.open])
            console = open(os.path.join(run, "console.log"), "w")
            consoles.append(console)
            kwargs = {}
            if os.name == "posix":
                kwargs["start_new_session"] = True
            procs.append(subprocess.Popen(cmd, cwd=ROOT, env=env, stdout=console, stderr=subprocess.STDOUT, **kwargs))
            tails[kind] = Tail(os.path.join(run, "status.txt"))
        steps, divergences = watch(procs[0], procs[1], tails["recomp"], tails["decomp"], emit)
    except KeyboardInterrupt:
        emit("[decomp-compare] interrupted")
        for proc in procs:
            stop(proc)
        return 1
    finally:
        for proc in procs:
            if proc.poll() is None:
                stop(proc)
        for console in consoles:
            console.close()
        log_file.close()

    recomp_code = procs[0].returncode
    decomp_code = procs[1].returncode
    # Re-open for the summary. The finally block already closed the first handle.
    with open(log_path, "a", buffering=1) as summary:
        def finish(message):
            print(message, flush=True)
            summary.write(message + "\n")

        finish("[decomp-compare] recomp exit %s" % recomp_code)
        finish("[decomp-compare] decomp exit %s" % decomp_code)
        finish("[decomp-compare] %d steps, %d divergences" % (steps, divergences))
        finish("[decomp-compare] log %s" % log_path)
    if divergences or recomp_code or decomp_code:
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
