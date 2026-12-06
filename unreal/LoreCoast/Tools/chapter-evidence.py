#!/usr/bin/env python3
"""Turn one scripted review's output into the pictures an art review shows.

RUN is a folder written by Tools/review-journey.py (actions.csv, frames/, game-audio.wav).
Writes DEST/<name>-frames.jpg, six moments in two rows, and DEST/<name>.mp4, the review with
the game's own sound, both starting at the action whose text contains --from (default: the
first action after the dock).

    python3 Tools/chapter-evidence.py RUN DEST NAME [--from "splits into"] [--moments 2,4,6,8,10,12]
"""
import argparse
import csv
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
    parser.add_argument('--moments', default=None, help='six action numbers (1 is the first shown), comma separated')
    args = parser.parse_args()
    with (args.run/'actions.csv').open(newline='') as stream:
        rows = [(float(line[0]), ','.join(line[1:])) for line in list(csv.reader(stream))[1:] if line]
    first = next((i for i, (_, text) in enumerate(rows) if args.start and args.start in text), 1 if len(rows) > 1 else 0)
    shown = rows[first:]
    frames = {int(path.stem.split('-')[1]): path for path in (args.run/'frames').glob('frame-*.jpg')}
    last = max(frames)

    def frame_at(seconds):
        want = min(last, max(1, round(seconds*RATE)+1))
        return frames[min(frames, key=lambda number: abs(number-want))]

    if args.moments:
        picks = [int(value)-1 for value in args.moments.split(',')]
    else:
        picks = [round(i*(len(shown)-1)/5) for i in range(6)]
    if len(picks) != 6 or min(picks) < 0 or max(picks) >= len(shown):
        raise SystemExit(f'--moments takes six numbers from 1 to {len(shown)}')
    stills = []
    for pick in picks:
        # Just before the next action, when this one's animation has settled.
        until = shown[pick+1][0] if pick+1 < len(shown) else shown[pick][0]+2.2
        stills.append(frame_at(max(shown[pick][0]+.5, until-.15)))
    args.dest.mkdir(parents=True, exist_ok=True)
    board = args.dest/(args.name+'-frames.jpg')
    inputs = [item for still in stills for item in ('-i', str(still))]
    subprocess.run(['ffmpeg', '-nostdin', '-loglevel', 'error', '-y', *inputs, '-filter_complex',
                    ''.join(f'[{i}:v]scale=640:-1[s{i}];' for i in range(6)) +
                    '[s0][s1][s2]hstack=3[a];[s3][s4][s5]hstack=3[b];[a][b]vstack', '-q:v', '4', str(board)], check=True)
    begin = max(0., shown[0][0]-.6)
    start_frame = round(begin*RATE)+1
    missing = [number for number in range(start_frame, last+1) if number not in frames]
    film = args.dest/(args.name+'.mp4')
    if missing:
        print(f'film not written: {len(missing)} frames after {begin:.1f} s were not kept (review the chapter on its own)')
    else:
        with tempfile.TemporaryDirectory() as scratch:
            sound = Path(scratch)/'cut.wav'
            length = (last-start_frame+1)/RATE
            subprocess.run(['ffmpeg', '-nostdin', '-loglevel', 'error', '-y', '-ss', f'{begin:.3f}', '-t', f'{length:.3f}',
                            '-i', str(args.run/'game-audio.wav'), str(sound)], check=True)
            subprocess.run(['ffmpeg', '-nostdin', '-loglevel', 'error', '-y', '-framerate', str(RATE), '-start_number',
                            str(start_frame), '-t', f'{length:.3f}', '-i', str(args.run/'frames/frame-%05d.jpg'), '-i', str(sound),
                            '-c:v', 'libx264', '-pix_fmt', 'yuv420p', '-crf', '27', '-preset', 'slow', '-vf', 'scale=960:-2',
                            '-c:a', 'aac', '-b:a', '96k', '-movflags', '+faststart', '-shortest', str(film)], check=True)
        print(f'{film} {film.stat().st_size/1e6:.1f} MB, {length:.0f} s')
    print(board, 'moments:', '; '.join(shown[pick][1][:48] for pick in picks))


if __name__ == '__main__':
    main()
