#!/usr/bin/env python3
"""Play the scripted public coastal journey in a clean standalone Mac game and keep its evidence.

The game starts from a fresh save in a temporary project root whose Content, Source and
Binaries link to this project. It boards the cab with Five's packed case, drives both roads,
walks the lookout, opens the map room, plays Seven's rail and then each later chapter up to
--through. The take's action log, frame times, verdict, game audio and a sample of frames are copied to
OUT, and the temporary root is removed. Run `bash Tools/play-mac.sh --prepare-only` first
after changing source art. Use one review at a time: each game needs several GB of memory.

    python3 Tools/review-journey.py OUT [--through twenty-one | --through 50] [--mobile] [--all-frames]

A journey keeps every sixth frame and every frame of its last 48 seconds. --all-frames keeps
them all (about 1 GB for the journey through 50), which Tools/story-sheet.py needs for exact stills.

A later chapter can be reviewed on its own. The film still starts at the dock, then every
earlier chapter is played to its end through its own rules and saved (no hand-made saves),
the map room opens and the chapter's scripted review runs. --to continues through later
chapters in story order.

    python3 Tools/review-journey.py OUT --chapter 24 [--to 27] [--mobile]

--map-room N shows the map room itself with every chapter before N saved complete (0: the whole
story): first its next place, then the opened places.
"""
import argparse
import os
from pathlib import Path
import shutil
import signal
import subprocess
import tempfile
import time

PROJECT = Path(__file__).resolve().parents[1]
APP = os.environ.get('UE_ROOT', '/Users/Shared/Epic Games/UE_5.8') + '/Engine/Binaries/Mac/UnrealEditor.app'
CHAPTERS = {
    'seven': ([], 'Map room review'),
    'eight': (['-LoreCoastEightReview'], 'Eight courtyard review'),
    'nine': (['-LoreCoastEightReview', '-LoreCoastNineReview'], 'Nine bench review'),
    'ten': (['-LoreCoastEightReview', '-LoreCoastNineReview', '-LoreCoastTenReview'], 'Ten duet review'),
    'twelve': (['-LoreCoastEightReview', '-LoreCoastNineReview', '-LoreCoastTenReview', '-LoreCoastTwelveReview'],
               'Twelve crane review'),
    'fifteen': (['-LoreCoastEightReview', '-LoreCoastNineReview', '-LoreCoastTenReview', '-LoreCoastTwelveReview',
                 '-LoreCoastFifteenReview'], 'Fifteen harbor review'),
    'eighteen': (['-LoreCoastEightReview', '-LoreCoastNineReview', '-LoreCoastTenReview', '-LoreCoastTwelveReview',
                  '-LoreCoastFifteenReview', '-LoreCoastEighteenReview'], 'Eighteen lock review'),
    'twenty': (['-LoreCoastEightReview', '-LoreCoastNineReview', '-LoreCoastTenReview', '-LoreCoastTwelveReview',
                '-LoreCoastFifteenReview', '-LoreCoastEighteenReview', '-LoreCoastTwentyReview'], 'Twenty garden review'),
    'twenty-one': (['-LoreCoastEightReview', '-LoreCoastNineReview', '-LoreCoastTenReview', '-LoreCoastTwelveReview',
                    '-LoreCoastFifteenReview', '-LoreCoastEighteenReview', '-LoreCoastTwentyReview',
                    '-LoreCoastTwentyOneReview'], 'Twenty-One overlook review'),
}

# Story order after Eight: number, review flag, the name its review logs.
STORY = [
    (9, 'LoreCoastNineReview', 'Nine bench review'),
    (10, 'LoreCoastTenReview', 'Ten duet review'),
    (12, 'LoreCoastTwelveReview', 'Twelve crane review'),
    (15, 'LoreCoastFifteenReview', 'Fifteen harbor review'),
    (18, 'LoreCoastEighteenReview', 'Eighteen lock review'),
    (20, 'LoreCoastTwentyReview', 'Twenty garden review'),
    (21, 'LoreCoastTwentyOneReview', 'Twenty-One overlook review'),
    (24, 'LoreCoastTwentyFourReview', 'Twenty-Four trolley review'),
    (25, 'LoreCoastTwentyFiveReview', 'Twenty-Five panel review'),
    (27, 'LoreCoastTwentySevenReview', 'Twenty-Seven model review'),
    (30, 'LoreCoastThirtyReview', 'Thirty canopy review'),
    (34, 'LoreCoastThirtyFourReview', 'Thirty-Four dishes review'),
    (35, 'LoreCoastThirtyFiveReview', 'Thirty-Five signal review'),
    (36, 'LoreCoastThirtySixReview', 'Thirty-Six floor review'),
    (40, 'LoreCoastFortyReview', 'Forty doors review'),
    (42, 'LoreCoastFortyTwoReview', 'Forty-Two routes review'),
    (45, 'LoreCoastFortyFiveReview', 'Forty-Five forest review'),
    (48, 'LoreCoastFortyEightReview', 'Forty-Eight lift review'),
    (50, 'LoreCoastFiftyReview', 'Fifty postcard review'),
]


def chapter_flags(first, last):
    numbers = [number for number, _, _ in STORY]
    if first not in numbers or last not in numbers or last < first:
        raise SystemExit('--chapter and --to take main mission numbers in story order: ' + ', '.join(map(str, numbers)))
    span = [row for row in STORY if first <= row[0] <= last]
    return ['-LoreCoastChapter=%d' % first] + ['-' + flag for _, flag, _ in span], span[-1][2]


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('out', type=Path)
    parser.add_argument('--through', default='twenty-one',
                        help='the last chapter of the journey from the dock: ' + ', '.join(CHAPTERS) +
                             ', or a later main mission number such as 50')
    parser.add_argument('--mobile', action='store_true', help='use the Mac mobile renderer (ES3.1)')
    parser.add_argument('--chapter', type=int, help='begin at this later chapter, with every earlier one saved complete')
    parser.add_argument('--to', type=int, help='with --chapter: continue through this chapter')
    parser.add_argument('--map-room', type=int, metavar='N', help='show the map room with every chapter before N complete')
    parser.add_argument('--all-frames', action='store_true', help='keep every frame of a journey from the dock')
    parser.add_argument('--timeout', type=int, default=720)
    args = parser.parse_args()
    if args.map_room is not None:
        flags, marker = ['-LoreCoastMapRoomAt=%d' % args.map_room], 'Map room places review'
        args.chapter = args.chapter or args.map_room or 99
    elif args.chapter:
        flags, marker = chapter_flags(args.chapter, args.to or args.chapter)
    elif args.to:
        raise SystemExit('--to needs --chapter')
    elif args.through in CHAPTERS:
        flags, marker = CHAPTERS[args.through]
    else:
        # The journey from the dock, played on through the later chapters as each unlocks the next.
        later = [row for row in STORY if row[0] > 21 and args.through.isdigit() and row[0] <= int(args.through)]
        if not later or later[-1][0] != int(args.through):
            raise SystemExit('--through takes ' + ', '.join(CHAPTERS) + ' or a later main mission number: ' +
                             ', '.join(str(row[0]) for row in STORY if row[0] > 21))
        flags, marker = CHAPTERS['twenty-one'][0] + ['-' + flag for _, flag, _ in later], later[-1][2]
    out = args.out.resolve()
    out.mkdir(parents=True, exist_ok=True)
    if not (PROJECT/'Binaries/Mac/libUnrealEditor-LoreCoast.dylib').is_file():
        raise SystemExit('Build LoreCoastEditor first (bash Tools/play-mac.sh --prepare-only).')
    root = Path(tempfile.mkdtemp(prefix='lore-review-'))
    for name in ('Content', 'Source', 'Binaries'):
        (root/name).symlink_to(PROJECT/name)
    shutil.copyfile(PROJECT/'LoreCoast.uproject', root/'LoreCoast.uproject')
    shutil.copytree(PROJECT/'Config', root/'Config')
    log = root/'journey.log'
    command = ['/usr/bin/open', '-g', '-j', '-n', '-a', APP, '--args', str(root/'LoreCoast.uproject'), '-game',
               '-RenderOffscreen', '-windowed', '-unattended', '-ResX=1024', '-ResY=768', '-corelimit=4',
               '-ini:Engine:[Audio]:UnfocusedVolumeMultiplier=1.0', '-LoreCoastCabReview', *flags]
    if args.mobile:
        command += ['-FeatureLevelES31', '-mobilepreview']
    command.append('-abslog='+str(log))
    subprocess.run(command, check=True)
    verdict = 'timeout'
    try:
        for _ in range(args.timeout):
            text = log.read_text(errors='replace') if log.exists() else ''
            takes = list((root/'Saved/LoreCoastCabFilms').glob('*'))
            if takes and ((takes[0]/'FAILED.txt').exists() or ((takes[0]/'COMPLETE.txt').exists() and marker in text)):
                time.sleep(1)
                take = takes[0]
                verdict = 'complete' if (take/'COMPLETE.txt').exists() else 'failed'
                for name in ('actions.csv', 'frames.csv', 'COMPLETE.txt', 'FAILED.txt', 'game-audio.wav'):
                    if (take/name).exists():
                        shutil.copy(take/name, out/name)
                frames = sorted(take.glob('frame-*.jpg'))
                (out/'frames').mkdir(exist_ok=True)
                # Every sixth frame of the journey and every frame of its last 48 seconds;
                # every frame of a review that begins at a chapter.
                for i, frame in enumerate(frames):
                    if args.chapter or args.all_frames or i % 6 == 0 or i >= len(frames) - 720:
                        shutil.copy(frame, out/'frames'/frame.name)
                break
            if 'Fatal error:' in text or 'Log file closed' in text:
                verdict = 'stopped'
                break
            time.sleep(1)
    finally:
        for line in subprocess.check_output(['ps', '-axo', 'pid=,command='], text=True).splitlines():
            if APP+'/Contents/MacOS/UnrealEditor ' in line and '-abslog='+str(log) in line:
                os.kill(int(line.split(None, 1)[0]), signal.SIGTERM)
        time.sleep(3)
        if log.exists():
            shutil.copy(log, out/'journey.log')
        for name in ('Content', 'Source', 'Binaries'):
            (root/name).unlink()
        shutil.rmtree(root, ignore_errors=True)
    summary = [line for line in (out/'journey.log').read_text(errors='replace').splitlines()
               if 'review completed' in line or 'review failed' in line] if (out/'journey.log').exists() else []
    for line in summary:
        print(line.split('Display: ', 1)[-1])
    print('verdict', verdict)
    return 0 if verdict == 'complete' else 1


if __name__ == '__main__':
    raise SystemExit(main())
