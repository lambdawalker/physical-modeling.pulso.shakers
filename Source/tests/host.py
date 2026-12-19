#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12,<3.13"
# dependencies = ["mido>=1.3,<2", "numpy>=1.26,<3", "pedalboard>=0.9.26,<1"]
# ///
"""Check a built stereo VST3 in Pedalboard and optionally print a synthetic phrase."""
from pathlib import Path
import argparse
import wave
import mido
import numpy as np
from pedalboard import VST3Plugin

cli=argparse.ArgumentParser(description=__doc__)
cli.add_argument('bundle',type=Path)
cli.add_argument('--demo',action='store_true')
args=cli.parse_args()
vst=VST3Plugin(str(args.bundle.resolve()),initialization_timeout=0)
assert vst.is_instrument

def play(note,t=0.01,v=108):
    return mido.Message('note_on' if v else 'note_off',note=note,velocity=v,time=t)
def cc(num,val,t):
    return mido.Message('control_change',control=num,value=val,time=t)
def render(score,rate=48000,duration=.5,size=113,reset=True):
    audio=vst(score,duration,rate,num_channels=2,buffer_size=size,reset=reset)
    assert np.isfinite(audio).all() and np.max(np.abs(audio))<=1
    return audio
def energy(x):
    return np.linalg.norm(x)
def demo():
    # Four bars, 120 BPM. Eighth-note cross accents and alternating hands.
    bars=[
      [(0,36,119),(2,44,84),(3,37,76),(4,38,104),(6,45,78),(7,36,98),
       (9,44,86),(10,37,99),(12,46,106),(14,40,98)],
      [(0,42,106,12),(0,46,101),(3,45,92),(6,44,115),(10,45,93),(12,41,99),(14,47,92)],
      [(0,38,115),(1,45,80),(3,36,95),(4,44,109),(6,37,90),(7,45,71),(9,40,96),
       (12,46,103),(13,36,86),(15,45,74)],
      [(0,50,97,8),(0,36,115),(3,37,94),(6,38,113),(8,39,95),(10,48,104),
       (12,38,121),(12,46,106)]
    ]
    events=[]
    for bar,score in enumerate(bars):
        for step,note,velocity,*length in score:
            t=(bar*16+step)*.125
            events.extend([play(note,t,velocity),play(note,t+(length[0]*.125 if length else .06),0)])
    events.sort(key=lambda m:m.time)
    folder=Path(__file__).resolve().parents[2]/'Demos'
    folder.mkdir(exist_ok=True)
    song=mido.MidiFile(type=0,ticks_per_beat=480)
    track=song.add_track('Semilla · Rawhide')
    track.append(mido.MetaMessage('set_tempo',tempo=500000))
    last=0
    for evt in events:
        tick=round(evt.time*960)
        track.append(evt.copy(time=tick-last));last=tick
    track.append(mido.MetaMessage('end_of_track',time=7680-last))
    song.save(folder/'Seeds.mid')
    audio=render(events,duration=8)
    with wave.open(str(folder/'Seeds.wav'),'wb') as out:
        out.setparams((2,2,48000,0,'NONE',''))
        out.writeframes((audio.T*32766).astype('<i2').tobytes())
    print('Synthetic demo peak',abs(audio).max(),'RMS',np.sqrt(np.mean(audio*audio)))
if args.demo: demo()
for sr in (44100,48000,96000):
    score=[play(36),play(44,.165),play(42,.254),play(42,.408,0)]
    a=render(score,sr)
    b=render(score,sr,size=1024)
    assert not np.any(a[:,:sr//100])
    assert np.max(abs(a[:,sr//100:sr//12]))>.05
    assert np.array_equal(a,b),np.max(abs(a-b))
    print('Onset and 113/1024 frames matched at',sr)
a=render([play(39)])
b=render([play(39),cc(1,127,.023)])
assert energy(b[:,2100:])<energy(a[:,2100:])*.42
for event in (play(35,.07),cc(123,0,.07),cc(120,0,.07)):
    assert not np.any(render([play(42),event])[:,3360:])
a=render([play(42)],duration=1.2)
b=render([play(42),play(42,.31,0)],duration=1.2)
assert energy(a[:,36000:])>energy(b[:,36000:])*4
p=vst._get_parameter('Left profile')
p.raw_value=13/15
render([play(36)],reset=False)
saved=vst.raw_state
p.raw_value=0
render([play(36)],reset=False)
vst.raw_state=saved
assert abs(p.raw_value-13/15)<1.e-4
print('Live grip, panic, roll release and profile recall passed')
