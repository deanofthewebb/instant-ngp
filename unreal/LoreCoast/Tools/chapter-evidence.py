#!/usr/bin/env python3
"""Turn one scripted review's output into the pictures an art review shows.

RUN is a folder written by Tools/review-journey.py (actions.csv, frames.csv, frames/, game-audio.wav).
Writes DEST/<name>-frames.jpg, six moments in two rows, and DEST/<name>.mp4, the review with
the game's own sound, both starting at the action whose text contains --from (default: the
first action after the dock) and ending before the action whose text contains --until
(default: the end of the run). In a run of several chapters, --from is this chapter's first
action and --until the next chapter's.

The recorder samples fifteen frames a second and skips a slot it cannot keep, so a frame's
number does not give its time. frames.csv does, and both the stills and the film are cut by
it: the film repeats the last kept frame over a skipped slot, which keeps it in step with
the sound. A run without frames.csv is read as a steady fifteen a second.

When another chapter follows in the run, it opens in the same tick as this chapter's last
action (its reopen), so nothing after that action is shown: the last still and the film's
last frame are the picture just before it.

    python3 Tools/chapter-evidence.py RUN DEST NAME [--from "forty splits"] [--until "forty-two splits"]
                                      [--moments 2,4,6,8,10,12]
"""
import argparse
import bisect
import csv
import os
from pathlib import Path
import subprocess
import tempfile

RATE = 15  # frames a second in a review film


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('run', type=Path)
    parser.add_argument('dest', type=Path)
    parser.add_argument('name')
    parser.add_argument('--from', dest='start', default=None, help='text of the first action to show')
    parser.add_argument('--until', dest='stop', default=None, help='text of the first action after the ones to show')
    parser.add_argument('--moments', default=None, help='six action numbers (1 is the first shown), comma separated')
    args = parser.parse_args()
    with (args.run/'actions.csv').open(newline='') as stream:
        rows = [(float(line[0]), ','.join(line[1:])) for line in list(csv.reader(stream))[1:] if line]
    first = next((i for i, (_, text) in enumerate(rows) if args.start and args.start in text), 1 if len(rows) > 1 else 0)
    after = next((i for i, (_, text) in enumerate(rows) if i > first and args.stop and args.stop in text), len(rows))
    shown = rows[first:after]
    # The film ends at this chapter's last action when another chapter follows (the next one opens
    # in that same tick), or a little after the run's last action has settled.
    finish = shown[-1][0]-1e-3 if after < len(rows) else None
    frames = {int(path.stem.split('-')[1]): path for path in (args.run/'frames').glob('frame-*.jpg')}
    taken = {}  # every frame the recorder took, kept or not: number -> seconds on the actions' clock
    if (args.run/'frames.csv').exists():
        with (args.run/'frames.csv').open(newline='') as stream:
            taken = {int(Path(line[1]).stem.split('-')[1]): float(line[0]) for line in list(csv.reader(stream))[1:] if line}
    if not taken:
        taken = {number: (number-1)/RATE for number in range(1, max(frames)+1)}
    kept = sorted((seconds, number) for number, seconds in taken.items() if number in frames)
    stamps = [seconds for seconds, _ in kept]

    def frame_at(seconds):
        # The picture on screen at that time: the last kept frame taken at or before it.
        return frames[kept[max(0, bisect.bisect_right(stamps, seconds+1e-6)-1)][1]]

    if args.moments:
        picks = [int(value)-1 for value in args.moments.split(',')]
    else:
        picks = [round(i*(len(shown)-1)/5) for i in range(6)]
    if len(picks) != 6 or min(picks) < 0 or max(picks) >= len(shown):
        raise SystemExit(f'--moments takes six numbers from 1 to {len(shown)}')
    stills = []
    for pick in picks:
        # Just before the next action, when this one's animation has settled.
        until = shown[pick+1][0] if pick+1 < len(shown) else finish if finish else shown[pick][0]+2.2
        seconds = max(shown[pick][0]+.5, until-.15)
        stills.append(frame_at(min(seconds, finish) if finish else seconds))
    args.dest.mkdir(parents=True, exist_ok=True)
    board = args.dest/(args.name+'-frames.jpg')
    inputs = [item for still in stills for item in ('-i', str(still))]
    subprocess.run(['ffmpeg', '-nostdin', '-loglevel', 'error', '-y', *inputs, '-filter_complex',
                    ''.join(f'[{i}:v]scale=640:-1[s{i}];' for i in range(6)) +
                    '[s0][s1][s2]hstack=3[a];[s3][s4][s5]hstack=3[b];[a][b]vstack', '-q:v', '4', str(board)], check=True)
    begin = max(0., shown[0][0]-.6)
    missing = [number for number, seconds in taken.items() if seconds >= begin and number not in frames]
    film = args.dest/(args.name+'.mp4')
    if missing:
        print(f'film not written: {len(missing)} frames after {begin:.1f} s were not kept (review the chapter on its own)')
    else:
        with tempfile.TemporaryDirectory() as scratch:
            sound = Path(scratch)/'cut.wav'
            slots = int(((finish if finish else stamps[-1])-begin)*RATE)+1
            length = slots/RATE
            for slot in range(slots):
                os.symlink(frame_at(begin+slot/RATE).resolve(), Path(scratch)/f'slot-{slot+1:05d}.jpg')
            subprocess.run(['ffmpeg', '-nostdin', '-loglevel', 'error', '-y', '-ss', f'{begin:.3f}', '-t', f'{length:.3f}',
                            '-i', str(args.run/'game-audio.wav'), str(sound)], check=True)
            subprocess.run(['ffmpeg', '-nostdin', '-loglevel', 'error', '-y', '-framerate', str(RATE),
                            '-t', f'{length:.3f}', '-i', str(Path(scratch)/'slot-%05d.jpg'), '-i', str(sound),
                            '-c:v', 'libx264', '-pix_fmt', 'yuv420p', '-crf', '27', '-preset', 'slow', '-vf', 'scale=960:-2',
                            '-c:a', 'aac', '-b:a', '96k', '-movflags', '+faststart', '-shortest', str(film)], check=True)
        print(f'{film} {film.stat().st_size/1e6:.1f} MB, {length:.0f} s')
    print(board, 'moments:', '; '.join(shown[pick][1][:48] for pick in picks))


if __name__ == '__main__':
    main()
