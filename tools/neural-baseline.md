# Neural refinement — stage 1: baseline and specification

This document freezes the reference that every later candidate of the built-in neural network is compared with. It covers the network contract, the training data, the performance reference and the acceptance protocol. It changes no runtime behavior.

## Frozen version

- Source: commit `6454f46` (`feat: denoise the wet road reflection`), the code of local package 4.3.0-7.
- Weights: `tools/neural-baseline-manifest.json` lists the SHA-256 of every `shaders/*_weights.hlsl`. `tests/baseline_manifest_test.py` fails when a weight file changes without the manifest. A candidate that replaces weights must regenerate the manifest with `python3 tools/baseline_manifest.py` in its own change, so the baseline stays reproducible from git history.
- Scope: the built-in path (`Built-in neural rendering` in the README). The external `NeuralFX/RDNA2` runtime path is outside this plan.

## Network contract

The appearance stage runs once per frame in `raytracing` mode, before the color pass.

| | Value |
| --- | --- |
| Color input | Scene color before effects, linear, clamped to 0–1 |
| Local context | Luma of the pixel and of its four neighbors |
| Geometry input | With depth: surface slope (normal y) and Schlick term of the view angle; without depth: zero |
| Weather input | Probabilities of sunny, overcast, rain and night from the weather network (used by ray tracing, not by the appearance network) |
| Networks | Material classifier (8 inputs, 4 scores), physical decoder (8 inputs: diffuse gain, specular light, texture), detail sampler, temporal history gate |
| Output | RGB residual clamped to −0.06…+0.10, stabilized by history, background skipped |
| Composition | `color + residual × neural_strength`, default `neural_strength=0.50` |
| Bypass | `neural_strength=0` leaves the frame unchanged and clears history |

A candidate keeps the composition, the bypass and the residual form, so the baseline can always be reproduced by switching weights.

## Training data

`python3 tools/capture_inventory.py <capture folders> --labels <labels file>` groups captures into game sessions (a gap of more than 30 minutes starts a new session) and counts the weather labels.

| Session (UTC) | Frames | Labels | Available as |
| --- | --- | --- | --- |
| 2026-12-22 13:51 | 91 | sunny 87, menu 4 | converted NPZ only |
| 2026-12-22 19:06 | 16 | overcast 11, rain 3, menu 2 | converted NPZ only |
| 2026-12-22 20:11 | 63 | rain 37, night 11, overcast 3, sunny 4, skipped 8 | raw captures and NPZ |
| 2026-12-22 23:46 | 100 | not labeled | raw captures only |

Findings:

- All frames are ETS2. There is no ATS frame, so no claim about ATS can be validated yet.
- The baseline split kept every fifth frame for validation, so neighbouring frames of the same session landed on both sides and validation scores were optimistic. Stage 2 replaces it with a split by session.
- Proposed test set: the 23:46 session, which is the only one from a different route and truck, labeled before use. Its frames must not be used for training.
- Night, overcast and ATS are under-represented. New captures, if needed, come from a separate development build and never from the plugin package.

## Performance reference

`python3 tools/session_perf.py <neuralfx.log>` summarizes each game session from the plugin log, skipping loading windows (a frame above one second).

| Session | Windows | FPS | P50 ms | P95 ms | P99 ms | 1% low FPS | GPU plugin ms |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 4.3.0-7, 2026-12-22, clean | 62 | 59.1 | 16.67 | 17.38 | 21.38 | 28.5 | 6.03 |
| 4.3.0-7, 2026-12-22, CPU busy | 45 | 47.7 | 19.27 | 31.43 | 36.22 | 23.0 | 6.30 |

RX 6600, Proton, ETS2 at 133% render scale, 1920x1080 output, vertical sync on. The second session ran while a training job used the CPU and is not a reference. The GPU figure covers the whole plugin; the log has no per-stage timing, so the cost of the appearance stage alone is unknown. The plan's incremental budget (P95 ≤ 3 ms, ≤ 256 MiB) needs a per-stage measurement before stage 3.

## Acceptance protocol

- Realism: blind A/B on pairs of the same frame, baseline and candidate in random order, judged on materials, light, shadows, reflections, texture and artifacts. `python3 tools/ab_preference.py <candidate wins> <votes>` gives the 95% Wilson interval. The candidate wins only with at least 20 votes and the whole interval above 50%; an interval below 50% keeps the baseline; anything else is undecided.
- Content: text, signs, HUD, silhouettes and vehicles must stay readable and in place; a candidate that changes them is rejected regardless of preference.
- Temporal: no new flicker on still regions and no smearing on disocclusions over a long drive.
- Performance: same route, weather, time of day and settings for baseline and candidate; P95 and 1% lows from `session_perf.py`, with no other heavy process running.
- Blocking: NaN or Inf, deformed HUD, VRAM growth, broken bypass or any regression in the existing tests.

## Stage 2: split by session and frame checks

- `tools/scene_split.py` and `tools/capture_dataset.py` split by game session: the last fifth of each session is validation, the frames up to 60 seconds before it are skipped, and test sessions are never used for training or validation.
- Current split of the 270 converted frames: 124 training, 34 validation, 100 test (the 4.3.0-7 session, another route and truck) and 12 skipped. `splits.json` in the output folder lists the frames of each part.
- `tools/frame_checks.py`: all 258 kept frames have color, labels, slope and facing aligned, finite and in range.
- GPU training: PyTorch 2.15 with ROCm runs on the RX 6600 only with `HSA_OVERRIDE_GFX_VERSION=10.3.0` in the environment of the training command (gfx1032 is treated as gfx1030); without it every kernel fails with `hipErrorInvalidImage`. A 2048x2048 matrix product takes 2.1 ms, and convolution with gradients works.

## Stage 3, first increment: photos as appearance statistics (not accepted)

Data (development only, never packaged; under `build/photo-data/curated`):
- Each photo was reviewed by eye on numbered contact sheets (`tools/photo_curation.py`), with the verdict and reason recorded in a decisions file. Licenses: CC0, public domain or CC BY only.
- Road photos: 302 of 893 accepted. Each is tagged with its weather: 272 dry, 16 snow, 7 wet, 3 fog, 3 dusk, 1 night. Wet roads: 20 of 72. Truck cabins: 17 of 62, not used yet (the converted frames do not separate the cabin from the rest).
- `tools/photo_reference.py` splits the photos 70/15/15 by a hash of the name. Validation and test photos are never used for training. Sunny and overcast game frames use dry photos, rain frames use wet photos, and other conditions are left out.
- The frame split from stage 2 is unchanged. The test session was not used.

Model and losses (`tools/refine_*.py`, `tools/train_refine.py`):
- One-step residual network: color, material, slope and facing in; residual and confidence out. Strength 0 returns the frame exactly.
- Appearance loss: sliced distance between the output and the photos, per region (asphalt, vegetation, sky), on exposure-free features (log chromaticity, saturation, local contrast at two scales), measured inside each region only. No photo is ever a pixel target.
- Structure is kept by a local correlation loss and a coarse tone loss.

Results on the 20 validation frames (17 dry, 3 rain), 3000 steps, about 5 minutes each on the RX 6600:

| run | change | gap closed | finding |
|---|---|---|---|
| 1 | border loss off | 12% (no geometry 7%, single scale 15%) | blue and orange halos at sky borders; rejected |
| 2 | border loss at every material border, weight 4 | 2% | network collapses to identity |
| 3 | border loss at sky borders only, weight 1 | 2% | still collapses |
| 4 | appearance measured inside regions only | 7% | no visible halo; in rain the sky turns cream (too few wet photos) |
| 5 | run 4 with appearance weight 4 | 10% | mean change 0.6%; looks like color grading, not a photo |
| 6 | run 5 plus 2 photos from the user (1 dry, 1 wet); 3 cabin shots kept aside because the region labeler reads the dashboard as asphalt | 13% | mean change 0.4%; still looks like grading; halo ratio up to 24 on average |

Bug fixed with a test: the structure loss returned NaN gradients on clipped white or black pixels.

Limits:
- Color and local contrast statistics teach tone, not materials or photographic light. Dry asphalt and vegetation barely change.
- The halo ratio (change next to the sky over change far from it) still reads 7 to 11. Part of that comes from the sky label being one pixel off at half resolution, so the metric needs pixel-exact labels before it can gate a candidate.
- Not validated: HLSL port, cost on the RX 6600 in game, temporal stability and the blind A/B test. No candidate replaces the shipped network.

## Open decisions

1. Data for aligned training pairs: the game provides color and depth only, without a high-fidelity reference, albedo or lighting. Options are a controlled renderer with road scenes, unaligned photographs used only as an appearance objective, or both.
2. Training hardware: solved in stage 2 (see above). Training on the gaming PC still needs agreed time slots.
3. HUD protection: the plugin receives the frame with the HUD already drawn, so a HUD mask would have to be estimated.
4. Per-stage GPU timing: required to check the incremental budget.
