# From hand movement to audio

## Movement and impact

Each hand has an independent [moving-wall model](../Source/Inertia.hpp). A key selects a [motion recipe](Execution.md). Forward and return move the shell in opposite directions. Travel and velocity determine the distance. Duration sets the stopping time. Braking sets how abruptly the hand slows. The symmetric speed curve covers the same distance at every braking setting.

Fill sets the population of 12 to 48 grain groups and the available clearance. Every 0.5 ms the solver updates their positions relative to the shell and their velocities in the room. On a reversal, moving grains can meet the returning wall. Friction reduces slip. A wall collision sends the squared relative speed to the sound model and reverses the relative velocity according to the shell's restitution and the Rebound control. The solver bounds remaining flights to 170 ms after the hand stops.

## From a collision to a cloud of contacts

The [voice](../Source/Rattle.hpp) drives signed grain impulses through 24 damped resonances and a body mode. Each resonance has a normalized impulse response. Pitch shifts the modes. Hardness, impact speed and grip change their relative strength.

On Maraca Large, Maraca Medium and Shekere, part of each impact reaches the shell immediately. The rest spreads through faster and slower groups of neighbouring grains or beads. Each group passes a fraction of its remaining energy through three stages every half millisecond. The stages carry an energy-weighted brightness value, so overlapping contacts keep their own colour. A slow stroke also produces rubbing from drag losses and movement along the side. Grip drains stored energy throughout the stroke. Opening the hand cannot bring that energy back.

On Shekere, a sharp stop pulls the net tight. The model estimates tension from peak hand deceleration. Tension shortens the bead response and couples collisions more strongly to a 91 Hz gourd resonance at zero pitch. A slow shake excites little of that resonance. These are fitted approximations. The [recording comparison](Contacts.md) explains the measurements and uncertainties.

## Performance and recording

The [engine](../Source/Engine.hpp) resolves motion variations at note-on and schedules optional return strokes or held repeats. Player variation can alter a moving hand. A stationary Catch stays stationary. CC1 controls grip on the playing channel. Panic stops both hands and clears the effects.

The microphones receive the shell, contact and body contributions before the room return. Choose By instrument to hear each hand separately. The editor replays a representative grain trajectory and never drives the audio. The audio path uses fixed storage and requires no recordings, file access or network connection.

## Calibration

The [original study](Measurements.md) used 16 videos to estimate grain spread and shell colour. The first 70% of each excerpt supplied the fit. The later 30% were also inspected while refining timing. Competing sounds ruled out two additional clips, LP Professional Maracas and Munyungo Signature Shekere. Effective dimensions, grain counts and restitution are design estimates.

The [current fit](Contacts.md) retains that geometry and replaces the spectral weights for the two Rawhide maracas and Shekere using isolated hits. To regenerate all profiles, supply the original audio directory with bracketed video IDs, the private capture directory and FFmpeg. The following command rewrites the profile header.

```sh
uv run tools/measure.py "$AUDIO" --contacts "$CAPTURES" --write
```

The [Art adapter](../Source/Art.hpp) selects the form and finish for the same profiles. Motion and 3D can be disabled independently of synthesis.
