# Semilla verification

## Rawhide Inertia

The [engine tests](../Source/tests/engine.cpp) sweep all 128 Brake values at velocity 90 and CC20 = 64. Every stop covers the same distance in 40 ms. For Maraca Large at 50% Fill the interval containing the central 80% of first-impact energy was 8.5 ms at CC22 = 0 and 5.0 ms at CC22 = 127. The calculation excludes rebounds. This measures simulated contacts. A blind listening comparison remains open.

The original Inertia branch predates the execution profiles and recording controls. Its local Linux checks included rapid reversals, controller reassignment and reset, grip, individual Catch, panic, rolls, unaffected profiles and sample-identical multi-output playback across block sizes from 1 to 4096. Both VST3s matched their reference engine with zero sample error at 44.1, 48 and 96 kHz in both modes. The 8192-frame processor check allows time for the late room reflections. The standalone passed its dummy audio and video check. The [portable editor test](../Source/tests/portable.cpp) covers the new controls and both visualizations.

That branch’s compatibility comparison against [4701107](https://github.com/lambdawalker/physical-modeling.pulso.shakers/commit/47011073e3d682a506d186633c525239b42409ae) matched six channels of Classic output byte for byte across all 16 profiles at 44.1, 48 and 96 kHz. A Linux VST3 test host loaded state from the earlier stereo plug-in in a fresh instance and reproduced the original audio. It also saved and restored a new Inertia patch and matched MIDI and panel settings across block sizes.

### Integration with the studio and execution profiles

The integrated engine preserves IDs 0–982 and appends the motion controls, feedback and Brake variation parameters. A local comparison against [4b775e1](https://github.com/lambdawalker/physical-modeling.pulso.shakers/commit/4b775e12f35c5d049f06055cf0c9bb312c72d393) matched all six Classic output channels byte for byte for 16 profile pairs at 44.1, 48 and 96 kHz. The comparison included a reassigned key, controller movement, variation and studio processing.

The engine tests also send a custom key to the right-hand Pull, check that its execution supplies Travel and verify independent Brake variation and CC121 reset. The portable editor test covers direct entry on both rings, reassignment across controller types and disabling the Brake controls for incompatible models.

## Original 1.0.0 checks

These checks cover local Linux builds and [the installable packages](https://github.com/lambdawalker/physical-modeling.pulso.shakers/actions/runs/50400212569). The [demo](../Demos/Seeds.wav) was rendered by the stereo plug-in from the supplied [MIDI performance](../Demos/Seeds.mid). The [profile comparison](../Demos/Profiles.wav) also came from the installed stereo VST3. Each two-second segment had a distinct output. The note numbers in the [guide](../README.md#play) also work with the editor closed.

| Check | Result |
| --- | --- |
| Dry model | All 16 profiles and eight gestures exercised. At zero variation, two isolated strikes were identical. All 18 controls changed audio under the conditions that enable them. |
| Reference comparison | Across the 16 later passages, median absolute differences were 120 Hz in spectral centroid and 3.8 ms in stroke width. See [measurements](Measurements.md) and [limits](Model.md#calibration-and-limits). |
| Engine | Exact block comparison at sizes 1, 31, 113, 256, 1024 and 8192. Checked channel isolation, room sum, note timing, tempo changes between renders, catch, panic, live controllers and finite output through 192 kHz. |
| Additional checks | A fresh recursive checkout built both Linux variants and passed the full suite. The source archive built both variants and ran the portable standalone test. AddressSanitizer and UndefinedBehaviorSanitizer reported no runtime errors in the engine and portable editor tests. |
| Native VST3 | Both factories reported the processor and controller. Stereo and all three stereo buses matched the engine with maximum sample error zero at 44.1, 48 and 96 kHz. |
| Pedalboard | Both installed editors opened on an XFCE virtual display. The stereo plug-in passed onset and matching 113- and 1024-frame renders at three sample rates, live grip, stopping, roll release and profile recall. DPF logged active-component warnings and a debug assertion during host teardown. |
| UI | The portable renderer passed 780 × 540, 1040 × 720, 1451 × 861 and 2080 × 1440 tests. Exercised all profiles, menu selection, picking, draw order, orbit, zoom, keyboard scrolling, hold release, focus loss and 3D off. |
| Linux packages | Checked the standalone with dummy audio and video, loaded the extracted ZIP and Debian payloads, and loaded the installed bundles under the per-user VST3 folder. The Linux runner also installed the Debian package, changed the VST3 directory and purged the package while preserving an unrelated file. |
| Windows x64 | The Windows runner ran Setup with a custom VST3 folder, loaded both factories, exercised standalone audio and uninstalled Semilla without removing an unrelated plug-in. |
| macOS | Verified Intel and Apple silicon slices and ad-hoc signatures. The Mac runner mounted the DMG, installed both VST3s into a custom directory, loaded their factories and ran the installed standalone audio test. |

[Run 50400212569](https://github.com/lambdawalker/physical-modeling.pulso.shakers/actions/runs/50400212569) passed on Linux, Windows and macOS at [e7643b8](https://github.com/lambdawalker/physical-modeling.pulso.shakers/commit/e7643b8). The downloaded packages and Mac installer archives matched their GitHub SHA-256 digests. Both downloaded Linux VST3s loaded and the standalone passed its audio test. The release logic ran against a mock server response. The main-branch build skipped live publication as intended.

Four engines at 48 kHz with 256-frame buffers used about 0.7% of one local core idle and 4.3% with eight rolls active. Each engine used 281,640 bytes in this build. These are local timing samples for the engine alone. They exclude the GUI, hosting overhead and real audio drivers.

Run [the test script](../scripts/test.sh) after building both variants. The generated portable fonts enable the additional editor checks. The standalone and host checks use no connected controllers or real audio device. No commercial DAW or external listening panel was used.
