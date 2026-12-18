# Semilla 1.0.0 verification

These checks cover the Linux build and local cross-compilation. The [demo](../Demos/Seeds.wav) was rendered by the stereo plug-in from the supplied [MIDI performance](../Demos/Seeds.mid). The note numbers in the [guide](../README.md#play) also work with the editor closed.

| Check | Result |
| --- | --- |
| Dry model | All 16 profiles and eight gestures exercised. At zero variation, two isolated strikes were identical. All 18 controls changed audio under the conditions that enable them. |
| Reference comparison | Across the 16 later passages, median absolute differences were 120 Hz in spectral centroid and 3.8 ms in stroke width. See [measurements](Measurements.md) and [limits](Model.md#calibration-and-limits). |
| Engine | Exact block comparison at sizes 1, 31, 113, 256, 1024 and 8192. Checked channel isolation, room sum, note timing, tempo changes between renders, catch, panic, live controllers and finite output through 192 kHz. |
| Native VST3 | Both factories reported the processor and controller. Stereo and all three stereo buses matched the engine with maximum sample error zero at 44.1, 48 and 96 kHz. |
| Pedalboard | Both installed editors opened on an XFCE virtual display. The stereo plug-in passed onset and matching 113- and 1024-frame renders at three sample rates, live grip, stopping, roll release and profile recall. DPF logged active-component warnings and a debug assertion during host teardown. |
| UI | The portable renderer passed 780 × 540, 1040 × 720, 1451 × 861 and 2080 × 1440 tests. Exercised all profiles, menu selection, picking, draw order, orbit, zoom, keyboard scrolling, hold release, focus loss and 3D off. |
| Linux packages | Checked the standalone with dummy audio and video, loaded the extracted ZIP and Debian payloads, and loaded the installed bundles under the per-user VST3 folder. |
| Other platforms | Cross-compiled Windows x64 VST3s, Setup and standalone. Verified the Windows bundle structure. Built an ad-hoc signed universal macOS standalone. Native Windows and macOS execution, macOS VST3s, hosted CI and a tagged release remain unverified. |

Four engines at 48 kHz with 256-frame buffers used about 0.7% of one local core idle and 4.3% with eight rolls active. Each engine used 281,640 bytes in this build. These are local timing samples for the engine alone. They exclude the GUI, hosting overhead and real audio drivers.

Run [the test script](../scripts/test.sh) after building both variants. The generated portable fonts enable the additional editor checks. The standalone and host checks use no connected controllers or real audio device. No commercial DAW or external listening panel was used.
