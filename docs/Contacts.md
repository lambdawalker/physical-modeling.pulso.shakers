# Maraca and shekere listening test

[Play the 15-second comparison](../Demos/Semilla-Before-After.wav). Each phrase lasts 2.5 seconds. The first pass uses [a5e71a9](https://github.com/lambdawalker/physical-modeling.pulso.shakers/commit/a5e71a9c52b780628218a2d94f7d4650c510f4d2), followed by the revised model. The two passes have the same phrase RMS. All sounds are synthesized.

| Start | Shell | Listen for |
|---|---|---|
| 0 s | Maraca Large | The space between the first grain impacts and the rest of the stroke |
| 5 s | Maraca Medium | The change in brightness as the final pushes get louder |
| 10 s | Shekere | The body note on Accent and the longer bead movement on Sweep |

The left hand plays MIDI notes 36, 37, 38, 39, 36, 37, 36 and 43 at velocities 71, 77, 102, 88, 45, 83, 114 and 100. Their offsets in milliseconds are 0, 250, 500, 875, 1375, 1625, 1875 and 2125. The render uses the factory Player, centred pan and 48 kHz. Old sessions retain parameter IDs and mappings. Audio changes on these three profiles. The other 13 produced identical samples for this phrase.

## Source and comparison

Pulso Recordings supplied 432 private stereo captures from hand percussion sets 1–3. The library identifies maracas on notes 48–59 and shekeres on 72–83. It supplies no verified stroke names or shell sizes. The matches below are listening hypotheses based on relative duration, level, low-frequency energy and brightness. We grouped the two darker maraca sets together. Other notes include compound hits and ambiguous movements. They were excluded from scoring.

| Shell | Sets | Short, compared with Push | Strong, compared with Accent | Long, compared with Sweep |
|---|---|---|---|---|
| Maraca Large | 2, 3 | 48, 50, 52, 53 | 55, 59 | 49, 51 |
| Maraca Medium | 1 | 48, 50, 52, 53 | 55, 59 | 49, 51 |
| Shekere | 1, 2, 3 | 72, 73, 75 | 77, 83 | 78 |

Take 1 at velocities 29, 71 and 113 supplied the fit. Each shell's spectrum uses equal weight per short example. The stronger shekere hits showed a recurring 84–96 Hz peak. The model uses 91 Hz and estimates the coupling from the hand's peak deceleration. The spread, sliding response and coupling were adjusted using take 1 only.

Take 3 at velocities 43, 85 and 127 supplied 126 comparison examples. Some velocity layers retrigger nearly identical waveforms. A check for absolute normalized dot product above 0.985 across both channels at zero lag excluded 10 matches to take 1 and seven repeats within take 3. The remaining examples still come from the same library. This test cannot establish how a listener would rate realism.

## Results

The table shows mean absolute error against 109 reserved examples. Width measures the time between 10% and 90% of cumulative energy. The power centroid measures brightness. Smaller errors are better.

| Shell | Stroke | Count | Width before, ms | Width after, ms | Centroid before, Hz | Centroid after, Hz |
|---|---|---:|---:|---:|---:|---:|
| Large | Push | 20 | 28.61 | 9.66 | 502 | 295 |
| Large | Accent | 10 | 33.15 | 13.71 | 634 | 413 |
| Large | Sweep | 11 | 65.67 | 29.10 | 562 | 479 |
| Medium | Push | 10 | 19.88 | 8.63 | 566 | 557 |
| Medium | Accent | 5 | 27.96 | 12.83 | 1349 | 544 |
| Medium | Sweep | 6 | 46.45 | 21.89 | 516 | 365 |
| Shekere | Push | 27 | 54.04 | 24.93 | 2241 | 329 |
| Shekere | Accent | 11 | 47.11 | 14.80 | 1314 | 561 |
| Shekere | Sweep | 9 | 82.46 | 19.78 | 2541 | 1026 |
| **All** | | **109** | **45.53** | **17.85** | **1247** | **459** |

Shekere sweeps still differ most in brightness, and the Maraca Medium push changed little on that measure. Long movements can extend beyond the 250 ms window. The test does not measure the full late tail, hand direction or multi-stroke timing.

## Reproduce

Keep the private files outside the repository. The capture directory contains `{set}-{note}-{velocity}-{take}.wav` files, for example `1-48-71-1.wav`. Use all three sets and the 24 notes above for each of the six velocity and take combinations. Files are 48 kHz stereo with note-on at 100 ms. The analysis takes the next 250 ms up to note-off. It averages channel powers from 20 ms Hann windows spaced 2.5 ms apart and uses the one-sided spectrum up to Nyquist. Each dry probe starts a fresh engine at the corresponding velocity with centred pan, no Player variation and no effects.

```sh
mkdir -p Source/build-check/contacts
c++ -std=c++20 -O2 -fno-fast-math -ISource -ISource/vendor/pulso/common/include \
    tools/probe.cpp -o Source/build-check/contacts/probe
(cd Source/build-check/contacts && ./probe --contacts)
uv run tools/measure.py --contacts "$CAPTURES" --renders Source/build-check/contacts
```

Use the same probe source with the baseline revision's headers to reproduce the first column of each comparison. [Engine tests](../Source/tests/engine.cpp) check stroke duration, brightness, grip, silent Catch and the gourd response without any recordings.
