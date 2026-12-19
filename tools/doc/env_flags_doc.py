#!/usr/bin/env python3
"""Build docs/developer/env-flags.md from runtime/src/core/env.h."""

from __future__ import annotations

import re
import sys
from dataclasses import dataclass
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
ENV_H = ROOT / "runtime/src/core/env.h"
OUT = ROOT / "docs/developer/env-flags.md"

# One sentence per flag. Keep in sync with new Flag rows in env.h (test_env_flags_doc.py).
DESCRIPTIONS: dict[str, str] = {
    "NSMBU_LOG_SYNC": "Writes each log line on the caller instead of the log writer thread.",
    "NSMBU_STATUS_LOG": "Writes a [status] line when the scene, pack, map, course, overlay, or menu focus changes. A live scripting listener also turns this on.",
    "NSMBU_NO_QOS": "Skips host quality-of-service boosts for game threads.",
    "NSMBU_NO_SCHED": "Turns off the custom thread scheduler and uses platform defaults.",
    "NSMBU_HIDDEN_WINDOWS": "Starts with SDL windows hidden (automation and headless runs).",
    "NSMBU_NO_GAMEPAD": "Does not open the GamePad / second-screen window.",
    "NSMBU_DRC_AUTO_LOG": "Writes GamePad auto-attach decisions to nsmbu.log.",
    "NSMBU_ASPECT_LOG": "Writes aspect-ratio hook changes to nsmbu.log.",
    "NSMBU_ANISO": "Forces anisotropic filtering on for this start (overrides the saved Graphics choice).",
    "NSMBU_FXAA": "Forces FXAA on for this start (overrides the saved Graphics choice).",
    "NSMBU_FXAA_HUD": "Smooths the whole picture, including the HUD, instead of smoothing the 3D scene before the HUD.",
    "NSMBU_AVOID_FASTEST_CORES": "Keeps the game off the fastest cores for this start (overrides the saved Graphics choice).",
    "NSMBU_UNCAPPED": "Fast forward: one guest logic step per picture with no frame cap (see [Frame rate](framerate.md#interpolation-variables)).",
    "NSMBU_COLLISION_VIEWER": "Draws course collision and actor hitboxes over the picture. Prefer Settings → Debug → Collision Viewer.",
    "NSMBU_NO_HOST_INPUT": "Ignores keyboard, mouse, and gamepad from the host (scripted runs and shader warm).",
    "NSMBU_NO_CONTROLLERS": "Does not open host controller devices.",
    "NSMBU_ANDROID_KEYBOARD": "Shows the Android software keyboard when the game asks for text.",
    "NSMBU_CONTROLS_SELFTEST": "Runs the on-screen controls overlay self-test at startup.",
    "NSMBU_SHOW_CONTROLS": "Opens the on-screen controls debug window.",
    "NSMBU_LOG_BUTTONS": "Logs controller button changes to nsmbu.log. Same detail as Settings → Debug → Logs → Input.",
    "NSMBU_REPLAY_TRACE": "Logs verbose replay timeline events while a replay file runs.",
    "NSMBU_GYRO_LOG": "Logs gyro samples to nsmbu.log. Covered by Settings → Debug → Logs → Input.",
    "NSMBU_RUMBLE_LOG": "Logs rumble device state to nsmbu.log.",
    "NSMBU_LOG_RUMBLE": "Logs each rumble call from the guest to nsmbu.log. Covered by Settings → Debug → Logs → Input.",
    "NSMBU_NO_AUDIO": "Disables audio output and skips most audio work.",
    "NSMBU_AX_STATS": "Periodically logs AX voice statistics to nsmbu.log.",
    "NSMBU_VOICE_RATE": "Logs voice playback rate to nsmbu.log. Covered by Settings → Debug → Logs → Audio.",
    "NSMBU_HOOK_CHECK": "Validates audio hook layouts at startup (developer sanity check).",
    "NSMBU_AX_LINEAR": "Uses the straight-line AX resampling path instead of the default curve.",
    "NSMBU_INTERP_NO_REPEAT": "Does not emit duplicate in-between frames when the blend weight is unchanged.",
    "NSMBU_INTERP_PASS_STATS": "Logs interpolation pass counts while in-between frames are active.",
    "NSMBU_STATE_DEBUG": "Logs extra detail during save-state load, save, and resize.",
    "NSMBU_STATE_RESIDENT_OFF": "Keeps save-state files on disk instead of mapping them resident in RAM.",
    "NSMBU_SCREENSHOT_GAMEPAD": "Includes the GamePad window in framed screenshots.",
    "NSMBU_DUMP_PRESENT": "Writes each presented TV picture to disk for visual compare runs.",
    "NSMBU_SYNC_GPU": "Waits for the GPU after graphics work (Metal; slows the game, helps catch races).",
    "NSMBU_SYNC_SHADERS": "Compiles shaders on the calling thread instead of in the background.",
    "NSMBU_SYNC_STATS": "Prints frame sync statistics from the GX2 thread.",
    "NSMBU_COPYDBG": "Logs graphics memory copies and surface updates to nsmbu.log.",
    "NSMBU_NO_RT_MIPS": "Does not generate mipmaps for render-target textures. On Mali this is the default; set NSMBU_NO_RT_MIPS=0 to force them on.",
    "NSMBU_MTL_SHADER_KEY_VERIFY": "On Metal, recomputes the wide shader key on every lookup and asserts it matches.",
    "NSMBU_MTL_WIDE_SHADER_KEYS": "On Metal, uses wider shader lookup keys (compatibility testing).",
    "NSMBU_SHADER_WARM": "Shader warm pass: hidden windows, no audio, records pipelines for setup (do not set by hand unless you know the warm flow).",
    "NSMBU_NO_CHUNK": "Disables chunked shader compilation.",
    "NSMBU_NO_UV_SNAP": "Disables UV snap rounding in the shader translator.",
    "NSMBU_SNAPSHOT": "Records shader bytecode snapshots for later replay.",
    "NSMBU_DUMP_SHADERS": "Writes translated shader sources to disk when pipelines build.",
    "NSMBU_LOG_INVALIDATE": "Logs texture and surface invalidation to nsmbu.log. Covered by Settings → Debug → Logs → Graphics.",
    "NSMBU_LOG_RESCALE": "Logs internal resolution rescale events to nsmbu.log. Covered by Settings → Debug → Logs → Graphics.",
    "NSMBU_LOG_TEXCHECK": "Logs texture consistency checks to nsmbu.log. Covered by Settings → Debug → Logs → Graphics.",
    "NSMBU_LOG_TITLE": "Logs window title changes to nsmbu.log.",
    "NSMBU_LOG_VSYNC": "Logs vsync and present pacing to nsmbu.log. Covered by Settings → Debug → Logs → Stalls.",
    "NSMBU_LOG_LONGWAIT": "Logs long thread waits to nsmbu.log. Covered by Settings → Debug → Logs → Stalls.",
    "NSMBU_NO_RENDER_THREAD": "Runs GX2 render work on the game thread instead of a dedicated render thread.",
    "NSMBU_DECODE_CHECK": "Verifies guest texture decode against the host path (slow; catches decode bugs).",
    "NSMBU_UPLOAD_PROFILE": "Logs GPU upload timing breakdowns.",
    "NSMBU_VK_BC_TIMING": "Times BC texture decode and logs slow decodes.",
    "NSMBU_VK_BC_VERIFY": "Compares BC decode results against a reference path.",
    "NSMBU_VK_BUFFER_CACHE_LOG": "Logs buffer-cache hits, misses, and evictions.",
    "NSMBU_VK_BUFFER_CACHE_VERIFY": "Keeps a CPU copy of cached uploads and compares on every hit (slow; correctness aid). See [vulkan.md](vulkan.md).",
    "NSMBU_VK_CPU_ONLY_STATS": "Vulkan stats without GPU timestamps (pairs with NSMBU_VK_STATS). See [vulkan.md](vulkan.md).",
    "NSMBU_VK_DESCRIPTOR_RANKS": "Pre-sorts descriptor writes by binding rank. Default on when unset on desktop; Debug off saves `0`. See [vulkan.md](vulkan.md#cpu-paths-on-by-default-since-2026-10-07-formerly-opt-in-cpu-experiments).",
    "NSMBU_VK_FEEDBACK_ALLOC_LOG": "Logs feedback image allocations in the Vulkan backend.",
    "NSMBU_VK_FEEDBACK_STATS": "Logs feedback copy statistics each frame batch.",
    "NSMBU_VK_FETCH_MEMO": "Reuses fetch-shader lookups within a frame after re-validation. Default on when unset; Debug off saves `0`. See [vulkan.md](vulkan.md#cpu-paths-on-by-default-since-2026-10-07-formerly-opt-in-cpu-experiments).",
    "NSMBU_VK_FORCE_BC_DECODE": "Always decodes BC textures on the CPU even when the GPU could load them natively.",
    "NSMBU_VK_FORCE_DEPTH_CLAMP_EMULATION": "Forces depth-clamp emulation instead of the native Vulkan path.",
    "NSMBU_VK_FORCE_INIT_FAIL": "Forces Vulkan initialization to fail so the game exercises the Metal fallback (can quit).",
    "NSMBU_VK_GPU_PASS_TIMESTAMPS": "Writes GPU timestamp queries per render pass.",
    "NSMBU_VK_GPU_TIMESTAMPS": "Writes GPU timestamp queries around draws (pairs with NSMBU_VK_STATS).",
    "NSMBU_VK_PIPELINE_LOOKASIDE": "Small exact-match pipeline cache in front of the map lookup. Default on when unset; Debug off saves `0`.",
    "NSMBU_VK_REUSE_FEEDBACK_IMAGES": "Retains compatible feedback-copy images across draws. Default on when unset; Debug off saves `0`.",
    "NSMBU_VK_REUSE_UNIFORM_SNAPSHOTS": "Reuses immutable uniform GPU slices after a full byte compare. Default on when unset; Debug off saves `0`.",
    "NSMBU_VK_REUSE_VERTEX_SNAPSHOTS": "Reuses vertex GPU slices after a full guest-byte compare. Default on when unset; Debug off saves `0`.",
    "NSMBU_VK_SAMPLER_MEMO": "Reuses the last matching Vulkan sampler handle. Default on when unset; set `0` to disable.",
    "NSMBU_VK_SHADER_ADDRESS_MEMO": "Avoids bumping the shader key when only texture address words 2/3 change. Default on when unset; Debug off saves `0`.",
    "NSMBU_VK_SHADER_KEY_DIRTY": "Narrows shader-key invalidation to registers that affect the current Vulkan key. Default on when unset; Debug off saves `0`.",
    "NSMBU_VK_SHADER_STATE_MEMO": "Caches gathered shader linkage keys per stage. Default on when unset; Debug off saves `0`.",
    "NSMBU_VK_SKIP_REDUNDANT_BINDS": "Skips back-to-back identical descriptor set binds. Default on when unset; Debug off saves `0`.",
    "NSMBU_VK_SKIP_VERTEX_BINDS": "Skips redundant vertex buffer binds after snapshot prep. Default on when unset; Debug off saves `0`.",
    "NSMBU_VK_SPARSE_HASH_MEMO": "Reuses sparse texture sample hashes when page tracking is unavailable. Default on when unset; Debug off saves `0`.",
    "NSMBU_VK_SPECIALIZE_INDICES": "Uses a typed index reader for eligible draws. Default on when unset; Debug off saves `0`.",
    "NSMBU_VK_STATS": "Every 120 frames, logs Vulkan frame rate, upload stats, and batching counts. Covered in part by Settings → Debug → Logs → Performance.",
    "NSMBU_VK_SYNC_NEGATIVE_CONTROL": "Forces an extra GPU sync on the negative-control path (A/B testing).",
    "NSMBU_VK_UNCAPPED": "Vulkan present loop without frame pacing (developer fast-forward; distinct from NSMBU_UNCAPPED).",
    "NSMBU_VK_VALIDATION": "Enables the Vulkan validation layer when installed. See [vulkan.md](vulkan.md).",
    "NSMBU_VK_VERTEX_COPY_WINDOW": "Uses a sliding guest window for vertex uploads (experimental vertex path).",
    "NSMBU_VK_VERTEX_HISTORY_PROBE": "Logs when vertex history reuse is considered but rejected.",
    "NSMBU_VK_VERTEX_HISTORY_REUSE": "Second vertex snapshot slot per binding; needs NSMBU_VK_REUSE_VERTEX_SNAPSHOTS. Default on when unset; Debug off saves `0`.",
    "NSMBU_VK_VERTEX_WINDOW_STATS": "Logs vertex window hit and miss rates.",
    "NSMBU_TRACE_FUNCS": "Traces guest function entry and exit for addresses listed in NSMBU_TRACE_FUNCS value vars.",
    "NSMBU_TRACE_MSG": "Logs OS message dispatch on the game thread.",
    "NSMBU_NAN_PROBE": "Traces guest floating-point when a result is NaN.",
    "NSMBU_TICK_STATS": "Logs scheduler tick statistics from the thread pool.",
    "NSMBU_RTL_TRACE": "Logs right-to-left text layout hook events (language debugging).",
    "NSMBU_TEST_CEMU_TRACE": "Logs Cemu-style pack reads during automated tests.",
    "NSMBU_TEST_CONTENT_TRACE": "Logs mod content file reads during automated tests.",
    "NSMBU_TEST_DEBUG": "Enables extra `[test]` logging for harness-driven runs.",
    "NSMBU_TEST_FIXED_SEED": "Resets scripted input timelines from the align TV frame (see [Compare two scripted runs](automation.md#compare-two-scripted-runs)).",
    "NSMBU_TEST_HOST_CRASH": "Crashes the host deliberately after startup (automation only; can quit).",
    "NSMBU_TEST_TRIM": "Forces a full memory trim every frame so automation can exercise the Android low-memory path (see [issue137_trim.py](../../tools/scripting/probes/issue137/issue137_trim.py)).",
}

GROUP_INTRO = {
    "Session": "Paths, profiling, and thread policy for this process.",
    "Display": "Windows, aspect, and graphics overrides. Many mirror Settings → Graphics or Display.",
    "Input": "Controllers, replay, and input logging.",
    "Audio": "Output mode and AX diagnostics.",
    "Interpolation": "In-between frame research toggles (see [framerate.md](framerate.md)).",
    "Saves": "Save states, crash recovery, and portable loads.",
    "Capture": "Screenshots and frame dumps for compare runs.",
    "Shaders": "Shader compile, logging, and render-thread behavior. Several log flags duplicate Settings → Debug → Logs.",
    "Vulkan": "Vulkan-only behavior, stats, and CPU-path optimizations (see [vulkan.md](vulkan.md)).",
    "Traces": "Guest tracing, watches, and scheduler probes.",
    "Tests": "Automation hooks (`NSMBU_TEST_*`). Hidden on Settings → Debug until you turn on **Show automation variables**.",
}


@dataclass(frozen=True)
class FlagRow:
    cpp_id: str
    name: str
    group: str
    label: str
    tag: str


def parse_flags() -> list[FlagRow]:
    text = ENV_H.read_text(encoding="utf-8")
    pat = re.compile(
        r'M\((\w+),\s*"([^"]+)",\s*Flag,\s*(\w+),\s*"([^"]*)",\s*(\w+)\)'
    )
    return [FlagRow(*m) for m in pat.findall(text)]


def tag_note(tag: str) -> str:
    if tag == "placed":
        return " *(Settings has this control. Debug does not list it)*"
    if tag == "quit":
        return " *(can quit or crash)*"
    if tag == "cpu":
        return " *(Vulkan CPU path; on by default when unset)*"
    return ""


def render(flags: list[FlagRow]) -> str:
    lines = [
        "# Environment flags",
        "",
        "Catalog of every `NSMBU_*` **flag** in `runtime/src/core/env.h`.",
        "A flag is on when the variable is set to a non-zero value (Settings → Debug uses `1`).",
        "Value variables (paths, numbers, timelines) are not listed here; see [env.md](env.md).",
        "",
        "Restart the game after a change. Names set in the shell or installer at launch stay locked for that run.",
        "See the [Debug tab](env.md#debug-tab) section for how choices are saved under `dbg.*` in `settings.ini`.",
        "",
        "## Player-facing shortcuts",
        "",
        "Most players should use normal Settings and the top of Settings → Debug:",
        "",
        "- **Logs** — Performance, Graphics, Input, Audio, Stalls (do not set the matching `NSMBU_LOG_*` flags by hand).",
        "- **Collision viewer** and **world-map settings** — dedicated controls, not this table.",
        "- **Advanced** — a small curated set (no GamePad window, save-state disk mode, Vulkan validation, and the like).",
        "- **Fast forward**, **edge smoothing (FXAA)**, **anisotropic filtering**, and the other choices that already have a Settings control stay on those tabs.",
        "  Debug does not list them.",
        "  A shell value still overrides that control for one start.",
        "",
        "Use this table when a developer doc, issue reply, or script names a specific flag.",
        "Settings → Debug only lists rows tagged `debug` in `env.h`, not every flag in this file.",
        "",
    ]

    order = []
    for row in flags:
        if row.group not in order:
            order.append(row.group)

    by_group: dict[str, list[FlagRow]] = {g: [] for g in order}
    for row in flags:
        by_group[row.group].append(row)

    for group in order:
        rows = by_group[group]
        lines.append(f"## {group}")
        lines.append("")
        if group in GROUP_INTRO:
            lines.append(GROUP_INTRO[group])
            lines.append("")
        lines.append("| Variable | Debug label | Effect |")
        lines.append("| --- | --- | --- |")
        for row in rows:
            desc = DESCRIPTIONS.get(row.name)
            if not desc:
                raise KeyError(f"missing description for {row.name}")
            lines.append(
                f"| `{row.name}` | {row.label or '—'} | {desc}{tag_note(row.tag)} |"
            )
        lines.append("")

    lines.append("## Regenerating this file")
    lines.append("")
    lines.append("```bash")
    lines.append("python3 tools/doc/env_flags_doc.py")
    lines.append("```")
    lines.append("")
    return "\n".join(lines)


def main() -> int:
    flags = parse_flags()
    missing = [f.name for f in flags if f.name not in DESCRIPTIONS]
    extra = sorted(set(DESCRIPTIONS) - {f.name for f in flags})
    if missing:
        print("Missing descriptions:", ", ".join(missing), file=sys.stderr)
        return 1
    if extra:
        print("Stale descriptions:", ", ".join(extra), file=sys.stderr)
        return 1
    OUT.write_text(render(flags), encoding="utf-8")
    print(f"wrote {OUT.relative_to(ROOT)} ({len(flags)} flags)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())