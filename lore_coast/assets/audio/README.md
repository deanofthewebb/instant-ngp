# Lore Coast audio

All audio in this folder was composed and synthesized specifically for Lore Coast by the project's procedural audio generator. No recordings, existing songs, third-party samples, or external sample libraries were used. The melody, harmony arrangement, percussion, and effects are original to this project. These assets can be used and modified with the game.

Run `python tools/generate_audio.py` from an environment with NumPy to reproduce the WAV files. The generator uses a fixed random seed. It writes 22,050 Hz, signed 16-bit PCM WAV files and verifies finite sample values, no clipping, and a combined size under 8 MB.

| File | Duration | Channels | Purpose |
| --- | --- | --- | --- |
| `music.wav` | 24 s | Stereo | Original eight-bar coastal cue, 80 BPM; warm mallet melody, soft plucks, restrained bass and hand percussion. |
| `ambience.wav` | 16 s | Stereo | Gentle surf washes, synthesized from filtered periodic noise. |
| `engine.wav` | 3 s | Mono | Quiet rounded boat-engine idle. |
| `pickup.wav` | 0.85 s | Mono | Three-note reward sparkle. |
| `complete.wav` | 2.6 s | Mono | Ascending mission completion phrase with a warm chord. |
| `jump.wav` | 0.23 s | Mono | Small rising movement sound. |
| `click.wav` | 0.075 s | Mono | Short wooden interface tick. |

`music.wav`, `ambience.wav`, and `engine.wav` are designed for seamless looping. Enable forward looping on those streams in Godot, or configure it when loading the WAV. Music notes and reverberation tails wrap around the buffer; ambience uses periodic noise and integer-cycle swells; the engine uses integer-cycle oscillators. The other clips are one-shots with shaped attacks and releases. WAV loop metadata is intentionally not required.

Recommended starting player levels: music −15 dB, ambience −12 dB, engine −15 dB, pickup/completion −8 dB, jump −12 dB, and click −14 dB. Adjust against gameplay and device speakers. Every source is already below full scale, leaving headroom for simultaneous effects.
