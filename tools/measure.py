#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12,<3.13"
# dependencies = ["numpy>=1.26,<3", "soundfile>=0.12,<1"]
# ///
"""Fit statistical contact spectra from privately held demonstrations.

Use the first 70% of each video window and the separate take 1 captures.
Video decoding requires FFmpeg. The instrument never loads these inputs.
"""
import argparse
import os
from pathlib import Path
import subprocess
import numpy as np
import soundfile as sf

# Playing excerpts in seconds. Exclude speech, backing tracks and end titles.
# name, model, source, bounds, effective grain cloud density and restitution
sources = [
    ("Cabasa Mini",   "Cabasa","WRa55NhwbYs", 2, 25, 125, .31),
    ("Cabasa Steel",  "Cabasa","1AH_4YlVKFQ", 1, 18, 160, .35),
    ("Cabasa Wood",   "Cabasa","IO6kaUMNZC0", 2, 28, 140, .29),
    ("Caxixi Basket", "Basket","-rmVC0FDKA4", 1, 17,  45, .39),
    ("Caxixi Rattan", "Basket","-A0vU8ZoVSU", 1, 20,  59, .43),
    ("Egg Bright",    "Egg",   "kyRqK5kP1NY",31, 49, 192, .26),
    ("Egg Pocket",    "Egg",   "GGfrTQ8IPfc", 2, 21, 153, .34),
    ("Ganza",         "Tube",  "7CayxxKQPuU",111,139,124, .46),
    ("Maraca Beads",  "Beaded","aCePwQFgKTg",10, 39,  61, .43),
    ("Maraca Large",  "Hide",  "qCbdwJpN3z8",10, 15,  70, .36),
    ("Maraca Medium", "Hide",  "XuXPgu0uNtA",10,14.8, 78, .41),
    ("Maraca Mini",   "Mini",  "Tq4jhY1BXLs", 1, 26, 118, .44),
    ("Samba Double",  "DoubleTube","BToYrqzKfJ4",1.2,10,166,.53),
    ("Shekere",       "Net",   "MKkTCUyb_Fc", 2, 23,  48, .48),
    ("Studio Alloy",  "Tube",  "cE8t7xqvGRg", 4, 21, 142, .43),
    ("Studio Grain",  "Tube",  "CrJiddRGREY", 2, 32, 174, .32),
]
freq=np.array([450,880,1370,1830,2260,2700,3130,3610,4120,4630,5180,5780,6370,6960,7540,8230,8970,9730,10520,11350,12240,13260,14300,15550])
bw=110+freq*.098
def spectrum(x):
    # 20 ms Hann windows with a 2.5 ms hop. Use active frames only.
    frames=np.lib.stride_tricks.sliding_window_view(x,960)[::120]
    power=abs(np.fft.rfft(frames*np.hanning(960),axis=1))**2
    e=power.sum(1)
    env=10*np.log10(power[:,26:].sum(1)+1e-16)
    active=env>np.percentile(env,95)-10
    if np.max(e)<1e-14: raise ValueError("No active frames")
    hz=np.arange(power.shape[1])*50.
    centroids=power[active]@hz/e[active]
    shape=(power[active]/e[active,None]).mean(0)
    peaks=np.flatnonzero((env[1:-1]>=env[:-2]) & (env[1:-1]>env[2:]) & active[1:-1])+1
    keep,width,attack=[],[],[]
    for i in peaks[(-env[peaks]).argsort()]:
        if any(abs(i-j)<=34 for j in keep): continue
        keep.append(i)
        start=next((j for j in range(i-1,max(0,i-52),-1) if env[j]<env[i]-10),None)
        end=next((j for j in range(i+1,min(len(env),i+62)) if env[j]<env[i]-10),None)
        if start and end:
            width.append(2.5*(end-start))
            attack.append(2.5*(i-start))
    return (np.median(centroids),np.median(width),np.median(attack)), shape

def fit(shape):
    # Fit smoothed, normalized powers to the transfer functions of damped modes.
    t=np.arange(960)[:,None]/48000
    impulse=np.exp(-np.pi*t*bw)*np.sin(2*np.pi*t*freq)
    bases=abs(np.fft.rfft(impulse,axis=0))**2
    bases/=bases.sum(axis=0)
    target=shape.copy()
    for _ in range(4):
        target=np.convolve(target,[.25,.5,.25],'same')
    w=np.ones(len(freq))/len(freq)
    for _ in range(125):
        w*=bases.T@(target/(bases@w+1e-12))
    return np.sqrt(w/w.sum())

# Presets and note groups by sound. The library does not label techniques.
# Each row lists sets, short strokes, accents and longer movements.
contacts = {
    9: ((2, 3), (48, 50, 52, 53), (55, 59), (49, 51)),
    10: ((1,), (48, 50, 52, 53), (55, 59), (49, 51)),
    13: ((1, 2, 3), (72, 73, 75), (77, 83), (78,)),
}

def capture(root, preset, note, velocity, take):
    path = root / f"{preset}-{note}-{velocity}-{take}.wav"
    audio, rate = sf.read(path, start=4800, frames=12000, always_2d=True)
    if rate != 48000 or audio.shape != (12000, 2) or np.max(abs(audio)) >= 1:
        raise ValueError(f"Unexpected capture format or clipping in {path}")
    return audio.T

def contact_power(audio):
    # Average channel powers. Summing waveforms can cancel a wide stereo take.
    frames = np.lib.stride_tricks.sliding_window_view(audio, 960, axis=-1)[..., ::120, :]
    power = (abs(np.fft.rfft(frames * np.hanning(960))) ** 2).mean(axis=(0, 1))
    power[1:-1] *= 2
    if not np.isfinite(power).all() or power.sum() < 1e-14:
        raise ValueError("Invalid or silent contact")
    return power / power.sum()

def contact_fit(root):
    shapes = {}
    for model, (sets, short, _, _) in contacts.items():
        examples = [contact_power(capture(root, s, n, v, 1))
                    for s in sets for n in short for v in (29, 71, 113)]
        shapes[model] = np.mean(examples, axis=0)
    return shapes

def contact_features(x):
    power = contact_power(x)
    energy = np.mean(x*x, axis=0).cumsum()
    lo, hi = np.searchsorted(energy, energy[-1] * np.array([.1, .9]))
    return np.array([(hi-lo)/48, power @ (50*np.arange(len(power)))])

def signature(x):
    # A different take number can still trigger the same velocity layer.
    flat = x.ravel()
    length = np.linalg.norm(flat)
    if not np.isfinite(length) or length < 1e-7:
        raise ValueError("Invalid or silent capture")
    return (flat / length).astype(np.float32)

def compare_contacts(root, renders):
    all_errors = []
    training = np.stack([signature(capture(root, s, n, v, 1))
                         for s in (1, 2, 3) for n in (*range(48, 60), *range(72, 84))
                         for v in (29, 71, 113)])
    seen = []
    print("Profile / MIDI / count / mean absolute error (width ms, centroid Hz)")
    for model, (sets, *groups) in contacts.items():
        for action, notes in zip((36, 38, 39), groups):
            errors = []
            for velocity in (43, 85, 127):
                path = renders / f"{model}-{action}-{velocity}.f32"
                y = np.fromfile(path, np.float32).astype(float).reshape(1, 12000)
                probe = contact_features(y)
                for s in sets:
                    for n in notes:
                        audio = capture(root, s, n, velocity, 3)
                        vector = signature(audio)
                        if np.max(abs(training @ vector)) > .985:
                            continue
                        if any(abs(previous @ vector) > .985 for previous in seen):
                            continue
                        seen.append(vector)
                        errors.append(abs(probe - contact_features(audio)))
            if not errors:
                raise ValueError(f"No distinct examples for {model} / {action}")
            all_errors.extend(errors)
            print(sources[model][0], action, len(errors), np.mean(errors, axis=0).round(2))
    print("All", len(all_errors), np.mean(all_errors, axis=0).round(2))

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument("audio",type=Path,nargs="?",help="private video excerpts")
    ap.add_argument("--contacts",type=Path,help="private 48 kHz stereo contact WAVs")
    ap.add_argument("--write",action="store_true",help="regenerate profiles and measurements")
    ap.add_argument("--renders",type=Path,help="folder of 48 kHz dry probe renders")
    a=ap.parse_args()
    if not a.audio and (a.write or not a.contacts):
        ap.error("A video directory is required for regeneration or video analysis")
    if a.write and not a.contacts:
        ap.error("Regenerating the three calibrated shells also needs --contacts (docs/Contacts.md)")
    shapes = contact_fit(a.contacts) if a.contacts else {}
    if not a.audio:
        for i, shape in shapes.items():
            print(sources[i][0], ','.join('%.5ff' % w for w in fit(shape)))
        if a.renders:
            compare_contacts(a.contacts, a.renders)
        return
    rows,summary=[],[]
    for i,(name,kind,ident,start,end,density,bounce) in enumerate(sources):
        path,=[p for p in a.audio.rglob('*') if '['+ident+']' in p.stem]
        x=np.frombuffer(subprocess.check_output([os.getenv("FFMPEG","ffmpeg"),"-v","error","-i",str(path),
             "-ac","1","-ar","48000","-f","f32le","-"]),'<f4')
        x=x[round(start*48000):round(end*48000)]
        split=int(len(x)*.7)
        (cent,width,attack),shape=spectrum(x[:split])
        valid=spectrum(x[split:])[0]
        weights=','.join('%.5ff'%w for w in fit(shapes.get(i, shape)))
        skew=np.clip(attack/width,.25,.62)
        rows.append('    {"%s", Shape::%s, %.1ff, %.3ff, %d, %.2ff,\n     {%s}},'%(name,kind,width,skew,density,bounce,weights))
        text=f'| {name} | [{ident}](https://youtu.be/{ident}) | {start}–{end} | {cent:.0f} | {width:.1f} | {valid[0]:.0f} | {valid[1]:.1f} |'
        if a.renders:
            probe=spectrum(np.fromfile(a.renders/f"{i}.f32",'<f4'))[0]
            text+=f' {probe[0]:.0f} | {probe[1]:.1f} |'
        summary.append(text)
        print(text)
    if a.write:
        root=Path(__file__).resolve().parents[1]
        (root/'Source/Profiles.hpp').write_text('''// SPDX-License-Identifier: MIT
// Generated by tools/measure.py. Numeric spectral weights, no audio.
#pragma once
#include <array>
namespace semilla {
enum class Shape { Hide, Mini, Beaded, Egg, Net, Basket, Tube, DoubleTube, Cabasa };
constexpr float centers[]={'''+','.join(map(str,freq))+'''};
struct Profile {
    const char* name;
    Shape shape;
    float widthMs, skew;
    int particles;
    float restitution;
    std::array<float,std::size(centers)> weights;
};
constexpr Profile profiles[]={
'''+'\n'.join(rows)+'''
};
} // namespace semilla
''')
        if a.renders:
            (root/'docs/Measurements.md').write_text("""# Reference measurements

See the [isolated stroke comparison](Contacts.md) for the current Maraca Large, Maraca Medium and Shekere results.

FFmpeg decodes each playing excerpt to 48 kHz mono. Fit the first 70% and reserve the last 30% for comparison. Columns show the median active-frame power centroid in Hz and median high-band width at 10 dB below each peak in ms. A 20 ms window sets the time resolution. The probe uses isolated synthetic pushes at velocity 108. Source performances contain both directions, accents, overlapping strokes and room reflections.

| Profile | Source | Seconds | Fit Hz | Fit ms | Held-out Hz | Held-out ms | Model Hz | Model ms |
|---|---|---|---:|---:|---:|---:|---:|---:|
"""+'\n'.join(summary)+'\n')
if __name__=='__main__': main()
