# Issue 69 soft-cloud hatch above 720p

Working notes for [issue #69](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/69).
This page explains the remaining UV-locked hatch on soft course clouds above native 720p, and logs every isolation and filter trial that was actually booted.
It is not player steps.

## Symptom

At native 720p (`resScale=1`) the soft white course clouds look smooth.
At 1440p (`resScale=2`) and 4K (`resScale=3`) the same midtones show a regular diamond or grid hatch.
The hatch follows the cloud when the camera or the cloud animates (UV / world locked).
It is strongest in solid soft midtones and weaker on soft edges.

Out of scope for this hatch hunt:

- Thick horizontal blue sky strips that appear at every resolution (sky-layer art).
- A darker soft circular midtone that also appears at 4K on the unmodified path (`NSMBU_CLOUD69_DISABLE=1`).
  Treat that circle as separate until proven otherwise.

Reporter context: Linux, high Internal resolution, World 1-1 third Dragon Coin special-stage style 3D clouds (`course2.bin`).
Product constraint from the user: fix scale/sampling.
Do not ship dither or blur cosmetics that only hide banding.
The hatch is absent at native 720p.

## Repro

Session name: `cloud69`.
Pack: `1-1`, area 2 (`course2.bin`), entrance 0.
Pose: `(472, -608, 3000)` from the 2026-12-16 debug dump.

Scripts under `tools/scripting/probes/cloud69/`:

| Script | Role |
| --- | --- |
| `cloud_banding_69.py` | Boot the repro at 1440p and leave the session open |
| `cloud69_hatch_verify.py` | 1440 vs 720 soft-body side-by-side under `.tmp/game-verify/cloud69/look/` |
| `cloud69_paint_check.py` | Boot at 4K by default (`resScale=3`), wait for rewrite log, leave open for TV checks |
| `cloud69_soft_bisect.py` | Binary-search which pack paints soft midtones (medium magenta) |
| `cloud69_720_vs_downscale.py` | Native 720 vs Lanczos-downscaled 1440 |
| `cloud69_lookbook.py` | Annotated BR / sky / soft crops |
| `cloud69_ab_res.py` | A/B Internal resolution without downscale |
| `cloud69_texviz.py` | Dump PS0/PS1/PS2 soft-cloud texture viz (`NSMBU_CLOUD69_TEXVIZ`) |
| `cloud69_fresh_shot.py` | One-off scratch verifier (crops/md5s under `.tmp/game-verify/cloud69`) |

Operational rules that burned time when skipped:

- Clear `nsmbu/sessions/cloud69/shadercache` after shader rewrite changes (close the game first).
- Quit with `nsmbu-agent py -s cloud69 checks/close.py`, never `pkill` on the binary.
- A stale game can keep the old binary mapped (`Text file busy` on relaunch) even when the scripting URL is gone.
- Do not open look PNGs with the `code` CLI unless the user asks.
- Prefer medium magenta `vec4(0.55, 0, 0.55, 1)` for paint probes.
  Full `1.0` / 255 is too harsh on the TV.

Focus crop (relative): BR `(0.55, 0.45, 0.95, 0.92)`, soft body inside BR `(0.45, 0.35, 0.90, 0.80)`.
Look outputs live under `.tmp/game-verify/cloud69/look/`.

## What already shipped for related #69 work

These are on main and are separate from the remaining UV hatch:

- Scaled 8-bit color RT promotion to 16-bit (`gfx/tv_color_depth.h`, Vulkan/Metal surfaces).
- Latte RESINFO returns guest size via `textureSize / uf_texNScale` for scaled RTs.
- CompatPadding writes `offset_fragCoordScale` into `.zw`.
- Cemu Scaling AA tap scale for pack `50e29e8929cea348`.
- Present-path `nsmbuDeband` (Vulkan/Metal) for other banding cases.

Cemu Graphics pack `overwriteFormat` does not apply through the host pack adapter.
Shader replacements still work when the pack parses.
Cemu NegativeLOD “simulate Wii U” for this class of BC mip issue is about `+2 * log2(resScale)` LOD bias.

## Correct pack (confirmed on TV)

| Pack base | What it is |
| --- | --- |
| `0cb14f0a62ebc460` | Soft cloud + sky BC atlas painter (guest PS around `49A73D00`) |
| `2802e519ac163806` | HUD icons only (lives / timer). Cemu RemoveHUD zeros its alpha |
| `50e29e8929cea348` | Cemu Scaling Anti-Aliasing fullscreen pass |

Medium magenta paint on `0cb14f0a` turns the soft clouds purple and removes the hatch.
Shape becomes a filled circle because the paint replaces textured alpha.
The same paint on `2802` only hits HUD icons.
Earlier soft-ROI magenta bisect that blamed `2802` was a false positive (HUD / crop overlap).

### Soft-cloud draw facts (logged)

On a 4K boot (`resScale=3`):

```text
[gfx] soft-cloud draw target 3840x2160 guest 1280x720 sx=3.000 sy=3.000 scale=3.000 fmt=1A
```

The soft-cloud pass draws to a fully scaled TV-sized RGBA8 target (`sx=resScale`), not an `sx=1` buffer.
Format promotion for that 1280x720 guest surface at scale 3 is active.
The BC atlas unit stays unscaled (`512x256`, mips, `sx=1`).

### Soft-cloud PS structure (from GLSL dump)

Dump path when `NSMBU_CLOUD69_DUMP=1`: `/tmp/nsmbu-recomp/cloud69_soft_ps.glsl`.

1. Sample **PS1** at `passParameterSem4.xy` → `.xw` warp values.
2. Sample **PS2** at `passParameterSem5.xy` (lighting / modulate).
3. Rebuild PS0 UV: center PS1, multiply by `uf_remappedPS[0/1]`, `* 255`, divide by `RESINFO(PS0)`, add `passParameterSem3`.
4. Sample **PS0** BC atlas at the rebuilt UV.
5. Combine atlas with uniforms + PS2; lerp with `passParameterSem1`; export color + `passPixelColor1`.

Important LOD consequence:

Atlas UV is **not** a raw interpolator.
`texture(PS0, rebuiltUv)` depends on a prior texture sample (PS1).
Implicit LOD from `dFdx(rebuiltUv)` is therefore wrong.
Earlier `textureGrad` trials that differentiated the rebuilt UV itself were dead for that reason.
`texture(..., bias)` still changes the look (strong bias looks low-res) because bias is absolute from the (broken) base LOD.

## Env knobs (rewrite-time)

Read in `runtime/src/gfx/banding_dither.h` when the soft-cloud PS is rewritten.
Clear shadercache and rebuild after changing the rewrite body.
Env alone is enough when only the value changes if the binary already reads that env.

| Env | Effect |
| --- | --- |
| `NSMBU_CLOUD69_DISABLE=1` | Skip soft-cloud LOD rewrite (baseline) |
| `NSMBU_CLOUD69_BIAS_MUL` | Multiplier on `log2(resScale)` for mip bias (default `2`) |
| `NSMBU_CLOUD69_TAP` | Atlas-space box step in texels (default `4 * resScale`) |
| `NSMBU_CLOUD69_BLUR_MODE` | `grad` (default), `rgb`, `alpha`, `rgba`, `ps1`, `ps1rgb` |
| `NSMBU_CLOUD69_DUMP=1` | Write rewritten GLSL to `/tmp/nsmbu-recomp/cloud69_soft_ps.glsl` |
| `NSMBU_CLOUD69_FLAT_RGB=1` | Flat pale RGB, keep sampled alpha; flat PS2 to `1` |
| `NSMBU_CLOUD69_PROBE_HASH` | Comma-separated pack bases → medium magenta paint |
| `NSMBU_CLOUD69_PROBE_PS=1` | Magenta every PS except HUD/AA |
| `NSMBU_CLOUD69_TEXVIZ=0\|1\|2` | Dump PS0 / PS1 / PS2 viz |
| `NSMBU_CLOUD69_SCALE` | `cloud69_paint_check.py` Internal resolution (default `3`) |
| `NSMBU_CLOUD69_FORCE_MAGENTA` | Older force-magenta-at-export path (prefer probe envs) |

Cloud-lod log line (after the bias/tap/mode logging change):

```text
[vulkan] pixel shader 49A73D00 pack 0CB14F0A62EBC460: cloud banding rewrite (#69) cloud-lod res=3 bias=… tap=… mode=…
```

## Chronological trial log

Each entry is something that was actually booted and checked on the TV or in look crops.
“Why” is the hypothesis at the time.
“Result” is what the TV or crop showed.

### Phase A: prove the defect is >720p sampling, not mesh art

| # | Trial | Why | Result |
| --- | --- | --- | --- |
| A1 | Lookbook 720 vs 1440 side-by-sides | Confirm which region is broken | Soft body hatch only above 720p; BR soft midtones |
| A2 | Native 720 vs Lanczos-downscaled 1440 (`cloud69_720_vs_downscale.py`) | See if 1440 down to 720 matches native | Soft midtones close (MAE ~0.7–0.9); horizontal blue strips in both → art |
| A3 | Forced `textureLod(..., 3)` on soft path | Prove the sample path is live | Image changed; thick sky strips remained (art, not the hatch) |
| A4 | User TV check at pose GOAL | Confirm the BR soft cloud is the #69 target | Confirmed: hatch absent at 720p, present at higher Internal resolution |

### Phase B: find which pixel shader paints the soft hatch

| # | Trial | Why | Result |
| --- | --- | --- | --- |
| B1 | Magenta every PS except AA | Soft ROI must go magenta if some PS paints it | Soft ROI went magenta |
| B2 | Hash bisect including pack `2802e519` | Soft-ROI magenta metric pointed at near-fullscreen composite | Soft ROI looked magenta; **wrong conclusion** (HUD / crop overlap) |
| B3 | Area-sample rewrite on pack `2802` | Believed composite was the hatch writer | Log said applied; hatch unchanged |
| B4 | Magenta `2802` alone on TV (medium magenta) | Direct user check | **HUD icons only**; clouds unchanged |
| B5 | Soft bisect excluding HUD/AA | Re-find the soft painter | Winner `0cb14f0a62ebc460` |
| B6 | Magenta `0cb14f0a` on TV | Confirm soft body, not only sky band | Soft clouds purple, hatch gone, shape = filled circles |
| B7 | User asked if paint was “sky-band only” | Avoid another false pack | Rejected: user confirmed the cloud itself went purple |
| B8 | AA scale on vs passthrough A/B (`50e29e89`) | Rule out Scaling AA as hatch source | Hatch unchanged (soft ROI MAE ~0.126) |

Lesson from Phase B: trust TV paint for pack identity.
Soft-ROI magenta metrics can false-hit HUD that overlaps the crop.

### Phase C: dead rewrite shapes and process failures

| # | Trial | Why | Result |
| --- | --- | --- | --- |
| C1 | LOD bias from `log2(fragCoordScale.z)` | Use draw-target scale as bias | No-op while people believed draw `sx=1` (`.z` stayed ≤1). Draw is actually scaled; bake bias from global `res_scale` at rewrite time anyway |
| C2 | Isotropic `textureGrad` with `foot = resScale^2` on rebuilt UV | Force coarser atlas footprint | Hatch unchanged (derivatives on int-rebuilt / texture-dependent UV ineffective) |
| C3 | Mid-expression GLSL insert | Quick helper injection | Syntax error; soft clouds vanished (bright ~2k vs ~200k) |
| C4 | UV / output dither cosmetics (Cemu Banding Fix style) | Hide steps | Rejected for product |
| C5 | Stale shadercache / wrong binary still running | N/A | Consecutive shots looked identical despite rebuilds |
| C6 | Orphan `nsmbu` still mapping `build/debug/nsmbu` | Session URL gone but process alive | `OSError: Text file busy` on relaunch until that PID exited |

### Phase D: mip bias and atlas box filters (shape preserved)

Rewrite lives in `runtime/src/gfx/banding_dither.h` (`rewrite_cloud_lod`).
Goal: clear hatch without mush or “bunch of circles”.

| # | Trial | Why | Result |
| --- | --- | --- | --- |
| D1 | Mip bias `4 * log2(resScale)` (≈ +4 at 2x) | Stronger than Cemu to kill BC hatch | Shape OK, looks low-resolution / mushy (“low resolution” on TV) |
| D2 | Mip bias `2 * log2(resScale)` (Cemu NegativeLOD amount) | Match Cemu simulate-Wii-U bias | Sharpness OK, **hatch remains** |
| D3 | Bias `2 * log2` + 2×2 atlas box (`tap = scale`) | Add spatial filter on top of mild bias | Hatch remains |
| D4 | Bias `2 * log2` + 4×4 full-RGBA atlas box (`tap = 4 * scale`) | Wider box | Hatch a bit more subtle at 4K, still visible |
| D5 | Bias `2 * log2` + 4×4 full-RGBA box (`tap = 8 * scale`) | Even wider | Too wide; dark circular smear |
| D6 | Also boot/check at 4K (`resScale=3`), not only 1440 | User request; hatch easier to see | Same conclusions; 4K is the default for `cloud69_paint_check.py` |
| D7 | `NSMBU_CLOUD69_DISABLE=1` baseline at 4K | Separate filter artifacts from baseline | Hatch **and** dark soft midtones still present |

User TV confirmations in this phase:

- Strong bias: “back but low resolution”.
- Milder bias: “resolution back, banding remains”.
- Bias + wide full-RGBA box: “banding a bit more subtle, still slightly there at 4K”; dark middle circle still there.

### Phase E: isolation of which channels carry the hatch

| # | Trial | Why | Result |
| --- | --- | --- | --- |
| E1 | Flat PS0 RGB, keep alpha | If hatch vanishes, it lives in atlas RGB | Hatch more subtle; clouds look like pale blobs |
| E2 | Flat PS0 RGB + flat PS2 `vec4(1)` | Kill lighting re-hatch from PS2 | Clouds look like a “bunch of circles”; isolation only |
| E3 | Bias + 4×4 **RGB-only** box, sharp center alpha (`tap = 4 * scale`) | Blur hatch in RGB without smearing silhouette alpha | Soft silhouette OK; hatch still clearly visible at 4K |
| E4 | Same RGB-only box with `tap = 48` at 4K | Huge atlas blur if hatch is fine RGB noise | Hatch still visible; soft high-pass metric barely moved (~0.23 → ~0.21) |
| E5 | Bias + **alpha-only** box (`BLUR_MODE=alpha`, `tap=48`) | Test hatch-in-alpha hypothesis | Hatch still visible; metric worse (~0.28) |

Reading of Phase E:

Some hatch contrast lives in atlas RGB (flat RGB made it subtler).
Wide RGB blur did **not** clear what remained, so the residual is not fine atlas RGB noise that a box averages out.
Alpha-only blur did not help.
Full-RGBA wide box and flat PS2 both destroy the animated soft silhouette (circles / smear).

### Phase F: PS1 UV-warp path and textureGrad from varyings

After dumping rewritten GLSL, the UV rebuild from PS1 became explicit.

| # | Trial | Why | Result |
| --- | --- | --- | --- |
| F1 | Dump soft PS (`NSMBU_CLOUD69_DUMP=1`) | See every `texture()` and UV rebuild | Confirmed PS1→`*255/RESINFO`→sem3 rebuild before PS0 |
| F2 | PS1 warp filter only (`BLUR_MODE=ps1`, `tap=12`) | Hatch may be quantized UV offsets from sharp PS1 | Hatch still visible; metric worse (~0.37) |
| F3 | `textureGrad` from `passParameterSem3.xy` + `exp2(2*log2(scale))` (`BLUR_MODE=grad`) | Restore interpolator LOD footprint, then apply Cemu-like bias | Hatch still visible at 4K; bright pixel count jumped (~340k → ~520k) |
| F4 | Same grad path with `BIAS_MUL=1` (`bias=log2(scale)` ≈ 1.58 at 4K) | With real grads, `2*log2` may overshoot; `log2` should match 720p LOD | Hatch still visible |

Reading of Phase F:

Implicit LOD on the rebuilt UV is the right *theory* for why stock `texture()` is wrong at high res.
Filtering PS1 alone did not clear the hatch.
`textureGrad` from `passParameterSem3` plus either Cemu-like or `log2(scale)` bias still left the hatch in contrast crops.
PS2 currently shares the PS0 atlas helper in `grad` mode (sem3 grads for both); that may be wrong for PS2 (sem5 UV) but was not isolated further after the stop.

## Summary table (filters that preserved shape)

| Approach | Hatch | Side effects |
| --- | --- | --- |
| Bias `2*log2` only | Remains | Sharp |
| Bias `4*log2` only | Reduced / mush hides detail | Low-res look |
| Bias + mild RGBA box | Slightly more subtle | Still there |
| Bias + wide RGBA box | Slightly more subtle | Dark circular smear |
| Bias + RGB-only box (even `tap=48`) | Remains | Silhouette OK |
| Bias + alpha-only box | Remains | — |
| PS1 filter only | Remains | Metric worse |
| Grad from sem3 + bias | Remains | Bright count up |
| Flat RGB / flat PS2 | Subtler / gone contrast | Broken look (blobs / circles) |
| Magenta paint on `0cb14f0a` | Gone | Filled circles (not a fix) |
| Magenta / area-sample on `2802` | Unchanged | HUD only |
| AA on vs off | Unchanged | — |
| `DISABLE=1` | Present | Baseline dark circle also present |

## User TV confirmations (chronological)

1. Images that looked identical: stale shadercache or wrong binary still running.
2. Magenta on wrong layer (HUD): icons changed, clouds did not.
3. Magenta on `0cb14f0a`: clouds purple, hatch gone, shape became full circles (not animated soft silhouette).
4. Strong bias (`BIAS_MUL≈4`): resolution back but look “low resolution”.
5. Milder bias (`BIAS_MUL=2`): sharpness OK, hatch remains.
6. Also spawn / check at 4K (`resScale=3`), not only 1440.
7. Bias + wide full-RGBA box: hatch a bit more subtle at 4K, still there; dark middle circle still there.
8. Flat RGB isolation: hatch subtler, look broken (bunch of circles).
9. `DISABLE=1` baseline: hatch and dark middle circle both still present → dark circle is not introduced only by the box filter.
10. Work stopped on further filter passes to expand this document.

## Current code state (stopped 2026-12-17)

`banding_dither.h` wants:

- `0cb14f0a62ebc460` for soft-cloud rewrite
- `50e29e8929cea348` for AA tap scale
- Probe magenta via env (skips HUD pack `2802` and AA)

Soft-cloud rewrite path (default `BLUR_MODE=grad`):

- Bake `nsmbuCloudLodBias = 2 * log2(resScale)`.
- Pin `nsmbuCloudGradUv = passParameterSem3.xy`.
- Replace PS0/PS2 samples with `textureGrad(..., dFdx(gradUv)*exp2(bias), dFdy(gradUv)*exp2(bias))`.
- Other `BLUR_MODE` values keep the isolation box / PS1 paths.
- No default magenta paint.

`shaders.cpp` stores `shader.packBase` and logs `cloud-lod` with `bias=`, `tap=`, and `mode=`.
`draw.cpp` one-shot logs soft-cloud draw target size when `packBase == 0cb14f0a...`.

This is experimental host rewrite state for continued investigation.
It is not a claimed fix.

## Open questions

1. Why Cemu-like bias (and `log2(scale)` with sem3 grads) still leaves UV hatch on this host.
2. Whether hatch is BC block structure that needs a different filter than LOD (for example a later pass, or a filter that is not atlas-space).
3. Whether the dark circular midtone is intentional soft-cloud shading or a separate high-res artifact (`DISABLE=1` still shows it).
4. Whether PS2 should use `passParameterSem5` grads instead of sharing the PS0 atlas helper.
5. Whether another writer under the soft cloud still contributes residual hatch after this PS is smoothed.
6. Why wide RGB atlas blur barely moves a soft-region high-pass metric if flat RGB still makes hatch look subtler on TV.

## Files involved

- `runtime/src/gfx/banding_dither.h` — soft-cloud PS rewrite and env knobs
- `runtime/src/gfx/vulkan/shaders.cpp` — rewrite call + `packBase` + log kind
- `runtime/src/gfx/vulkan/draw.cpp` — optional draw-target log
- `tools/scripting/probes/cloud69/cloud69_*.py` — repro and isolation
- Look crops: `.tmp/game-verify/cloud69/look/`
- GLSL dump: `/tmp/nsmbu-recomp/cloud69_soft_ps.glsl` (when dump env is set)
- This page: keep the trial log current after every TV check

## Related

- GitHub: <https://github.com/nsmbu-recomp/nsmbu-recomp/issues/69>
- Internal resolution presets: [internal-resolution.md](../features/internal-resolution.md)
- Cemu pack notes: [cemu.md](../modding/cemu.md)
