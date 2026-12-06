#!/usr/bin/env python3
"""Encode a real-time Mac play recording, including its Unreal audio when available.

Launch Tools/play-mac.sh -LoreCoastRecord and use Join manually. The game logs
its Saved/LoreCoastRecordings/<take> directory. After COMPLETE.txt appears, run

    python3 Tools/encode-play-recording.py /path/to/take --output ferry.mp4

The default uses up to the last 24 seconds, including a ferry cut that ran over
the initial recording window. --start is seconds after the first recorded
frame. --duration selects a 12–24-second excerpt. --silent omits game audio.
Requires ffmpeg with libx264, and ffprobe. Existing output is preserved.
"""

import argparse
import csv
import json
import math
import os
from pathlib import Path
import re
import shutil
import statistics
import subprocess
import tempfile
import time


def read_samples(take):
    if not (take / "COMPLETE.txt").is_file() or (take / "FAILED.txt").exists():
        raise ValueError("Waiting for a completed recording with COMPLETE.txt.")
    samples = []
    with (take / "frames.csv").open(encoding="utf-8-sig", newline="") as source:
        for row in csv.DictReader(source):
            seconds = float(row["seconds"])
            name = row["file"]
            if (not math.isfinite(seconds) or seconds < 0 or
                    (samples and seconds <= samples[-1][0])):
                raise ValueError("Frame timestamps must increase strictly.")
            if not re.fullmatch(r"frame-\d+\.jpg", name) or not (take / name).is_file():
                raise ValueError(f"Missing or invalid viewport frame {name!r}.")
            samples.append((seconds, name))
    if len(samples) < 2 or samples[-1][0] - samples[0][0] < 12:
        raise ValueError("This take contains less than 12 seconds of timestamped gameplay.")
    return samples


def select_excerpt(samples, offset, length):
    first, last = samples[0][0], samples[-1][0]
    start = max(first, last - length) if offset is None else first + offset
    end = min(last, start + length)
    if end - start < 12 - 0.00001:
        raise ValueError("The selected range contains less than 12 seconds of real gameplay.")
    # At an in-between cut, the immediately preceding frame was still on screen.
    lead = max(i for i, (stamp, _) in enumerate(samples) if stamp <= start)
    frames = [(start, samples[lead][1])] + [frame for frame in samples[lead + 1:] if frame[0] < end]
    if len(frames) < 2:
        raise ValueError("The excerpt needs successive gameplay frames.")
    return start, end, frames


def audio_input(take, start, force_silent):
    if force_silent:
        return [], "silent by request"
    report = dict(line.split("=", 1) for line in (take / "COMPLETE.txt").read_text().splitlines() if "=" in line)
    audio_start = float(report["audio_start_s"])
    if not math.isfinite(audio_start):
        raise ValueError("Invalid audio clock in COMPLETE.txt.")
    if audio_start < 0:
        return [], "silent, game audio was disabled"
    path = take / "game-audio.wav"
    # Unreal's submix WAV export can finish shortly after the frame manifest.
    for _ in range(20):
        if path.is_file() and path.stat().st_size > 44:
            probe = subprocess.run(["ffprobe", "-v", "error", "-select_streams", "a:0",
                                    "-show_entries", "stream=sample_rate", "-of", "csv=p=0", str(path)],
                                   capture_output=True, text=True)
            if probe.returncode == 0 and probe.stdout.strip().isdigit():
                break
        time.sleep(0.2)
    else:
        raise ValueError("Game audio was requested but its WAV is unavailable. Wait for export or use --silent.")
    advance = start - audio_start
    timing = ["-ss", f"{advance:.6f}"] if advance >= 0 else ["-itsoffset", f"{-advance:.6f}"]
    return [*timing, "-i", str(path)], "Unreal master game audio"


def encode(take, output, offset, length, force_silent):
    samples = read_samples(take)
    start, end, frames = select_excerpt(samples, offset, length)
    sound, sound_label = audio_input(take, start, force_silent)
    intervals = [b[0] - a[0] for a, b in zip(frames, frames[1:])] + [end - frames[-1][0]]
    # Represent sampled wall time to the nearest millisecond in the MP4 clock.
    # A crop can fall within half a millisecond of the next present.
    end_ms = round((end - start) * 1000)
    ticks = {}
    for stamp, name in frames:
        tick = round((stamp - start) * 1000)
        if tick < end_ms:
            ticks[tick] = name
    ordered = list(ticks)
    durations = [nxt - pos for pos, nxt in zip(ordered, ordered[1:] + [end_ms])]
    with tempfile.NamedTemporaryFile(mode="w", suffix=".ffconcat", dir=take, encoding="utf-8") as playlist:
        playlist.write("ffconcat version 1.0\n")
        for name, duration in zip(ticks.values(), durations):
            playlist.write(f"file {name}\noption framerate 1000\nduration {duration / 1000:.3f}\n")
        playlist.flush()
        with tempfile.TemporaryDirectory(dir=output.parent) as work:
            rendered = Path(work) / "encoded.mp4"
            command = ["ffmpeg", "-nostdin", "-v", "error", "-f", "concat", "-safe", "0",
                       "-protocol_whitelist", "file", "-i", playlist.name, *sound, "-map", "0:v:0"]
            if sound:
                command.extend(["-map", "1:a:0", "-c:a", "aac", "-b:a", "160k"])
            else:
                command.append("-an")
            # libx264 otherwise defaults the final sample to one clock tick.
            # Preserve its measured hold without inserting a duplicate picture.
            last_duration = rf"setts=duration=if(eq(N\,{len(ticks) - 1})\,{durations[-1]}\,DURATION)"
            command.extend(["-t", f"{end_ms / 1000:.3f}", "-fps_mode:v", "vfr",
                            "-enc_time_base:v", "1:1000", "-video_track_timescale", "1000",
                            "-c:v", "libx264", "-pix_fmt", "yuv420p", "-bf", "0", "-crf", "18",
                            "-bsf:v", last_duration, "-movflags", "+faststart", str(rendered)])
            subprocess.run(command, check=True)
            result = subprocess.check_output(["ffprobe", "-v", "error", "-show_entries",
                                              "stream=index,codec_type,duration:packet=stream_index,pts_time",
                                              "-of", "json", str(rendered)])
            media = json.loads(result)
            video = next(stream for stream in media["streams"] if stream["codec_type"] == "video")
            written = [round(float(packet["pts_time"]) * 1000) for packet in media["packets"]
                       if packet["stream_index"] == video["index"]]
            if written != ordered or abs(float(video["duration"]) * 1000 - end_ms) > 1:
                raise ValueError("Encoded video does not match the captured frame timestamps and final hold.")
            has_audio = any(stream["codec_type"] == "audio" for stream in media["streams"])
            if has_audio != bool(sound):
                raise ValueError("The exported audio track does not match the recording mode.")
            os.link(rendered, output)
    print(f"{output}\n{len(ticks)} captured frames across {end_ms / 1000:.3f} s, {sound_label}.")
    print(f"Median frame interval {statistics.median(intervals):.3f} s, longest {max(intervals):.3f} s.")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("take", type=Path)
    parser.add_argument("--output", type=Path, help="New MP4 path. Defaults to <take>.mp4 beside the take.")
    parser.add_argument("--start", type=float)
    parser.add_argument("--duration", type=float, default=24.0)
    parser.add_argument("--silent", action="store_true")
    args = parser.parse_args()
    if not 12 <= args.duration <= 24 or (args.start is not None and not (math.isfinite(args.start) and args.start >= 0)):
        parser.error("Use a duration from 12 to 24 seconds and a nonnegative finite start.")
    if not shutil.which("ffmpeg") or not shutil.which("ffprobe"):
        parser.error("ffmpeg and ffprobe must be on PATH.")
    take = args.take.resolve()
    output = args.output.resolve() if args.output else take.parent / (take.name + ".mp4")
    if output.exists() or output.suffix.lower() != ".mp4" or not output.parent.is_dir():
        parser.error("Choose a new .mp4 file in an existing directory.")
    try:
        encode(take, output, args.start, args.duration, args.silent)
    except (OSError, ValueError, KeyError, subprocess.CalledProcessError) as error:
        parser.exit(1, f"Recording encode failed: {error}\n")


if __name__ == "__main__":
    main()
