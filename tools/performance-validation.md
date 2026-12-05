# FSR performance validation (phase 7)

The plugin measures its own cost while the game runs. Nothing needs to be typed in the game.

## What is logged

- `Perf window`, every 1200 presented frames (about 20 s at 60 fps): frames, average fps, mean, P50, P95, P99 and maximum frametime in ms, `low1_fps` (the fps of the worst 1% of frames), the `upscale_mode` and `upscale_quality` read from the ini, the output size and `vram_mb` (the adapter's local video memory in use, `unavailable` when the driver does not report it). It is logged in every mode, including `off`.
- `Upscale: session active ... render=WxH output=WxH`: the render size the game used when the session opened.
- `Upscale cpu_cost`, every 600 upscaled frames: mean and maximum CPU time in ms of the whole FSR path (inputs, reactive mask, the D3D12 dispatch and its wait, and the blit).

## Limits of the numbers

- The FSR passes run on a D3D12 device, so a D3D11 timestamp cannot see them. `cpu_cost` is the wall time the game's render thread spends in the FSR path, which includes the wait for the D3D12 work; it is the cost the frame actually pays, and the interoperability cost is part of it. It is not a pure GPU time.
- The extra latency is not measured end to end. `cpu_cost` is its upper bound for the render thread.
- A frametime window that contains a menu, a loading screen or a capture burst is contaminated. The first window of every session is skipped by the report.

## Comparative goals, fixed before the benchmarks

No absolute fps threshold is used. For the same game, map, time, weather, route, driver, Proton version and output size:

1. With `auto` and a profile whose render is smaller than the output, average fps is not lower than `off` at the native render size.
2. P95 and P99 frametime with `auto` are not higher than with `off` at the native render size.
3. `low1_fps` with `auto` is not lower than with `off` at the native render size.
4. `vram_mb` with `auto` is reported next to `off`; the difference is documented and no limit is set.
5. `Upscale summary` has `failed=0`, `contract_invalid=0`, `backend_invalid=0` and no `not_replaced` growth, with no crash or device lost.

A scenario that misses a goal is described with its real coverage; the multiplatform requirement is not declared done.

## Procedure

For each cell of the matrix, set `upscale_mode` and `upscale_quality` in `NeuralFX/neuralfx.ini`, set the game's `r_scale_x` and `r_scale_y` to the values the log reports for the profile (`custom` and `off` use the native scale), start the game, drive the same fixed route for at least four windows, and close the game. Then run:

```
python3 tools/perf_report.py "<game>/bin/win_x64/NeuralFX/logs/neuralfx.log"
```

The table has one row per mode, profile, render size and output size, with the mean fps, the lowest `low1_fps`, the mean P95, the highest P99, the FSR CPU cost and the last `vram_mb`.

## Coverage

- Validated here: Proton (GE-Proton10-34), RX 6600, ETS2, FSR 3.1.6 provider.
- NOT_VALIDATED: Windows native, ATS, FSR 4.1.2, `strict` with a provider, rain/night, mirrors, vegetation, external camera and screenshots.
