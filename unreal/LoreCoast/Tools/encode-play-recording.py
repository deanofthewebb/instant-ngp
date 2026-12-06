#!/usr/bin/env python3
"""Encode a real-time Mac play recording, including its Unreal audio when available.

Launch Tools/play-mac.sh -LoreCoastRecord and use Join manually. The game logs
its Saved/LoreCoastRecordings/<take> directory. After COMPLETE.txt appears, run

    python3 Tools/encode-play-recording.py /path/to/take --output ferry.mp4

The default uses up to the last 24 seconds, including a ferry cut that ran over
the initial recording window. --start is seconds after the first recorded
frame. --duration selects a 12–24-second excerpt, or up to 45 seconds for a
private scripted camera review. --silent omits game audio.
Requires ffmpeg with libx264, and ffprobe. Existing output is preserved.
"""

import argparse
import array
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
import wave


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


def read_audio(take):
    path = take / "game-audio.wav"
    # Unreal's submix WAV export can finish shortly after the frame manifest.
    for _ in range(20):
        if path.is_file() and path.stat().st_size > 44:
            try:
                with wave.open(str(path), "rb") as wav:
                    if wav.getnframes() and wav.getframerate() and wav.getsampwidth() == 2:
                        return path, wav.getframerate(), wav.getnframes()
            except (wave.Error, EOFError):
                pass
        time.sleep(0.2)
    raise ValueError("Game audio was requested but its PCM WAV is unavailable. Wait for export or use --silent.")


def audio_filter(rate, offset, duration):
    shift = round(offset * rate)
    return (f"atrim=start_sample={max(-shift, 0)},asetpts=PTS-STARTPTS,"
            f"adelay={max(shift, 0)}S:all=1,apad,atrim=end_sample={round(duration * rate)}")


def audio_input(take, start, duration, last_frame, force_silent):
    if force_silent:
        return [], [], "silent by request"
    report = dict(line.split("=", 1) for line in (take / "COMPLETE.txt").read_text().splitlines() if "=" in line)
    audio_start = float(report["audio_start_s"])
    if not math.isfinite(audio_start):
        raise ValueError("Invalid audio clock in COMPLETE.txt.")
    if audio_start < 0:
        return [], [], "silent, game audio was disabled"
    path, rate, count = read_audio(take)
    stop = float(report.get("audio_stop_s", last_frame))
    if abs(count / rate - (stop - audio_start)) > .25:
        raise ValueError("The master WAV does not span the recording clock. Use --silent, or explicitly "
                         "align a verified single-horn take with --repair-picture and --horn-at.")
    return ["-i", str(path)], ["-af", audio_filter(rate, audio_start - start, duration)], "continuous Unreal master game audio"


def check_crew_performances(take, start, end):
    """Require the recorded pulses and audible program in both uninterrupted takes."""
    with (take / "actions.csv").open(encoding="utf-8-sig", newline="") as source:
        events = {row["action"]: float(row["seconds"]) for row in csv.DictReader(source)}
    report = dict(line.split("=", 1) for line in (take / "COMPLETE.txt").read_text().splitlines() if "=" in line)
    audio_start = float(report["audio_start_s"])
    if start > events["board two"] or end < events["sound playback finished"] + 1.3:
        raise ValueError("The public crew film must include both boardings, both takes and their ferry reply.")
    with wave.open(str(take / "game-audio.wav"), "rb") as wav:
        rate = wav.getframerate()
        for maker in ("paper", "sound"):
            times = [events[f"{maker} pulse {i}"] for i in range(1, 6)]
            if times != sorted(set(times)):
                raise ValueError(f"The {maker} take is missing its five ordered live pulses.")
            # The game and audio threads tick independently. Measure a small
            # window around each pulse, ending before the next scheduled attack.
            release = events[f"{maker} playback finished"]
            windows = [(stamp - .07, min(stamp + .25, following - .05))
                       for stamp, following in zip(times, times[1:] + [release])]
            if maker == "sound":
                windows.append((release + .1, release + 1.25))
            for first, last in windows:
                wav.setpos(max(0, round((first - audio_start) * rate)))
                pcm = array.array("h", wav.readframes(round((last - first) * rate)))
                if os.sys.byteorder != "little":
                    pcm.byteswap()
                if not any(abs(sample) >= 33 for sample in pcm):
                    raise ValueError(f"No audible game audio in the {maker} passage at {first:.2f} seconds.")


def repair_horn(take, picture, output, cue):
    # Reuse the existing frame edits, crop and packet timestamps. Both archival WAVs
    # contain one horn, with a little quiet mixer preroll before the actual tone.
    path, rate, _ = read_audio(take)
    with wave.open(str(path), "rb") as wav:
        channels = wav.getnchannels()
        pcm = array.array("h", wav.readframes(wav.getnframes()))
    if os.sys.byteorder != "little":
        pcm.byteswap()
    onset = next((i // channels for i, value in enumerate(pcm) if abs(value) >= 33), None)
    if onset is None:
        raise ValueError("The WAV contains no measurable horn (-60 dBFS threshold).")
    def tracks(file):
        return json.loads(subprocess.check_output(["ffprobe", "-v", "error", "-show_streams", "-of", "json", str(file)]))["streams"]
    video = next(s for s in tracks(picture) if s["codec_type"] == "video")
    duration = float(video["duration"])
    if not math.isfinite(cue) or not 0 <= cue < duration:
        raise ValueError("Set --horn-at to the horn onset on the existing picture's timeline.")
    with tempfile.TemporaryDirectory(dir=output.parent) as work:
        rendered = Path(work) / "reclocked.mp4"
        subprocess.run(["ffmpeg", "-nostdin", "-v", "error", "-i", str(picture), "-i", str(path),
                        "-map", "0:v:0", "-c:v", "copy", "-map", "1:a:0",
                        "-af", audio_filter(rate, cue - onset / rate, duration), "-c:a", "aac", "-b:a", "160k",
                        "-movflags", "+faststart", str(rendered)], check=True)
        streams = tracks(rendered)
        if len(streams) != 2 or any(abs(float(s["duration"]) - duration) > .002 for s in streams):
            raise ValueError("Reclocked picture and sound do not end together.")
        os.link(rendered, output)
    print(f"{output}\nCopied {video['width']} × {video['height']} picture. "
          f"Horn at {cue:.6f} s, WAV threshold at {onset/rate:.6f} s, duration {duration:.6f} s.")


def encode(take, output, offset, length, force_silent):
    samples = read_samples(take)
    start, end, frames = select_excerpt(samples, offset, length)
    intervals = [b[0] - a[0] for a, b in zip(frames, frames[1:])] + [end - frames[-1][0]]
    # Represent sampled wall time to the nearest millisecond in the MP4 clock.
    # A crop can fall within half a millisecond of the next present.
    end_ms = round((end - start) * 1000)
    sound, audio_effects, sound_label = audio_input(take, start, end_ms / 1000, samples[-1][0], force_silent)
    crew_film = "input=scripted public Five and quay gameplay" in (take / "COMPLETE.txt").read_text().splitlines()
    if crew_film:
        if not sound:
            raise ValueError("The public crew film needs its recorded game audio.")
        check_crew_performances(take, start, end)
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
            if crew_film:
                command.extend(["-metadata", "title=Lore Coast | Five at the quay",
                                "-metadata", "comment=Scripted actions in live Mac Unreal Metal gameplay. "
                                "Real viewport timing and recorded game audio."])
            if sound:
                command.extend(["-map", "1:a:0", *audio_effects, "-c:a", "aac", "-b:a", "160k"])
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
            if has_audio and abs(float(next(s for s in media["streams"] if s["codec_type"] == "audio")["duration"])
                                 - end_ms / 1000) > .002:
                raise ValueError("The audio track and the frame clock have different durations.")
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
    parser.add_argument("--repair-picture", type=Path, help="Copy an existing edited MP4's video when repairing a verified single-horn take.")
    parser.add_argument("--horn-at", type=float, help="For --repair-picture, audible horn onset in edited picture seconds.")
    args = parser.parse_args()
    take = args.take.resolve()
    marker = take / "COMPLETE.txt"
    fields = marker.read_text().splitlines() if marker.is_file() else []
    private_camera = "private_story=1" in fields and "input=scripted private sibling camera review" in fields
    limit = 45 if private_camera else 24
    if not 12 <= args.duration <= limit or (args.start is not None and not (math.isfinite(args.start) and args.start >= 0)):
        parser.error(f"Use a duration from 12 to {limit} seconds and a nonnegative finite start.")
    if not shutil.which("ffmpeg") or not shutil.which("ffprobe"):
        parser.error("ffmpeg and ffprobe must be on PATH.")
    output = args.output.resolve() if args.output else take.parent / (take.name + ".mp4")
    project = Path(__file__).resolve().parents[1]
    checkout = project.parents[1]
    private_recordings = project / "Saved" / "PrivateStoryRecordings"
    if checkout in output.parents and private_recordings not in output.parents:
        if "PrivateStoryRecordings" in take.parts or "private_story=1" in fields:
            parser.error("Save this private recording under Saved/PrivateStoryRecordings or outside the checkout.")
    if output.exists() or output.suffix.lower() != ".mp4" or not output.parent.is_dir():
        parser.error("Choose a new .mp4 file in an existing directory.")
    try:
        if args.repair_picture is not None or args.horn_at is not None:
            if args.repair_picture is None or args.horn_at is None or args.silent or args.start is not None:
                raise ValueError("Use --repair-picture and --horn-at together for one verified archival horn.")
            repair_horn(take, args.repair_picture.resolve(), output, args.horn_at)
        else:
            encode(take, output, args.start, args.duration, args.silent)
    except (OSError, ValueError, KeyError, subprocess.CalledProcessError) as error:
        parser.exit(1, f"Recording encode failed: {error}\n")


if __name__ == "__main__":
    main()
