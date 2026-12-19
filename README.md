# Semilla

A pair of physically modeled maracas and shakers for Pulso. Play each hand independently, mix any two of 16 instruments or hold a note for a tempo-synced roll. The VST3 and standalone app synthesize each stroke from collisions and resonances. They work offline without a sample library.

[Listen to the four-bar demo](Demos/Seeds.wav) · [Compare all 16 profiles](Demos/Profiles.wav) · [Get the MIDI](Demos/Seeds.mid) · [How the model works](docs/Model.md) · [Measurements](docs/Measurements.md) · [Verification](docs/Verification.md)

![Semilla showing the Rawhide pair, two independent hand controls, gesture pads and piano](Screenshots/Semilla.png)

## Play

Start with **Rawhide**. Alternate **Q A W S**, then play **E S Q F**. Hold **U** and add accents with **D**. Release U and listen for the grains settling. **Space** stops both hands and the room. A host may reserve typing keys, so the buttons and MIDI notes also work.

| Gesture | Left key · MIDI | Right key · MIDI | Result |
| --- | --- | --- | --- |
| Push | Q · 36 | A · 44 | A forward stroke with a cloud of impacts |
| Pull | W · 37 | S · 45 | A softer, longer return. Try the basket wall on Caxixi. |
| Accent | E · 38 | D · 46 | A quick reversal and a sharper attack |
| Sweep | R · 39 | F · 47 | A longer wash or cabasa scrape |
| Double | T · 40 | G · 48 | A forward stroke followed by a return. Travel sets the spacing. |
| Tap | Y · 41 | H · 49 | A direct shell knock with a short rattle |
| Roll | U · 42 | J · 50 | Hold for alternating strokes, release to settle |
| Catch | I · 43 | K · 51 | Stop one hand, including a pending return or held roll. The room decays. |

MIDI **35**, CC120 and CC123 clear all sound. 70 and 82 are aliases for the left and right push. All channels play the same pair. One-shot notes ignore note-off. Release a roll on the channel that started it. A zero-velocity note-on also releases it. Rolls begin on the incoming note and follow tempo changes. They stop on a host transport transition from play to stop. The standalone uses 120 BPM.

Click a body to shake it, a handle or metal cap to tap, or an exposed net to play the return. Right-click to catch. Drag to orbit and scroll to zoom. Turn off **Motion** for a still model or **3D** for [two large playable pads](Screenshots/Pads.png). The keyboard shows note names, octaves and typing shortcuts. MIDI 60 is C4. Drag the keys or scroll bar sideways, use the wheel, or click a numbered slot to reveal its notes. Click the articulation arrows to choose a gesture and its name to play it. Hold an on-screen roll key for more than 105 ms to start rolling. A quick tap on that key plays a double.

## Play the stop

**Classic** opens with the original sound. Choose **Inertia** above the models to play the stop of a stroke. Try the **Rawhide** pair, switch Variation off and set left Brake to 0% and right Brake to 100%. Play **Q W A S** as four eighths, then swap the settings and repeat. Listen for the timing of the accent. For a controlled comparison, use only Q with the same velocity at both settings.

- **Brake** controls how sharply the hand slows down on the next Push or Pull. A gradual stop spreads the landings. An abrupt stop keeps the hand moving longer before it slows. A quick reversal can meet grains still in flight.
- **Travel** sets the distance. **Grip** damps the ringing sound live. **Catch** silences one hand and leaves the room to decay.
- The cutaway shows a slowed replay of the grain motion. The caption and white indicator show the Brake used on that stroke. The knobs retain the panel settings. Toggle **Motion** to hide the replay in either view.
- Only Maraca Large and Maraca Medium use Inertia. A mixed pair can use it on one hand. Other profiles and gestures, including held rolls and both halves of a Double, retain their Classic behavior.

![Rawhide in Inertia mode showing the two Brake knobs and the grain cutaways](Screenshots/Inertia.png)

### MIDI example

[Play the two-bar Inertia MIDI file](Demos/Inertia.mid) with Rawhide, the factory controller map, Variation off and Room at zero. The file sets Travel and the two Brake values on channel 10. Choose Inertia before starting playback. The file leaves the last controller values active until you reset them.

Enable Inertia in the panel or automate its host parameter. At 120 BPM, send CC22 at 0 and CC23 at 127 before beat 1. Play 36, 37, 44, 45 on successive eighths at velocity 90. Swap the two CC values before beat 3, then repeat those notes. Controllers on any channel reach the same pair. Existing custom assignments take priority over the factory routes. CC121 clears temporary overrides.

## Choose the pair

Use the arrows beside the pair name or click the name to choose a pair. Each numbered slot shows its instrument abbreviation. Click either hand's profile name above the models to open the [profile list](Screenshots/Profiles.png). Times on the list describe measured stroke widths in the reference performances. Travel, velocity, fill and the gesture change the sounding duration.

| Pair | Left | Right | Try |
| --- | --- | --- | --- |
| Rawhide | Maraca Large | Maraca Medium | A low push answered by a brighter return |
| [Baskets](Screenshots/Baskets.png) | Caxixi Basket | Caxixi Rattan | Alternate the harder base with the yielding woven wall |
| [Cabasa](Screenshots/Cabasa.png) | Cabasa Wood | Cabasa Steel | A long sweep against short steel accents |
| [Studio](Screenshots/Studio.png) | Studio Grain | Egg Pocket | Tight sixteenths with ghosted returns |
| [Samba](Screenshots/Samba.png) | Ganza | Samba Double | A metal shaker and a double tube |
| [Beads](Screenshots/Beads.png) | Shekere | Maraca Beads | A shell tap under a bead-net sweep |

The picker also includes Cabasa Mini, Egg Bright, Maraca Mini and Studio Alloy. Pairs set profiles, pitch, fill, travel, hardness and rebound. They preserve your mix, grip, roll rate and variation. The header shows Custom for combinations outside the six pairs.

### Hear the profiles side by side

The [32-second comparison](Demos/Profiles.wav) uses the installed stereo VST3. Each profile plays the same push, pull, accent, sweep, tap and double. The left hand is centered with room and variation off. The times below are in seconds.

| Start | Instrument | Start | Instrument |
| ---: | --- | ---: | --- |
| 0 | Maraca Large | 16 | Cabasa Steel |
| 2 | Maraca Medium | 18 | Cabasa Wood |
| 4 | Maraca Mini | 20 | Ganza |
| 6 | Maraca Beads | 22 | Samba Double |
| 8 | Caxixi Basket | 24 | Studio Alloy |
| 10 | Caxixi Rattan | 26 | Studio Grain |
| 12 | Shekere | 28 | Egg Bright |
| 14 | Cabasa Mini | 30 | Egg Pocket |

To regenerate it from a local build, run `python3 Demos/compare.py bin/Semilla.vst3` with Pedalboard, mido and NumPy.

## Shape the sound

Drag a knob vertically or click its number to type a value. Enter applies the change and Escape cancels it. Roll rate accepts divisions such as **1/16**, **8T** and **32**. Right-click a knob to reset it.

Click any CC badge to enter a controller from 0 to 119. A dim **CC --** means unassigned. Delete restores the factory route if available. The host can save all 21 sound parameters and the CC assignments. The standalone accepts mouse and computer keyboard input.

| Control | What to listen for |
| --- | --- |
| Pitch and Fill per hand | Shift resonances up or down seven semitones. Higher fill increases collision density and shortens free travel. Zero gives a sparse fill. |
| Pan and Level per hand | Position or mute a hand before the room send. |
| Travel · CC20 | Increase flight time, sweep length and double spacing on the next gesture. |
| Left Brake · CC22 and Right Brake · CC23 | In Inertia mode, 0 selects gradual braking and 127 selects abrupt braking. Both knobs default to 50%. |
| Hardness · CC21 | Change the balance of low and high modes during a stroke. |
| Rebound | Change energy retained through successive impacts. |
| Grip · CC1 | Add damping during a stroke. Try raising the wheel during a sweep. |
| Variation | Vary travel by the selected fraction of its full range, bounded at 0 and 100. For example, at 60 travel and 25% variation each hit uses 35–85. Nonzero variation can sound wider in older sessions. The switch between Travel and Variation restores the depth when up and bypasses it when down. Zero repeats isolated strokes deterministically. |
| Roll rate | Select eighths, eighth triplets, sixteenths, sixteenth triplets or thirty-seconds. |
| Room and Output | Set the stereo room send and overall level. |

The table lists the factory assignments. Controllers temporarily override their corresponding panel values. Move that parameter or send CC121 to restore panel control. The saved patch retains the host parameters.

## Installation

Choose a successful [build](https://github.com/lambdawalker/physical-modeling.pulso.shakers/actions/workflows/release.yml) and download `semilla-packages` for Linux and Windows or `semilla-macos-installer` for macOS. GitHub may require sign-in. `native-inputs` is an intermediate build archive. Version tags publish to [Releases](https://github.com/lambdawalker/physical-modeling.pulso.shakers/releases).

- **Linux x86-64** — Copy both complete bundles from the VST3 ZIP into a scanned directory such as `~/.vst3/`. Alternatively install the Debian package and select a VST3 directory. Rescan the host. The portable tarball contains `Semilla/Semilla` with SDL2 alongside it.
- **Windows x64** — Setup includes the app and both VST3s. Select the plug-in path your host scans. The portable ZIP contains only the app.
- **macOS** — Open **Install Semilla** from the DMG to install both VST3s and the app. The universal ZIP contains the standalone for Intel and Apple silicon. The app is ad-hoc signed. See [verification](docs/Verification.md) for the targets actually tested.

Choose **Semilla** for the full stereo mix. **Semilla Multi** provides three stereo outputs. Enable all three in the host to hear the dry left hand on 1–2, dry right hand on 3–4 and room on 5–6.

## Build

Clone the product and its pinned [Common](https://github.com/lambdawalker/physical-modeling.pulso.common) and [Art](https://github.com/lambdawalker/physical-modeling.pulso.art/blob/main/include/pulso/art/shakers.hpp) dependencies together. For an existing checkout, use `git submodule update --init --recursive`.

```sh
git clone --recurse-submodules --shallow-submodules https://github.com/lambdawalker/physical-modeling.pulso.shakers.git Semilla
cd Semilla
```

Build on Linux with GNU Make, a C++20 compiler, Python 3, pkg-config, Cairo, X11 and SDL2 development headers.

```sh
make -C Source -j4 vst3
make -C Source -j4 MULTI=1 vst3
Source/standalone/build.sh
python3 scripts/check-vst3.py bin
scripts/test.sh
Source/standalone/out/Semilla
```

For portable builds export `DEPS` pointing to a fresh external directory and use `Source/standalone/setup.sh` followed by `scripts/build.sh`. Setup uses uv and downloads toolchains. The portable path embeds the fonts and uses Common's software surface. After that build, run `packaging/linux-windows.sh` on Linux with NSIS and dpkg-deb. The [workflow](.github/workflows/release.yml) pins the same Common revision as the product. Its macOS job uses the native runner. Only version tags invoke release publishing.

For hosted checks install Pedalboard, mido and NumPy. Run `python3 Source/tests/host.py bin/Semilla.vst3`. Append `--demo` to regenerate the original phrase and its bounce in `Demos/`. Reference measurements are optional and separate from building or playing the instrument.
