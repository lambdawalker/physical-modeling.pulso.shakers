# From hand movement to audio

A forward stroke decelerates the container. Grains continue moving and strike the inner wall at different times. On a return they reach another surface, often with less momentum. A woven caxixi has a particularly strong contrast between base and side. A cabasa scrapes a chain over ridges, and a shekere carries beads on a flexible external net.

## Collision model

[The voice](../Source/Rattle.hpp) represents groups of particles by weighted packets. The profile's measured duration, hand travel, speed, fill and gesture set a spread of flight times. Each gesture draws travel from the interval around the panel setting, limited to 0–100% and scaled by the full Travel range. That draw also sets the double spacing and rebound timing. The grain positions concentrate around the measured attack fraction. Each landing deposits impact energy and tone into a fixed 512 ms circular queue with half-millisecond bins. Up to three secondary landings use decreasing flight intervals. Each rebound multiplies energy by the squared restitution coefficient. On a cabasa, contact times bunch near successive ridges. The net distributes contacts in delayed groups. This is a statistical approximation to granular motion.

The bin contents drive short, independently randomized streams of signed impulses at audio rate. Twenty-four damped modes per hand color these forces. Their integrated impulse energies are normalized so that fitted amplitude weights survive sample-rate changes. A separate resonator responds to a shell tap or accent. Velocity changes energy, timing and tilt. The grip control shortens the contact response and increases loss in the modes. Lost motion cannot be retriggered by releasing grip.

[The engine](../Source/Engine.hpp) processes sample-offset events, scheduled return strokes and fractional roll intervals. It uses fixed storage, two independent random sequences per hand, the shared Common resonators, MIDI ordering, room and stereo bus layout. Ordinary CCs precede notes at equal offsets in blocks of up to 512 events. Larger blocks use host order. There is no audio allocation, file access, look-ahead, background sample service or dependency on the editor.

## Player and radiation

The note chooses the hand. [Two hands](../README.md#modeling-and-capture) scales that hand’s strength and changes scatter and touch. The [engine](../Source/Engine.hpp) applies a stroke’s placement and angle variation to Travel and Hardness. The grain packets then evolve within the same gesture. The microphones receive the native contributions before the room return. Choose [By instrument](../README.md#semilla-multi-routing) to listen to one hand at a time.

## Inertia on Rawhide

The optional [motion model](../Source/Inertia.hpp) replaces the Classic landing generator for explicit Push and Pull notes on Maraca Large and Medium. The note starts at the beginning of braking. The sign chooses the moving wall. Entry speed depends on velocity, distance depends on realized Travel and Brake sets the shape. The controller is captured at note-on. Grip and Hardness stay live. Neither a note-off nor a later Brake change redirects an existing stroke.

Let `u` be elapsed time divided by the stopping duration. The hand speed as a fraction of entry speed is `1 / (1 + (u / (1 - u))^n)`, with endpoints 1 and 0. The exponent runs from 2 to 8 with Brake. The speed at u plus the speed at 1 minus u equals the entry speed. A trapezoidal sum over the 0.5 ms steps therefore covers the same distance at every Brake setting. At velocity 90 and CC20 = 64 with Variation off, stopping takes 40 ms. The normalized trajectory is a design estimate.

Fill controls the population of 12 to 48 groups and available clearance. In an isolated stroke each group begins at hand speed. Positions are relative to the shell and velocities are in the room frame. A reversal preserves the moving bed. Collisions reflect relative velocity using the profile restitution and Rebound. Their squared relative speed contributes energy once to the current bin of the existing voice. The 24 resonances, noise, panning and room remain shared with Classic. Residual flights have a 170 ms limit after the hand stops. Catch clears the hand and its grain state. Panic clears both hands and the room.

The two existing movement outputs still carry direction, velocity and timing. Two appended display outputs encode the realized Brake and Travel at 7 bits each, Fill and restitution at 5 bits each. The editor reconstructs a representative stroke at quarter speed. That illustration starts with a settled bed. The audio retains the actual grain history through overlapping strokes and runs independently of the editor.

## Calibration and limits

The [measurement tool](../tools/measure.py) reads 16 playing windows identified by source ID. Two additional clips, LP Professional Maracas and Munyungo Signature Shekere, contained substantial competing audio and were left out of the fit. The runtime includes only aggregate statistics and model parameters. Source audio and video stay outside the repository. Each of the six families has at least one modeled profile.

A nonnegative spectral fit estimates each mode's weight from normalized short-time power spectra. The first 70% of each excerpt supplies the fit and the later 30% a comparison. The second part was inspected while refining gesture timing. This is an internal comparison on the same performances. It cannot establish perceptual equivalence to an isolated instrument. Room, microphone, player, codec and overlapping strokes affect the measurements. Effective grain counts, physical dimensions, finishes, restitution, impact tilt and tap tuning are design estimates. The profile names denote modeled sounds, without claiming manufacturer specifications.

To reproduce the [table](Measurements.md), set `AUDIO` to the reference audio directory with bracketed IDs in the filenames. Run from the product root with NumPy and FFmpeg available. These commands overwrite the generated profile header and measurement table.

```sh
uv run tools/measure.py "$AUDIO" --write
mkdir -p Source/build-check
c++ -std=c++20 -O3 -ISource -ISource/vendor/pulso/common/include tools/probe.cpp -o Source/build-check/probe
(cd Source/build-check && ./probe)
uv run tools/measure.py "$AUDIO" --write --renders Source/build-check
```

The [Art adapter](../Source/Art.hpp) selects the form and finish for the same profiles. The shared Art shaker mesh projects turned bodies, handles, beads, baskets, caps and netting. Motion follows resolved direction, velocity and flight time. The same projected triangles drive display and picking. Motion and 3D can be disabled independently of synthesis.
