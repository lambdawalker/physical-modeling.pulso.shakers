# Semilla · reference comparison

Lower distances indicate a closer match. A negative change is an improvement.
Measured 2026-12-26T23:57:15.645335+00:00 · source `0b80c23fae7b` · plug-in SHA-256 `e6256e74b55910b02a7f4045aa7109058c648102c94f414bd3abddd110174b6b`

| Reference subset | Cases | Baseline | Current | Change | Spectrum | Envelope | Dynamics (dB) |
|---|---:|---:|---:|---:|---:|---:|---:|
| provisional | 18 | 0.3015 | 0.3015 | +0.0000 | 0.2713 | 0.4331 | 1.71 |

## Strokes

162 private takes at velocities 43, 85 and 113. Sorted by distance, largest first. The baseline records the factory stereo mix and the parameters in the mapping. A provisional stroke is a candidate match. Confirm its gesture before adjusting the sound.

Source and VST report MIDI note numbers. Timing and brightness values show reference → VST at velocity 85. The last columns show median differences between reference takes, averaged across velocities. They give context for the mismatch.

| Preset | Source | Reference | VST | Gesture | Index label | Distance | Change | Centroid Hz | 90% energy ms | Spectral spread | Envelope spread |
|---|---:|---|---:|---|---|---:|---:|---|---|---:|---:|
| hand-percussions-set-2 | 55 | Maracas 2 | 38 | Maraca accent | provisional | 0.4360 | +0.0000 | 5148 → 6555 | 85 → 35 | 0.1228 | 0.3786 |
| hand-percussions-set-3 | 55 | Maracas 3 | 38 | Maraca accent | provisional | 0.4049 | +0.0000 | 5934 → 6555 | 50 → 35 | 0.1584 | 0.3596 |
| hand-percussions-set-1 | 55 | Maracas 1 | 38 | Maraca accent | provisional | 0.3976 | +0.0000 | 9269 → 8802 | 85 → 35 | 0.1528 | 0.5405 |
| hand-percussions-set-2 | 49 | Maracas 2 | 39 | Maraca sweep | provisional | 0.3461 | +0.0000 | 4845 → 6285 | 175 → 125 | 0.1153 | 0.3679 |
| hand-percussions-set-3 | 72 | Shekere 3 | 36 | Shekere push | provisional | 0.3412 | +0.0000 | 6641 → 8133 | 235 → 105 | 0.0770 | 0.6172 |
| hand-percussions-set-2 | 78 | Shekere 2 | 39 | Shekere sweep | provisional | 0.3157 | +0.0000 | 7069 → 7749 | 210 → 170 | 0.0569 | 0.2434 |
| hand-percussions-set-1 | 78 | Shekere 1 | 39 | Shekere sweep | provisional | 0.3138 | +0.0000 | 7108 → 7749 | 160 → 170 | 0.0901 | 0.3190 |
| hand-percussions-set-1 | 77 | Shekere 1 | 38 | Shekere accent | provisional | 0.2955 | +0.0000 | 5306 → 6588 | 90 → 55 | 0.1421 | 0.3730 |
| hand-percussions-set-3 | 78 | Shekere 3 | 39 | Shekere sweep | provisional | 0.2879 | +0.0000 | 6704 → 7749 | 270 → 170 | 0.0534 | 0.4638 |
| hand-percussions-set-3 | 48 | Maracas 3 | 36 | Large push | provisional | 0.2669 | +0.0000 | 5617 → 6446 | 65 → 50 | 0.1415 | 0.3627 |
| hand-percussions-set-1 | 48 | Maracas 1 | 36 | Medium push | provisional | 0.2655 | +0.0000 | 7885 → 8690 | 50 → 50 | 0.1298 | 0.3148 |
| hand-percussions-set-2 | 72 | Shekere 2 | 36 | Shekere push | provisional | 0.2649 | +0.0000 | 7092 → 8133 | 135 → 105 | 0.0770 | 0.2033 |
| hand-percussions-set-1 | 72 | Shekere 1 | 36 | Shekere push | provisional | 0.2622 | +0.0000 | 7585 → 8133 | 75 → 105 | 0.1057 | 0.2818 |
| hand-percussions-set-3 | 77 | Shekere 3 | 38 | Shekere accent | provisional | 0.2574 | +0.0000 | 6368 → 6588 | 75 → 55 | 0.1167 | 0.2543 |
| hand-percussions-set-2 | 48 | Maracas 2 | 36 | Large push | provisional | 0.2552 | +0.0000 | 5520 → 6446 | 65 → 50 | 0.1665 | 0.2321 |
| hand-percussions-set-3 | 49 | Maracas 3 | 39 | Maraca sweep | provisional | 0.2537 | +0.0000 | 5426 → 6285 | 180 → 125 | 0.1624 | 0.3477 |
| hand-percussions-set-2 | 77 | Shekere 2 | 38 | Shekere accent | provisional | 0.2348 | +0.0000 | 6163 → 6588 | 75 → 55 | 0.1064 | 0.5304 |
| hand-percussions-set-1 | 49 | Maracas 1 | 39 | Maraca sweep | provisional | 0.2274 | +0.0000 | 7495 → 8403 | 135 → 125 | 0.1237 | 0.4750 |

## Earlier build

The [previous run](previous-a5e71a9.json) at `a5e71a9` scored 0.48946. The baseline at `0b80c23` scored 0.30149 on the same provisional cases. Distance fell by 38.40% overall and fell on 18 of 18 cases.

## Reproduce

Run `Pulso/tools/benchmark/run Semilla` from the workspace parent with uv and C++20 available. See `Pulso/docs/benchmark.md` in the neighboring Pulso checkout · [Mapping](cases.json) · [Baseline](baseline.json) · [Checksums](references.json)
