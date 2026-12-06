"""Render a short original twin-reed ferry acknowledgement, mono 48 kHz PCM."""
from array import array
from math import exp, pi, sin, tanh
from pathlib import Path
from random import Random
import sys
import wave

rate = 48000
rng = Random(19)
phases = [0.0, 0.0]
noise = 0.0
samples = array("h")
for frame in range(round(1.38 * rate)):
    t = frame / rate
    breath = (1 - exp(-max(0, t - .04) / .10)) * exp(-max(0, t - .84) / .095)
    noise = .91 * noise + .09 * rng.uniform(-1, 1)
    sample = 0.0
    for voice, hz in enumerate((191.0, 240.4)):
        # Air pressure lifts the pitch at onset and relaxes as the valve closes.
        phases[voice] += 2*pi*hz*(.985 + .015*breath + .0007*sin(2*pi*3.1*t)) / rate
        phase = phases[voice]
        sample += (1.0 if voice == 0 else .61) * (
            sin(phase) + .48*sin(2*phase + .14) + .26*sin(3*phase) + .12*sin(5*phase))
    release = min(1, (1.38 - t) / .07)
    samples.append(round(13800 * tanh(.75*sample + .12*noise) * breath * release))
if sys.byteorder != "little":
    samples.byteswap()
with wave.open(str(Path(__file__).with_name("S_FerryAnswer.wav")), "wb") as out:
    out.setparams((1, 2, rate, 0, "NONE", "not compressed"))
    out.writeframes(samples.tobytes())
