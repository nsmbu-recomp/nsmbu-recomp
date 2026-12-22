# Issue 69 soft-cloud hatch above 720p

Working notes for [issue #69](https://github.com/nsmbu-recomp/nsmbu-recomp/issues/69).
This page explains the UV-locked hatch on soft course clouds above native 720p.
It logs every isolation, filter, and present trial that was actually booted.
It is not player steps.
The host fix keeps the 48x48 cloud lighting map at guest scale.
GitHub issue #69 stays open until a published release cites that fix.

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
Product constraint from the user: fix scale and sampling.
Do not ship dither or blur cosmetics that only hide banding.
The hatch is absent at native 720p.

## Repro

Session name: `cloud69`.
Pack: `1-1` (Acorn Plains Way), area 2 (`course2.bin`), entrance 0.
Pose: `(472, -608, 3000)` from the 2026-12-16 debug dump.
Form: P-Acorn (`p-squirrel`).

The remaining script is `tools/scripting/probes/cloud69/cloud_banding_69.py`.
It boots 1440p, opens that course, teleports to the pose, writes `.tmp/game-verify/cloud69/cloud69.png`, and leaves the session open.

```bash
nsmbu-agent py -s cloud69 probes/cloud69/cloud_banding_69.py
```

Quit with `nsmbu-agent -s cloud69 session stop`.
Do not `pkill` the game binary.

Focus crop (relative): BR `(0.55, 0.45, 0.95, 0.92)`, soft body inside BR `(0.45, 0.35, 0.90, 0.80)`.
Look outputs from earlier trials live under `.tmp/game-verify/cloud69/look/`.

Operational rules that burned time when skipped:

- Clear `nsmbu/sessions/cloud69/shadercache` after shader rewrite changes (close the game first).
- A stale game can keep the old binary mapped (`Text file busy` on relaunch) even when the scripting URL is gone.
- `session.screenshot()` writes asynchronously.
  A copy taken right after the call can race the next frame and deliver the previous boot's image.
- Capture at guest frame 2400 or later.
  The boot save-select card holds a static frame until about frame 1500.
- Do not skip that card with a frame-change gate.
  Boot transitions change at once, so that gate keeps the card frame.
- Prefer medium magenta `vec4(0.55, 0, 0.55, 1)` for paint probes.
  Full `1.0` / 255 is too harsh on the TV.
- A leftover Cemu "Banding Fix" mod in `nsmbu/sessions/cloud69/mods/` adds UV dither noise on top of the vanilla look.

## What already shipped for related #69 work

These landed on main and are separate from the remaining UV hatch:

- Scaled 8-bit color RT promotion to 16-bit (`gfx/tv_color_depth.h`, Vulkan/Metal surfaces).
- Latte RESINFO returns guest size via `textureSize / uf_texNScale` for scaled RTs.
- CompatPadding writes `offset_fragCoordScale` into `.zw`.
- Vulkan `fragCoordScale.xy` uses host pixels so guest dither is not remapped onto the 720p grid.
- Cemu Scaling AA tap scale for pack `50e29e8929cea348`.
- Present-path `nsmbuDeband` (Vulkan/Metal) for other banding cases.

Cemu Graphics pack `overwriteFormat` does not apply through the host pack adapter.
Shader replacements still work when the pack parses.
Cemu NegativeLOD "simulate Wii U" for this class of BC mip issue is about `+2 * log2(resScale)` LOD bias.

v0.13.2 changelog text said cloud shadows stay smooth above 720p.
On 2026-12-17 the user said the above-720p hatch was still present.
Do not cite #69 as fixed until the user confirms the hatch is gone on TV.

## Correct pack (confirmed on TV)

| Pack base | What it is |
| --- | --- |
| `0cb14f0a62ebc460` | Soft cloud + sky BC atlas painter (guest PS around `49A73D00`) |
| `2802e519ac163806` | HUD icons only (lives / timer). Cemu RemoveHUD zeros its alpha |
| `50e29e8929cea348` | Cemu Scaling Anti-Aliasing fullscreen pass |

Medium magenta paint on `0cb14f0a` turns the soft clouds purple and removes the hatch.
Shape becomes a filled circle because the paint replaces textured alpha.
The same paint on `2802` only hits HUD icons.
An earlier soft-ROI magenta bisect that blamed `2802` was a false positive (HUD / crop overlap).

### Soft-cloud draw facts (logged)

On a 4K boot (`resScale=3`):

```text
[gfx] soft-cloud draw target 3840x2160 guest 1280x720 sx=3.000 sy=3.000 scale=3.000 fmt=1A
```

The soft-cloud pass draws to a fully scaled TV-sized RGBA8 target (`sx=resScale`).
Format promotion for that 1280x720 guest surface at scale 3 is active.
The BC atlas unit stays unscaled (`512x256`, mips, `sx=1`).

### Soft-cloud PS structure (from GLSL dump)

Dump path when `NSMBU_CLOUD69_DUMP=1`: `/tmp/nsmbu-recomp/cloud69_soft_ps.glsl`.

1. Sample **PS1** at `passParameterSem4.xy` for `.xw` warp values.
2. Sample **PS2** at `passParameterSem5.xy` (lighting / modulate).
3. Rebuild PS0 UV: center PS1, multiply by `uf_remappedPS[0/1]`, `* 255`, divide by `RESINFO(PS0)`, add `passParameterSem3`.
4. Sample **PS0** BC atlas at the rebuilt UV.
5. Combine atlas with uniforms + PS2, lerp with `passParameterSem1`, export color + `passPixelColor1`.

Atlas UV is not a raw interpolator.
`texture(PS0, rebuiltUv)` depends on a prior texture sample (PS1).
`dFdx(rebuiltUv)` is still the true total footprint, including the PS1 warp.
`textureGrad` from `passParameterSem3` misses that warp contribution.

## Env knobs (rewrite-time)

Read in `runtime/src/gfx/banding_dither.h` when the soft-cloud PS is rewritten.
Clear shadercache and rebuild after changing the rewrite body.
Env alone is enough when only the value changes if the binary already reads that env.

| Env | Effect |
| --- | --- |
| `NSMBU_CLOUD69_DISABLE=1` | Skip soft-cloud LOD rewrite (baseline) |
| `NSMBU_CLOUD69_BIAS_MUL` | Multiplier on `log2(resScale)` for mip bias |
| `NSMBU_CLOUD69_TAP` | Atlas-space box step in texels (box modes only) |
| `NSMBU_CLOUD69_BLUR_MODE` | Isolation modes: `bias`, `grad`, `rgb`, `alpha`, `rgba`, `ps1`, `ps1rgb` |
| `NSMBU_CLOUD69_DUMP=1` | Write rewritten GLSL to `/tmp/nsmbu-recomp/cloud69_soft_ps.glsl` |
| `NSMBU_CLOUD69_FLAT_RGB=1` | Flat pale RGB, keep sampled alpha, flat PS2 to `1` |
| `NSMBU_CLOUD69_PROBE_HASH` | Comma-separated pack bases, medium magenta paint |
| `NSMBU_CLOUD69_PROBE_PS=1` | Magenta every PS except HUD/AA |
| `NSMBU_CLOUD69_SHOW` | Stage probes on the feature branch: `ps0`, `ps0a`, `ps1`, `ps2`, `uv`, `nops1`, `lodcmp` |
| `NSMBU_CLOUD69_TEXVIZ=0\|1\|2` | Earlier PS0 / PS1 / PS2 viz dumps |
| `NSMBU_OUTPUT_DITHER=0` | Disable present-path output dither on the feature branch |

Cloud-lod log line:

```text
[vulkan] pixel shader 49A73D00 pack 0CB14F0A62EBC460: cloud banding rewrite (#69) cloud-lod res=3 bias=... tap=... mode=...
```

## Chronological trial log

Each entry is something that was actually booted and checked on the TV or in look crops.
"Why" is the hypothesis at the time.
"Result" is what the TV or crop showed.

### Phase A: prove the defect is >720p sampling, not mesh art

| # | Trial | Why | Result |
| --- | --- | --- | --- |
| A1 | Lookbook 720 vs 1440 side-by-sides | Confirm which region is broken | Soft body hatch only above 720p, BR soft midtones |
| A2 | Native 720 vs Lanczos-downscaled 1440 | See if 1440 down to 720 matches native | Soft midtones close (MAE ~0.7-0.9). Horizontal blue strips in both, so those strips are art |
| A3 | Forced `textureLod(..., 3)` on soft path | Prove the sample path is live | Image changed. Thick sky strips remained (art, not the hatch) |
| A4 | User TV check at pose GOAL | Confirm the BR soft cloud is the #69 target | Confirmed: hatch absent at 720p, present at higher Internal resolution |
| A5 | Native 720p BR crop vs Lanczos 1440 to 720 | Same check with a tighter crop | MAE about 0.88. Horizontal blue strips in both |

### Phase B: find which pixel shader paints the soft hatch

| # | Trial | Why | Result |
| --- | --- | --- | --- |
| B1 | Magenta every PS except AA | Soft ROI must go magenta if some PS paints it | Soft ROI went magenta |
| B2 | Hash bisect including pack `2802e519` | Soft-ROI magenta metric pointed at near-fullscreen composite | Soft ROI looked magenta. Wrong conclusion (HUD / crop overlap) |
| B3 | Area-sample rewrite on pack `2802` | Believed composite was the hatch writer | Log said applied. Hatch unchanged |
| B4 | Magenta `2802` alone on TV (medium magenta) | Direct user check | HUD icons only. Clouds unchanged |
| B5 | Soft bisect excluding HUD/AA | Re-find the soft painter | Winner `0cb14f0a62ebc460` |
| B6 | Magenta `0cb14f0a` on TV | Confirm soft body, not only sky band | Soft clouds purple, hatch gone, shape = filled circles |
| B7 | User asked if paint was sky-band only | Avoid another false pack | Rejected: user confirmed the cloud itself went purple |
| B8 | AA scale on vs passthrough A/B (`50e29e89`) | Rule out Scaling AA as hatch source | Hatch unchanged (soft ROI MAE ~0.126) |

Lesson from Phase B: trust TV paint for pack identity.
Soft-ROI magenta metrics can false-hit HUD that overlaps the crop.

### Phase C: dead rewrite shapes and process failures

| # | Trial | Why | Result |
| --- | --- | --- | --- |
| C1 | LOD bias from `log2(fragCoordScale.z)` | Use draw-target scale as bias | No-op on an unscaled target (`.z` stayed <=1). Later logs showed the soft-cloud pass is scaled. Bake bias from global `res_scale` at rewrite time |
| C2 | Isotropic `textureGrad` with `foot = resScale^2` on rebuilt UV | Force coarser atlas footprint | Hatch unchanged |
| C3 | Mid-expression GLSL insert | Quick helper injection | Syntax error. Soft clouds vanished (bright ~2k vs ~200k) |
| C4 | UV / output dither cosmetics (Cemu Banding Fix style) | Hide steps | Rejected for product at that time |
| C5 | Stale shadercache / wrong binary still running | N/A | Consecutive shots looked identical despite rebuilds |
| C6 | Orphan `nsmbu` still mapping `build/debug/nsmbu` | Session URL gone but process alive | `OSError: Text file busy` on relaunch until that PID exited |
| C7 | Latte RESINFO guest size vs host `textureSize` | Soft-cloud UV rebuild divides by RESINFO | Atlas `sx=1`, so guest-size RESINFO is a no-op on that unit. Not the hatch |

### Phase D: mip bias and atlas box filters (shape preserved)

Rewrite lives in `runtime/src/gfx/banding_dither.h` (`rewrite_cloud_lod`).
Goal: clear hatch without mush or "bunch of circles".

| # | Trial | Why | Result |
| --- | --- | --- | --- |
| D1 | Mip bias `4 * log2(resScale)` (about +4 at 2x) | Stronger than Cemu to kill BC hatch | Shape OK, looks low-resolution / mushy ("low resolution" on TV) |
| D2 | Mip bias `2 * log2(resScale)` (Cemu NegativeLOD amount) | Match Cemu simulate-Wii-U bias | Sharpness OK. First read: hatch remains. Later cold-cache re-run treated this as a stale-cache risk |
| D3 | Bias `2 * log2` + 2x2 atlas box (`tap = scale`) | Add spatial filter on top of mild bias | Hatch remains |
| D4 | Bias `2 * log2` + 4x4 full-RGBA atlas box (`tap = 4 * scale`) | Wider box | First read: hatch a bit more subtle at 4K, still visible. Re-run G4: dots gone, dark circular smear |
| D5 | Bias `2 * log2` + 4x4 full-RGBA box (`tap = 8 * scale`) | Even wider | Too wide. Dark circular smear |
| D6 | Also boot/check at 4K (`resScale=3`), not only 1440 | User request. Hatch easier to see | Same conclusions |
| D7 | `NSMBU_CLOUD69_DISABLE=1` baseline at 4K | Separate filter artifacts from baseline | Hatch and dark soft midtones still present |

User TV confirmations in this phase:

- Strong bias: "back but low resolution".
- Milder bias: "resolution back, banding remains".
- Bias + wide full-RGBA box: "banding a bit more subtle, still slightly there at 4K".
  Dark middle circle still there.

### Phase E: isolation of which channels carry the hatch

| # | Trial | Why | Result |
| --- | --- | --- | --- |
| E1 | Flat PS0 RGB, keep alpha | If hatch vanishes, it lives in atlas RGB | Hatch more subtle. Clouds look like pale blobs |
| E2 | Flat PS0 RGB + flat PS2 `vec4(1)` | Kill lighting re-hatch from PS2 | Clouds look like a "bunch of circles". Isolation only |
| E3 | Bias + 4x4 RGB-only box, sharp center alpha (`tap = 4 * scale`) | Blur hatch in RGB without smearing silhouette alpha | Soft silhouette OK. Hatch still clearly visible at 4K |
| E4 | Same RGB-only box with `tap = 48` at 4K | Huge atlas blur if hatch is fine RGB noise | Hatch still visible. Soft high-pass metric barely moved (~0.23 to ~0.21) |
| E5 | Bias + alpha-only box (`BLUR_MODE=alpha`, `tap=48`) | Test hatch-in-alpha hypothesis | Hatch still visible. Metric worse (~0.28) |

Reading of Phase E:

Some hatch contrast lives in atlas RGB (flat RGB made it subtler).
Wide RGB blur did not clear what remained, so the residual is not fine atlas RGB noise that a box averages out.
Alpha-only blur did not help.
Full-RGBA wide box and flat PS2 both destroy the animated soft silhouette (circles / smear).
Phase G later re-read the wide RGBA box on a cold cache and found that the box does kill the hatch, with a smear.

### Phase F: PS1 UV-warp path and textureGrad from varyings

After dumping rewritten GLSL, the UV rebuild from PS1 became explicit.

| # | Trial | Why | Result |
| --- | --- | --- | --- |
| F1 | Dump soft PS (`NSMBU_CLOUD69_DUMP=1`) | See every `texture()` and UV rebuild | Confirmed PS1, then `*255/RESINFO`, then sem3 rebuild before PS0 |
| F2 | PS1 warp filter only (`BLUR_MODE=ps1`, `tap=12`) | Hatch may be quantized UV offsets from sharp PS1 | Hatch still visible. Metric worse (~0.37) |
| F3 | `textureGrad` from `passParameterSem3.xy` + `exp2(2*log2(scale))` (`BLUR_MODE=grad`) | Restore interpolator LOD footprint, then apply Cemu-like bias | Hatch still visible at 4K. Bright pixel count jumped (~340k to ~520k) |
| F4 | Same grad path with `BIAS_MUL=1` (`bias=log2(scale)` about 1.58 at 4K) | With real grads, `2*log2` may overshoot. `log2` should match 720p LOD | Hatch still visible. Default grad mode later rendered vertical streaks at 4K |

Reading of Phase F:

Filtering PS1 alone did not clear the hatch.
`textureGrad` from `passParameterSem3` plus either Cemu-like or `log2(scale)` bias still left the hatch in contrast crops.
PS2 shared the PS0 atlas helper in `grad` mode (sem3 grads for both).
Phase G later showed that implicit LOD on the rebuilt UV is the true footprint, including the warp.

### Phase G: locate the hatch source and bias the LOD (2026-12-18)

`NSMBU_CLOUD69_SHOW` stage probes were added on branch `fix/issue-69-cloud-banding`.
Doubtful Phase D/E trials were re-run on a cold shadercache with stable screenshots.

| # | Trial | Why | Result |
| --- | --- | --- | --- |
| G1 | `SHOW=ps0` / `ps2` / `ps1` at 4K | Which sampled texture carries the dot lattice? | PS0 atlas and PS2 lighting render smooth at viewable contrast. PS1 is a smooth warp map |
| G2 | `SHOW=nops1` (PS1 warp zeroed) at 4K | Warp-quantization hypothesis | Dashes/diamond hatch unchanged, so the hatch is not the PS1 warp |
| G3 | `SHOW=lodcmp` (implicit LOD vs `textureLod 0`, 8x amplified) | Mip-0 content vs derivative noise | Sides similar, so the hatch is not implicit-LOD noise |
| G4 | `BLUR_MODE=rgba TAP=12` at 4K (re-run of D4) | Trust-but-verify "hatch remains" | Dots gone, dark circular smear. The box does kill the hatch. The Phase D/E "remains" reads were stale-cache / stale-screenshot artifacts |
| G5 | `BLUR_MODE=bias BIAS_MUL=1` (plain `texture(t, uv, log2(resScale))`) at 4K | Console-faithful LOD: at scale `s` the screen footprint per texel shrinks by `s`, so host LOD sits `log2(s)` below the console 720p LOD and exposes mip-0 atlas grain | Hatch gone, shape and sharpness preserved. Cloud-body hp_std 2.28 vs stock 5.94 and 720p truth 2.73 |
| G6 | 720p stock reference boot + crop stack (720p truth / 4K stock / 4K fixed) | Ground truth for the look | Fixed 4K matches the 720p console character |
| G7 | Session mod `nsmbu-graphics-banding` | Magenta bodies still carried fine speckle | The Cemu "Banding Fix" replacement on hash `8d638f35cebd14dc` subtracts `lineRand(gl_FragCoord.xy)*0.0075` from UV. That noise added most of the hatch energy in Phases D-G (stock 3x hp_std 5.8 with the mod vs 3.35 vanilla). Files moved to `.tmp/game-verify/cloud69/mod-backup/` |
| G8 | Fail-capable A/B at guest frame 2400 | Need a check that can fail | 2026-12-18: hatch hp_std base 1.628, fix 1.293, 720p truth 1.295. PASS on that metric. User TV confirm still required |

Reading of Phase G:

The hatch is mip-0 atlas detail (BC3 grain the atlas carries at full resolution), amplified by the lighting uniforms.
At 720p the console samples about `log2(resScale)` mips coarser, which averages that grain away.
Above 720p the finer screen footprint sharpens the mip choice and the grain becomes the UV-locked dot hatch.
Plain `texture(..., bias)` with `bias = log2(resScale)` reproduces the console mip choice at every pixel.
This work is on `fix/issue-69-cloud-banding` (`99317321`).
It is not on this `main` checkout.

Vanilla calibration at the GOAL camera after the mod was removed: stock 3x hp_std 3.35, fixed 3x 2.31, 720p truth 2.0-2.7.
The fixed frame was visually smooth.
The stock frame showed the dimple/stripe hatch.

### Phase H: remaining stripe after LOD bias, then present dither (2026-12-18)

After the bias path was live (`cloud-lod res=3 bias=1.58496 mode=bias`), a remaining stripe was measured at the same pixels as a user crop.

| # | Trial | Why | Result |
| --- | --- | --- | --- |
| H1 | `fract(color*255)` probe on the shader output | See if the painter still writes stepped values | Shader output field was continuous. Texture knots were smoothed by the shader math |
| H2 | 16-bit scan dump of the promoted RT | Separate painter output from 8-bit present | Soft-cloud draw target was full 3840x2160. The remaining stripe was output quantization, not a low-res intermediate |
| H3 | Frame-matched columns: 720p truth vs 4K | Same 8-bit levels at both scales? | Both used the same staircase (about 161-168). 720p plateaus were about 5 px. 4K plateaus reached 10-38 px with hard edges |
| H4 | User choice: output dither at present | Hide 8-bit plateaus at host resolution | Implemented on the feature branch in Vulkan `present.cpp`, `present_trim.cpp`, Metal `display.mm`, and Vulkan capture. `NSMBU_OUTPUT_DITHER=0` disables it |
| H5 | cloud69 check with dither on, `resScale=3` | Confirm hatch metric still passes | hp_std base 1.889 to fix 1.441, 720p truth 1.658, `mode=bias`, swap dither active (`plateau_p90=4`, `noise_frac=0.034`) |
| H6 | User report of a "weird pattern" at higher resolution | Recheck after dither | Both attachments were byte-identical (md5 starts `5e44d67d`, 559x735). Only the reference image arrived |
| H7 | Register that reference against live 4K `userview.png` | Find the photographed spot | Reference is a dithered capture of the coin arc over big soft clouds in 1-1 area 2, not the GOAL vantage. Coin-blob anchoring failed. Scale-aware template match found only weak correlation (normalized SSD about 1.122, NCC about 0.44) |
| H8 | 40x high-pass of the reference | Look for a periodic hatch | Fine woven texture on cloud faces. Autocorrelation found no 4-60 px periodicity |

Reading of Phase H:

LOD bias addresses the mip-0 atlas grain.
A later stripe at 4K matched 720p 8-bit levels with wider plateaus.
The user then chose present-path output dither for that 8-bit banding.
That dither is a display cosmetic.
It lives on `fix/issue-69-cloud-banding`, not on this `main` checkout.
The later "weird pattern" report is still open because the pattern image itself never arrived.

## Summary table (filters that preserved shape)

| Approach | Hatch | Side effects |
| --- | --- | --- |
| Bias `log2(scale)` only (plain `texture`) | Gone on cold-cache 4K crops | Matches 720p look. Feature branch default |
| Bias `2*log2` only | D2 read "remains" | Likely stale-cache misread, see Phase G4 |
| Bias `4*log2` only | Reduced / mush hides detail | Low-res look |
| Bias + mild RGBA box | Slightly more subtle on first read | Still there on first read |
| Bias + wide RGBA box | D4 first read "slightly more subtle". Re-run G4: gone | Dark circular smear |
| Bias + RGB-only box (even `tap=48`) | Remains | Silhouette OK |
| Bias + alpha-only box | Remains | none recorded |
| PS1 filter only | Remains | Metric worse |
| Grad from sem3 + bias | Remains. Vertical streaks at 4K | Wrong footprint (misses warp) |
| Flat RGB / flat PS2 | Subtler / gone contrast | Broken look (blobs / circles) |
| Magenta paint on `0cb14f0a` | Gone | Filled circles (not a fix) |
| Magenta / area-sample on `2802` | Unchanged | HUD only |
| AA on vs off | Unchanged | none recorded |
| `DISABLE=1` | Present | Baseline dark circle also present |
| Present output dither | Softens 8-bit plateaus | Display noise. Feature branch only |

## User TV confirmations (chronological)

1. Images that looked identical: stale shadercache or wrong binary still running.
2. Magenta on wrong layer (HUD): icons changed, clouds did not.
3. Magenta on `0cb14f0a`: clouds purple, hatch gone, shape became full circles (not animated soft silhouette).
4. Strong bias (`BIAS_MUL` about 4): resolution back but look "low resolution".
5. Milder bias (`BIAS_MUL=2`): sharpness OK, hatch remains.
6. Also spawn / check at 4K (`resScale=3`), not only 1440.
7. Bias + wide full-RGBA box: hatch a bit more subtle at 4K, still there.
   Dark middle circle still there.
8. Flat RGB isolation: hatch subtler, look broken (bunch of circles).
9. `DISABLE=1` baseline: hatch and dark middle circle both still present.
   The dark circle is not introduced only by the box filter.
10. Work stopped on further filter passes to expand this document (2026-12-17).
11. Later cold-cache 4K crops: bias `log2(resScale)` made the hatch gone and kept shape.
12. User chose present output dither for remaining 8-bit plateaus.
13. User still asked about a weird pattern at higher resolution.
    The pattern attachment was a duplicate of the reference image.

## Cause and host fix

The hatch pack is `0x9e3673a571c9d4a2`.
The soft-cloud pack is `0xcb14f0a62ebc460`.
Soft-cloud PS2 samples a GPU-written 48x48 lighting buffer, format `816`, one mip.
The lighting pass nearest-samples a 48x48 source.
Above 720p the host used to scale that lighting render target with Internal resolution.
The nearest source stayed 48x48, so the scaled buffer was a nearest replicate of the 720p map.
Cloud bilinear sampling of that plateaued buffer showed the UV-locked 48-grid hatch.

`gfx::surface_policy::cloud_light_map` keeps a 48x48 single-mip R11G11B10 color target at guest scale.
Vulkan `target_scale` and Metal `target_scale` return `1.0f` when that policy matches.
`runtime/test/surface_policy_test.cpp` checks formats `0x816`, `0x815`, and `0x16` at 48x48.
The same test rejects depth, extra mips, compressed formats, `0x81a`, 64x64, and 1280x720.

## Current code state

This checkout is `main`.
The claimed hatch fix is the 48x48 guest-scale policy.
Investigation dumps, always-on cloud logs, and hatch-pack rewrites are not in this tree.

`runtime/src/gfx/banding_dither.h` still wants:

- `0cb14f0a62ebc460` for the older soft-cloud rewrite
- `50e29e8929cea348` for AA tap scale
- Probe magenta via env (skips HUD pack `2802` and AA)

That older rewrite is not the claimed hatch fix.
Default `BLUR_MODE` on `main` is still `grad`.
`shaders.cpp` stores `shader.packBase` and logs `cloud-lod` with `bias=`, `tap=`, and `mode=`.
`draw.cpp` one-shot logs soft-cloud draw target size when `packBase == 0cb14f0a...`.

Branch `fix/issue-69-cloud-banding` (`99317321`, pushed to origin) carries a later rewrite and present-path output dither.
That branch is not merged to `main`.
`host_shader::rewrite` applies the older GLSL and MSL helpers on both backends.
This machine did not boot Metal.

## Open questions

1. Whether the dark circular midtone is intentional soft-cloud shading or a separate high-res artifact (`DISABLE=1` still shows it).
2. Metal: the guest-scale policy is in `metal_surfaces.mm`, and this machine did not boot Metal.
3. Whether the older "hatch remains" rows for bias/box trials (Phases D-F) were all stale-cache reads.
   Phase G4/G5 reproduced two of them as fixed.
4. Whether present output dither is acceptable after the earlier "no dither cosmetics" constraint, given the later user choice in Phase H.
5. What the later "weird pattern" looks like.
   The pattern image was never received.
6. GitHub issue #69 stays open until a published release cites the guest-scale fix.

## Files involved

- `runtime/src/gfx/surface_policy.h`: `cloud_light_map` guest-scale policy
- `runtime/src/gfx/vulkan/surfaces.cpp`: Vulkan `target_scale` uses that policy
- `runtime/src/gfx/metal/metal_surfaces.mm`: Metal `target_scale` uses that policy
- `runtime/test/surface_policy_test.cpp`: host checks for the 48x48 lighting map
- `runtime/src/gfx/banding_dither.h`: older soft-cloud PS rewrite and env knobs
- `runtime/src/gfx/vulkan/shaders.cpp`: rewrite call, `packBase`, log kind
- `runtime/src/gfx/vulkan/draw.cpp`: optional draw-target log
- `tools/scripting/probes/cloud69/cloud_banding_69.py`: the remaining repro script
- Look crops: `.tmp/game-verify/cloud69/look/`
- GLSL dump: `/tmp/nsmbu-recomp/cloud69_soft_ps.glsl` (when dump env is set)
- Feature-branch present dither: `runtime/src/gfx/vulkan/present.cpp`, `present_trim.cpp`, `runtime/src/gfx/metal/display.mm`
- This page: keep the trial log current after every TV check

## Related

- GitHub: <https://github.com/nsmbu-recomp/nsmbu-recomp/issues/69>
- Internal resolution presets: [internal-resolution.md](../features/internal-resolution.md)
- Cemu pack notes: [cemu.md](../modding/cemu.md)
- Later rewrite and dither: branch `fix/issue-69-cloud-banding`
