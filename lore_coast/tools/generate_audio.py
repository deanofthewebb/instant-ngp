#!/usr/bin/env python3
"""Regenerate Lore Coast's original synthesized score and sound effects.

Requires Python 3 and NumPy. Uses no recordings, external music, or sample packs.
All random processes use a fixed seed, and sustained loops use circular tails.
"""
from pathlib import Path
import wave

import numpy as np


RATE = 22050
OUT = Path(__file__).resolve().parents[1] / "assets" / "audio"
RNG = np.random.default_rng(8042026)


def note(midi):
    return 440.0 * 2.0 ** ((midi - 69.0) / 12.0)


def timeline(seconds):
    return np.arange(round(seconds * RATE), dtype=np.float64) / RATE


def pluck(midi, seconds=1.5, brightness=0.27):
    t = timeline(seconds)
    frequency = note(midi)
    # Soft mallet fundamental, a short octave, and a wooden inharmonic partial.
    sound = np.sin(2 * np.pi * frequency * t) * np.exp(-4.0 * t)
    sound += brightness * np.sin(2 * np.pi * frequency * 2.0 * t) * np.exp(-10.0 * t)
    sound += 0.11 * np.sin(2 * np.pi * frequency * 3.99 * t) * np.exp(-18.0 * t)
    sound *= np.minimum(t / 0.004, 1.0)
    sound *= np.minimum((seconds - t) / 0.06, 1.0)
    return sound


def pad(midi, seconds=3.45):
    t = timeline(seconds)
    f = note(midi)
    env = np.minimum(t / 0.45, 1.0) * np.minimum((seconds - t) / 1.0, 1.0)
    return env * (np.sin(2 * np.pi * f * t) + 0.16 * np.sin(2 * np.pi * 2 * f * t))


def bass(midi, seconds=0.6):
    t = timeline(seconds)
    f = note(midi)
    env = np.minimum(t / 0.016, 1.0) * np.exp(-4.7 * t)
    env *= np.minimum((seconds - t) / 0.05, 1.0)
    return env * (np.sin(2 * np.pi * f * t) + 0.12 * np.sin(2 * np.pi * f * 2 * t))


def shaker():
    t = timeline(0.10)
    noise = RNG.normal(0.0, 0.25, len(t))
    noise = noise - np.roll(noise, 1)
    return noise * np.minimum(t / 0.006, 1.0) * np.exp(-50 * t)


def hand_drum():
    t = timeline(0.22)
    phase = 2 * np.pi * (145 * t + 16 * (1 - np.exp(-35 * t)) / 35)
    return np.sin(phase) * np.minimum(t / 0.002, 1.0) * np.exp(-25 * t)


def add(buffer, sound, at, gain=1.0, pan=0.0, circular=False):
    start = round(at * RATE)
    sound = np.asarray(sound)
    if buffer.ndim == 2:
        left = np.sqrt((1.0 - pan) / 2)
        right = np.sqrt((1.0 + pan) / 2)
        sound = sound[:, None] * np.array([left, right])[None, :]
    if circular:
        indices = (start + np.arange(len(sound))) % len(buffer)
        np.add.at(buffer, indices, sound * gain)
    else:
        count = min(len(sound), len(buffer) - start)
        if count > 0:
            buffer[start:start + count] += sound[:count] * gain


def save(name, sound, peak):
    assert np.isfinite(sound).all(), name
    maximum = np.max(np.abs(sound))
    if maximum > 0:
        sound = sound * (peak / maximum)
    pcm = np.rint(sound * 32767).astype("<i2")
    assert np.max(np.abs(pcm.astype(np.int32))) < 32767, name
    OUT.mkdir(parents=True, exist_ok=True)
    with wave.open(str(OUT / name), "wb") as audio:
        audio.setnchannels(1 if pcm.ndim == 1 else pcm.shape[1])
        audio.setsampwidth(2)
        audio.setframerate(RATE)
        audio.writeframes(pcm.tobytes())
    print(f"{name}: {len(pcm) / RATE:.2f}s, peak {peak:.2f}, {(OUT / name).stat().st_size:,} bytes")


def music():
    # Original eight-bar cue, 80 BPM. Cmaj7 - Am7 - Fmaj7 - G6, twice.
    # Chord voicing stays airy; melody leaves space for play and shoreline audio.
    beat = 0.75
    audio = np.zeros((round(24 * RATE), 2))
    chords = [(48, 55, 59, 64), (45, 55, 60, 64), (41, 53, 57, 60), (43, 55, 59, 64)]
    melodies = [
        [(0, 76), (0.75, 79), (1.5, 74), (2.5, 76), (3.25, 72)],
        [(0.5, 72), (1.25, 76), (2.0, 79), (3.0, 76)],
        [(0, 77), (0.75, 76), (1.5, 72), (2.75, 69), (3.5, 72)],
        [(0.5, 74), (1.5, 71), (2.5, 69), (3.25, 67)],
        [(0, 72), (0.75, 76), (1.5, 79), (2.25, 83), (3.5, 79)],
        [(0.5, 76), (1.25, 72), (2.25, 69), (3.25, 72)],
        [(0, 77), (1.0, 76), (1.75, 72), (2.75, 69)],
        [(0.5, 71), (1.5, 74), (2.5, 79), (3.5, 74)],
    ]
    for bar in range(8):
        start = bar * 4 * beat
        chord = chords[bar % 4]
        for voice, midi in enumerate(chord[1:]):
            add(audio, pad(midi), start, 0.018, (voice - 1) * 0.4, True)
        for step, midi in melodies[bar]:
            add(audio, pluck(midi), start + step * beat, 0.24, -0.20, True)
        for step, voice in [(0.5, 1), (1.75, 2), (2.5, 3), (3.5, 2)]:
            add(audio, pluck(chord[voice], 1.05, 0.18), start + step * beat, 0.095, 0.35, True)
        for step in [0, 2.5]:
            add(audio, bass(chord[0]), start + step * beat, 0.19, 0, True)
        for step in [1, 3]:
            add(audio, hand_drum(), start + step * beat, 0.07, 0.08, True)
        for step in range(8):
            add(audio, shaker(), start + step * beat / 2, 0.05 if step % 2 else 0.03, (-1) ** step * 0.45, True)
    # Circular diffuse echoes preserve decaying notes through the loop boundary.
    dry = audio.copy()
    for delay, gain in [(0.1875, 0.16), (0.375, 0.10), (0.5625, 0.06)]:
        audio += np.roll(dry[:, ::-1], round(delay * RATE), axis=0) * gain
    save("music.wav", audio, 0.52)


def periodic_noise(seconds, low, high):
    count = round(seconds * RATE)
    frequencies = np.fft.rfftfreq(count, 1.0 / RATE)
    white = RNG.normal(size=count)
    spectrum = np.fft.rfft(white)
    filter_shape = (1 - np.exp(-(frequencies / low) ** 2)) * np.exp(-(frequencies / high) ** 2)
    shaped = np.fft.irfft(spectrum * filter_shape, n=count)
    return shaped / np.std(shaped)


def ambience():
    seconds = 16.0
    t = timeline(seconds)
    channels = []
    for offset in [0, 1.3]:
        swell = (0.5 + 0.5 * np.sin(2 * np.pi * 3 * t / seconds + offset)) ** 2
        deep = periodic_noise(seconds, 35, 370)
        foam = periodic_noise(seconds, 700, 2800)
        wash = deep * (0.14 + 0.20 * swell) + foam * (0.025 + 0.075 * swell)
        channels.append(wash)
    audio = np.stack(channels, axis=1)
    # Share some pressure between channels for a wide but stable shoreline bed.
    audio = 0.75 * audio + 0.25 * audio[:, ::-1]
    save("ambience.wav", audio, 0.24)


def effects():
    pickup = np.zeros(round(0.85 * RATE))
    for offset, midi in [(0.0, 84), (0.09, 88), (0.18, 91)]:
        add(pickup, pluck(midi, 0.65, 0.32), offset, 0.6)
    save("pickup.wav", pickup, 0.48)

    complete = np.zeros(round(2.6 * RATE))
    for offset, midi in [(0, 72), (0.14, 76), (0.28, 79), (0.5, 84), (0.72, 88), (0.94, 91)]:
        add(complete, pluck(midi, 1.5, 0.28), offset, 0.5 if midi < 84 else 0.4)
    for midi in [60, 64, 67, 72]:
        add(complete, pad(midi, 2.0), 0.5, 0.06)
    save("complete.wav", complete, 0.55)

    t = timeline(0.23)
    phase = 2 * np.pi * (240 * t + 800 * t * t)
    jump = np.sin(phase) * np.sin(np.pi * t / 0.23) ** 2 * np.exp(-9 * t)
    save("jump.wav", jump, 0.30)

    t = timeline(0.075)
    click = (np.sin(2 * np.pi * 940 * t) + 0.28 * np.sin(2 * np.pi * 1510 * t))
    click *= np.minimum(t / 0.002, 1) * np.exp(-85 * t) * np.minimum((0.075 - t) / 0.01, 1)
    save("click.wav", click, 0.26)

    t = timeline(3)
    phase = 2 * np.pi * 55 * t + 0.12 * np.sin(2 * np.pi * 4 * t)
    engine = np.sin(phase) + 0.25 * np.sin(2 * phase) + 0.09 * np.sin(3 * phase)
    engine *= 0.85 + 0.15 * np.cos(2 * np.pi * 11 * t)
    save("engine.wav", engine, 0.21)


if __name__ == "__main__":
    music()
    ambience()
    effects()
    total = sum(path.stat().st_size for path in OUT.glob("*.wav"))
    assert total < 8_000_000, f"Audio exceeds mobile size budget: {total} bytes"
    print(f"Total audio: {total:,} bytes. All signals finite and below clipping.")
