# Canonical motion and execution profiles

Semilla resolves every key into a hand, measured shell and physical motion recipe. The grain solver receives a moving-wall trajectory, never a named articulation. Push, Pull, Accent, Sweep, Double, Tap, Roll and Catch remain initial recipe names; their old audio gain, tone and packet-width branches are removed.

| Quantity | Owner | Previous competing control |
| --- | --- | --- |
| Direction, travel, duration and braking | Per-key execution profile | Global Travel, Inertia switch and per-hand Brake |
| Grip and release | Per-key execution profile; CC1 temporarily takes over on the playing channel | Global Grip and per-gesture damping |
| Incoming/fixed velocity and bounded variation | Per-key execution profile | Gesture-specific strength multipliers |
| Single, return once or held repetition and interval | Per-key execution profile | Global Roll rate and special Double/Roll DSP paths |
| Shell spectrum and cavity geometry | Selected measured instrument | None |
| Fill, hardness, rebound and friction | Shared instrument/material controls | Execution Y/Release used to change hardness/rebound |
| Pitch, pan, level and output | Shared instrument/mix controls | None |
| Player motor variation | Common Player | Legacy global Humanize |
| Microphones, inserts and room | Common recording | Legacy Room stage and generic contact/material overlay |

The moving-wall trajectory has an explicit distance integral and duration. Braking changes its velocity curve without changing distance. Grains retain room-frame velocity across reversals; wall collisions determine sound, including subsequent contacts. The shell's measured cavity scale, particle population and restitution remain shared. Material friction changes relative grain motion. This is a bounded musical particle-packet approximation, not a full granular finite-element model.

Catch is a recipe with zero travel and full held grip. It damps the same moving grains and resonators rather than erasing the sound buffer. Return once authors a second motion at the chosen interval. While held repeats alternating direction and ends on note-off. MIDI panic remains an immediate stop.

## Editing and parity

Ctrl-click any key, use the Execution button, or hold a key on touch. Native and HTML render the Common descriptor-driven editor using Semilla's C++ Book and Draft. Choose the hand, profile and layout, then edit motion, grip, velocity or repetition. The velocity selector explicitly chooses From MIDI or Fixed. Variation uses concentric rings. Disabled groups retain their values.

Edits stay in a draft until Save. Audition sends a bounded snapshot through the audio queue without writing host parameters or inheriting live MIDI displacement/grip overrides. It acts as a short tap: a programmed return completes, while a while-held recipe plays its initial motion. Save shared updates every assignment of that profile; the affected-assignment list includes all layouts. Copy allocates an unused user slot and changes only the edited key. New layout copies all resolved assignments. Duplicate names, invalid destinations and full banks fail before writes. Cancel, Escape and closing discard the draft.

Play on 3D instrument opens the scene while keeping the current motion draft. Clicking a visible region of the assigned shaker auditions that draft; the other shaker and microphone hardware do not trigger it. Middle-drag orbits, Shift-middle-drag pans, and scrolling zooms. Return to profile editor preserves every draft field. Shakers expose no strike-position coordinates, surface selectors or surface-shape toggle.

The graph is sampled from the same C++ HandPath velocity function used by DSP. It has time and signed velocity axes; there is no conga impact surface. Scene feedback receives the actual motion duration, direction, velocity, trace and current position. The preview replays the same grain integrator at a slowed rate for readability.

The shared microphone pair is drawn at the DSP capsule coordinates, with distance measured in centimetres beyond the pair's envelope. Azimuth, elevation, angle and face-away orientation match the acoustic model. The zero-elevation default is unchanged; the drawing no longer compresses the distance control. This correction affects rendering only, with no audio or saved-state change.

| Native workflow | HTML location |
| --- | --- |
| Measured shell picker and pair kits | Header picker and Library |
| Shared fill/material/tuning and mix controls | Body, Mix, All and searchable categories |
| Studio, Player, Outputs and Inspect | Shared native-backed panels and graphs |
| Microphones, FX, Room and recording compare | Shared recording panels |
| Execution assignments and motion editor | Ctrl-click/touch-hold piano key or Execution |
| MIDI controller badges and displacement mode | Knob badges and execution controller selector |

Semilla has no native sequencer; no synthetic sequencer UI is added. The standalone stores its execution bank atomically in `execution-v2.txt`, with full validation and fallback to the old `execution-v1.txt`. Plugin hosts and WAM serialize the append-only bank. HTML shares the outer preset save/load workflow. Scene orbit, pan, zoom and portrait/landscape memory use the Common shell.

The HTML hand cards use the current native shell names and short codes, including changes from automation and pair presets. The pair remains fixed at two hands. The scene's Vibration toggle reflects the native Motion state; no separate rendered-hands or strike-surface control is exposed. The scene and control panels share a height. Drag the dividers, or focus them and use the arrow keys, to resize the workspace. Width, height and scene collapse persist across renderer changes; Expand 3D view restores the scene without changing the execution bank.

## Compatibility

All existing parameter IDs, routing words, legacy execution fields and Common model IDs stay reserved. Canonical fields are appended after the released model bank and use value-plus-one storage. A zero word means unauthored. Authored legacy Gesture, X/SpreadX and Pressure/PressureSpread translate into motion recipe inputs until the canonical profile is saved. Legacy Y and Release no longer override shared hardness or restitution. After materialization, legacy data cannot replace the canonical recipe.

Global Travel, Grip, Humanize, Roll rate, Room, Inertia, Brake and their variation words are inert and hidden. Generic Common contact/material fields are hidden and no longer add a second model to the shaker. Internal routing, canonical storage, outputs and retired fields remain serializable but are excluded from ordinary controls and search.

Old sessions retain identities and compatible authored data, but **audio is intentionally different**: all shells now use inertial moving-wall collisions, artificial technique gains/tone offsets are gone, and room processing has one owner. Keep the previous plugin version for exact audio recall.

## Verification

`bash scripts/test.sh` runs retained-control response, retired-control inertness, measured-shell coverage, trajectory integration, shared/copy transactions, migration, audition isolation, native software rendering, host bus and sample-rate/block invariance checks. The Common reusable workflow builds native/Wasm and compares audio, then runs real Chromium desktop/mobile coverage including `web/test-layout.cjs`.

The product browser test verifies native panels and Inspect graphs, isolated edits/audition and native-depth 3D draft playback for both hands, camera gestures, shared/copy saves, layout copying, rejected duplicate names, fixed/MIDI velocity, sampled motion graphs, hidden search fields, WAM state recall, portrait layout, touch hold and renderer switches. Listening and target-device latency review remain separate release work.
