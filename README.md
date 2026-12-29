# Semilla

[HTML benchmark](benchmark/index.html) · [Sound measurements](benchmark/README.md) · [MIDI and profile mapping](benchmark/cases.json)

**Download Semilla** · [Windows x64 (.exe)](https://lambdawalker.github.io/physical-modeling.pulso/download/Semilla/windows/) · [macOS universal (.dmg)](https://lambdawalker.github.io/physical-modeling.pulso/download/Semilla/macos/) · [Debian / Ubuntu amd64 (.deb)](https://lambdawalker.github.io/physical-modeling.pulso/download/Semilla/linux/)

> Development update: Semilla now uses canonical per-key motion profiles for every shell.
> Ctrl-click a key (touch: hold) to edit its trajectory, grip, velocity and repetition.
> Native and HTML share the same transactional editor and physical motion preview.
> See [execution ownership and migration](docs/Execution.md) for the current controls and audio-recall changes.
> The earlier Classic/Inertia and global gesture controls described in historical release notes are retired.


**[▶ Play Semilla in your browser](https://lambdawalker.github.io/physical-modeling.pulso.shakers/play/)** · [Download desktop plug-ins](https://github.com/lambdawalker/physical-modeling.pulso.shakers/releases/latest)

[Open the Semilla guide](https://lambdawalker.github.io/physical-modeling.pulso.shakers/) · [All Pulso instruments](https://lambdawalker.github.io/physical-modeling.pulso/)

A pair of physically modeled maracas and shakers for Pulso. Play each hand independently, mix any two of 16 instruments or hold a note for a tempo-synced roll. The VST3 and standalone app synthesize each stroke from collisions and resonances. They work offline without a sample library.

[Hear the revised Rawhide pair and Shekere](Demos/Semilla-Before-After.wav). Each five-second example plays the previous sound first and the new sound second. In the factory layout, try **Q W E R** for Push, Pull, Accent and Sweep. Listen for the longer rustle on Sweep and the low gourd note on a sharp Shekere accent. Sessions using these three shells will sound different. [See the comparison](docs/Contacts.md).

[Listen to the four-bar demo](Demos/Seeds.wav) · [Compare all 16 profiles](Demos/Profiles.wav) · [Get the MIDI](Demos/Seeds.mid) · [How the model works](docs/Model.md) · [Measurements](docs/Measurements.md) · [Verification](docs/Verification.md)

![Semilla showing the Rawhide pair, two independent hand controls, gesture pads and piano](Screenshots/Semilla.png)

[Model + I/O and output pairs](#modeling-and-capture) · [Pulso feature guide](https://github.com/lambdawalker/physical-modeling.pulso/blob/main/docs/roadmap.md)

## Microphones, effects and 3D navigation

Open **Mic + FX** in the upper left of the viewport. The two microphones share one setup across the instrument. It starts on Neutral, with distance at 24 cm and angle at zero.

- **Dynamic** emphasizes the impact and body of a hit.
- **Condenser** brings out the first edge and high-frequency detail.
- **Ribbon** rounds the attack and adds warmth at close range.

Start at the same distance and angle when comparing models. Turn a knob by dragging vertically or click its number, type a value and press Enter. Use **Bypass FX** to compare processing while keeping the mic and the existing room sound.

Low cut, tone and compression operate on each source with shared settings. Reverb adds a stereo tail with adjustable decay. Echo has time in milliseconds and feedback. Both returns start at zero. In either split mode, listen to the Room output for the returns. The new controls are available for host automation.

In 3D, drag the middle mouse button to orbit, hold Shift while dragging it to pan, and use Ctrl with the middle button or the wheel to zoom. Home resets the view when the editor has keyboard focus. Left and right buttons retain the playing gestures.

### Virtual studio

**Mics** gives each selected source two microphone paths. On paired engines the controls apply to both channels. A starts on Classic and B starts off. With Radiation enabled, Classic A uses an omnidirectional reference. For placement, select Omni, Cardioid, Supercardioid or Figure 8. The model controls the capsule color independently. Start with Cardioid at 24 cm and a 0° angle. Drag the polar plot horizontally for azimuth and vertically for elevation. Shift-drag changes the distance. These edits move the capsule in the 3D view. Orbiting the camera never changes the mix.

- Azimuth 0° faces the player. Positive angles move right. Elevation +90° is above the source. Angle rotates the capsule off axis. Face away reverses the aim. On the 2D plot the bright dot shows placement and amber indicates negative polarity. In the 3D overlay amber identifies A, teal identifies B and lavender indicates reversed polarity.
- Select a pickup pattern on B to enable the second mic. Try a close dynamic and a more distant ribbon. Mute either channel to hear the other. Flip B changes polarity. With two physical patterns, Align delays each earlier path to the corresponding later arrival. The pair feeds the existing source pan and bus.
- **Shape** controls attack and sustain, drive, a peaking EQ with adjustable frequency and Q, compression and a stereo-linked sample peak limiter. The limiter is off at 0 dB. A negative ceiling enables it. The input compressor is the same control as on Strip.
- **Space** selects Booth, Wood, Stone or Hall. Raise Early for the first wall reflections and IR mix for the later synthetic stereo response. Reverb adds a separate diffuse tail. Set Echo above zero, then choose Free for milliseconds or a tempo division. T means triplet and D means dotted. The clock follows host tempo when available, then the internal tempo or 120 BPM. Bypass FX leaves the microphones and original instrument ambience active.
- **Compare** switches between two editor memories for the current source and shared effects. Switch to B, edit, then click A to return. Copy overwrites the other memory. Level match uses a smoothed RMS estimate for each source before the room returns. It cannot match a muted mic or compensate for a deep polar null. Allow several hits to settle.
- Save and load three user slots separately for All, Mics, Inserts or Space. Saved presets are shared across Pulso editors on the same account. Only the current settings live in host automation. A/B scratch memories last until the editor closes. No operation changes a tuning, note map or execution profile.

With **Radiation** enabled, each capsule receives separate contributions from the parts of the instrument that produce sound. Distance and angle affect their arrival and tone. The drawing compresses long distances. Built-in rooms are synthetic. **Custom IR** uses a WAV you supply.

## Execution profiles

Click the small rectangle above a key to edit it without playing it. Scroll to reach any MIDI note from 0 to 127. The color at the tip matches the destination in the instrument selector. Play the key itself to audition the result.

**Studio** starts with the live controls. **Rock**, **Cha-cha**, **Salsa** and **Timba** each suggest a different fingering for C2–B2 (MIDI 36–47). They are editable maps. You supply the rhythm. Changing an assignment affects only the current layout.

Select a hand and a motion. X controls travel and Y controls impact hardness (Force). Grip and bounce shape the return. In **Cha-cha**, alternate C2 and D2 for push and pull on the left and E2 and F2 for the right.

- Select a destination or execution with the arrows to assign it, or click **Assign** to accept the displayed pair. **Silence** disables a key. **Default** restores that layout's original behavior for the key.
- Slots 01–08 start with factory executions. Edits affect every key using that execution, even in another layout. **Copy** assigns a free slot from 09–16 to the selected key for independent editing. **Rename** accepts up to 12 printable ASCII characters. Press Enter to save. Click **Reset** twice to restore the shared execution.
- On **Position**, drag the point or set each coordinate from 0 to 127. Choose an ellipse or rectangle, adjust the two radii independently and rotate the area. Zero fixes an axis before rotation. Both radii at zero disable position variation. Each note adds the channel's signed movement to the offset, then samples within both the area and the playable bounds.

### MIDI input for assigned keys

| Mode | X | Y |
| --- | --- | --- |
| Switches (default) | CC102, negative if CC112 ≥ 64 | CC103, negative if CC113 ≥ 64 |
| Bipolar | CC102 − 64 | CC103 − 64 |
| Separate | CC102 − CC112 | CC103 − CC113 |

Select the mode on **MIDI input**. It applies to every layout in the instance. CC121 resets movement on that channel. The host saves the maps and profiles with the project. Standalone saves the layout and execution bank in execution-v1.txt under the app preferences on exit.

## Playing controls

Use Gesture, Travel, Hardness and Grip to the left of the piano. Click the gesture name to audition the selected hand. Humanize retains the coupled grain, timing and energy differences of earlier presets. Set it to zero to hear individual rings in isolation.

Drag the amber center up or down to change a value. Drag the teal outer ring to change its variation, or click either number to type. At 0% the ring is off. A depth of 25% on a 0–100 control allows 60 to range from 35 to 85. The engine picks a new value for each strike or movement and leaves the knob at its base setting.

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

**Classic** opens with the original sound. Choose **Inertia** above the models to play the stop of a stroke. Try the **Rawhide** pair, set Humanize and all variation rings to 0% and set left Brake to 0% and right Brake to 100%. Play **Q W A S** as four eighths, then swap the settings and repeat. Listen for the timing of the accent. For a controlled comparison, use only Q with the same velocity at both settings.

- **Brake** controls how sharply the hand slows down on the next Push or Pull. A gradual stop spreads the landings. An abrupt stop keeps the hand moving longer before it slows. A quick reversal can meet grains still in flight.
- Each Brake has its own variation ring. At 50% Brake and ±15% variation, each stroke uses a value from 35% to 65%. Set the ring to 0% for a fixed stop. A reassigned key uses the Brake of its destination hand, with Travel and Hardness from its execution profile.
- **Travel** sets the distance. **Grip** damps the ringing sound live. **Catch** silences one hand and leaves the room to decay.
- The cutaway shows a slowed replay of the grain motion. The caption and white indicator show the Brake used on that stroke. The knobs retain the panel settings. Toggle **Motion** to hide the replay in either view.
- Only Maraca Large and Maraca Medium use Inertia. A mixed pair can use it on one hand. Other profiles and gestures, including held rolls and both halves of a Double, retain their Classic behavior.

![Rawhide in Inertia mode showing the two Brake knobs and the grain cutaways](Screenshots/Inertia.png)

### MIDI example

[Play the two-bar Inertia MIDI file](Demos/Inertia.mid) with Rawhide, the factory controller map, Humanize and all variation rings at 0%, and Room at zero. The file sets Travel and the two Brake values on channel 10. Choose Inertia before starting playback. The file leaves the last controller values active until you reset them.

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

To regenerate it from a local build, run `uv run Demos/compare.py bin/Semilla-1.3.0.vst3` with Pedalboard, mido and NumPy.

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
| Humanize | Vary grain positions, travel, strength and tone together. Set this and the teal rings to zero for repeatable isolated strokes. |
| Roll rate | Select eighths, eighth triplets, sixteenths, sixteenth triplets or thirty-seconds. |
| Room and Output | Set the stereo room send and overall level. |

The table lists the factory assignments. Controllers temporarily override their corresponding panel values. Move that parameter or send CC121 to restore panel control. The saved patch retains the host parameters.

## Installation

Starting with **1.3.0**, each release has its own VST3 ID and filename. After a rescan, select **Semilla 1.3.0** or **Semilla Multi 1.3.0** in your DAW. Keep the previous pair during setup so projects can reopen the plug-ins they used. Choose removal only if you no longer need that pair. Older releases share the original IDs, so keep one unversioned pair for those projects. The standalone app updates in place.

See [all Semilla releases](https://github.com/lambdawalker/physical-modeling.pulso.shakers/releases) for older versions and portable packages. The release includes `SHA256SUMS` for package verification.

Choose a successful [build](https://github.com/lambdawalker/physical-modeling.pulso.shakers/actions/workflows/release.yml) and download `semilla-packages` for Linux and Windows or `semilla-macos-installer` for macOS. GitHub may require sign-in. `native-inputs` is an intermediate build archive. Version tags publish to [Releases](https://github.com/lambdawalker/physical-modeling.pulso.shakers/releases).

- **Linux x86-64** — Copy both complete bundles from the VST3 ZIP into a scanned directory such as `~/.vst3/`. Alternatively install the Debian package and select a VST3 directory. Rescan the host. The portable tarball contains `Semilla/Semilla` with SDL2 alongside it.
- **Windows x64** — Setup includes the app and both VST3s. Select the plug-in path your host scans. The portable ZIP contains only the app.
- **macOS** — Open **Install Semilla** from the DMG to install both VST3s and the app. The universal ZIP contains the standalone for Intel and Apple silicon. The app is ad-hoc signed. See [verification](docs/Verification.md) for the targets actually tested.

Choose **Semilla** for the full stereo mix. **Semilla Multi** uses three stereo outputs in By instrument mode. Enable all three in the host to hear the dry left hand on 1–2, dry right hand on 3–4 and room on 5–6.

## Build

Install [uv](https://docs.astral.sh/uv/getting-started/installation/) for the Python tools. Run scripts with `uv run`. The first run can download the interpreter and dependencies declared in each script.

Clone the product and its pinned [Common](https://github.com/lambdawalker/physical-modeling.pulso.common) and [Art](https://github.com/lambdawalker/physical-modeling.pulso.art/blob/main/include/pulso/art/shakers.hpp) dependencies together. For an existing checkout, use `git submodule update --init --recursive`.

```sh
git clone --recurse-submodules --shallow-submodules https://github.com/lambdawalker/physical-modeling.pulso.shakers.git Semilla
cd Semilla
```

Build on Linux with GNU Make, a C++20 compiler, `uv`, pkg-config, Cairo, X11 and SDL2 development headers.

```sh
make -C Source -j4 vst3
make -C Source -j4 MULTI=1 vst3
Source/standalone/build.sh
uv run scripts/check-vst3.py bin
scripts/test.sh
Source/standalone/out/Semilla
```

For portable builds export `DEPS` pointing to a fresh external directory and use `Source/standalone/setup.sh` followed by `scripts/build.sh`. Setup uses uv and downloads toolchains. The portable path embeds the fonts and uses Common's software surface. After that build, run `packaging/linux-windows.sh` on Linux with NSIS and dpkg-deb. The [workflow](.github/workflows/release.yml) pins the same Common revision as the product. Its macOS job uses the native runner. Only version tags invoke release publishing.

For hosted checks run `uv run Source/tests/host.py bin/Semilla-1.3.0.vst3`. Append `--demo` to regenerate the original phrase and its bounce in `Demos/`. Reference measurements are optional and separate from building or playing the instrument.

## Modeling and capture

Open **Model + I/O** beside **Mic + FX** in Semilla 1.2.0. Start with the factory map. To compare one control, keep velocity fixed and turn off Player humanization and variation.

- **Shape the stop.** Choose Inertia on Rawhide. Play Q with left Brake at 0%, then 100%. Keep Travel fixed. Listen for when the accent arrives.
- **Keep the hands distinct.** Enable Two hands in Player. Reduce left strength and compare 36 with 44. The note still chooses the hand. There is no automatic alternation.
- **Change the contact.** Adjust Contact to change the impact of the grain bed. Use Grip during a tail to damp the shell. Inertia affects pushes and pulls on Maraca Large and Medium.

**Two hands** changes strength, scatter and touch for the hand you played. The two notes retain their assignments. There is no **Alternate**, positional damper, sympathetic switch or persistence switch. Catch and Grip act on the existing motion.

**Inspect** shows the spectrum and a slow-motion illustration of a mode. Switch on **Pickup 3D** under Outputs to see how each microphone faces the source. For a measured room, choose **Import WAV** in the plug-in or drop a WAV on the standalone window. Enable **Custom IR** and raise **IR level**.

### Semilla Multi routing

Open **Outputs**, leave **Independent outs** on and click the route name. Each number below is a stereo pair in your DAW.

| Route | What to connect |
| --- | --- |
| One mix | Pair 1 carries the complete mix by default. The standard VST3 and standalone always use stereo. |
| By instrument | The left hand uses pair 1 and the right uses pair 2. Both use one mic setup. Room uses pair 3. |
| By mic | A stays on the original part pairs. B uses pairs 4–5 in the same order. Room stays on 3. |

Select **Live stage** on the current strip to activate B. If the host shows fewer than 5 pairs, rescan Multi and enable the additional returns. To restore the older split layout, select **By instrument**.

[Physical model](docs/Model.md) · [Controls and IR formats](https://github.com/lambdawalker/physical-modeling.pulso.common/blob/f1bfca321ae8fd6445d8994f867cba9ade7dd336/docs/Modeling.md) · [Compare takes in Escenario](https://github.com/lambdawalker/physical-modeling.pulso/blob/main/docs/escenario.md#compare-and-listen)

## CLAP and browser builds

The shared build produces stereo and Multi CLAP alongside VST3 (`make -C Source clap-versioned` and `make -C Source MULTI=1 clap-versioned`). Installers include CLAP in the platform standard location; separate CLAP ZIPs are also produced.

For the browser build, activate Emscripten 4.0.22 and run `scripts/web.sh --sdk /path/to/webaudiomodules-sdk`. Serve `dist/web/Semilla` over HTTPS or localhost, then open `index.html`. Compatible WAM 2 hosts load `index.js`. Choose Native UI for the full portable editor, or HTML + WebGL (preview) for responsive concentric HTML knobs (amber value / teal variation) and GPU-rendered Art models. Both views use the same AudioWorklet and retain sound settings when switching. Direct links accept `?view=native` and `?view=html`. Hardware MIDI, WAV import and shared JSON presets are available; native profile pickers, pattern editing and browser-local kits remain in Native UI. The earlier plain HTML editor remains at `wam.html`; WAM hosts still use its accessible controls. See [web build details](https://github.com/lambdawalker/physical-modeling.pulso.common/blob/f1bfca321ae8fd6445d8994f867cba9ade7dd336/docs/Web.md).

After the Pages workflow deploys this revision, [play Semilla in your browser](https://lambdawalker.github.io/physical-modeling.pulso.shakers/play/).

The HTML editor follows the native concentric-knob and piano design, with separate CC assignments and a visible Web MIDI input selector. Hover the piano or 3D scene to use computer-keyboard shortcuts. In both the VST and web editors, hold Shift when starting a drag on the inner knob to adjust its outer variation ring.
