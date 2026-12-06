#!/usr/bin/env python3
"""Play the scripted public coastal journey in a clean standalone Mac game and keep its evidence.

The game starts from a fresh save in a temporary project root whose Content, Source and
Binaries link to this project. It boards the cab with Five's packed case, drives both roads,
walks the lookout, opens the map room, plays Seven's rail and then each later chapter up to
--through. The take's action log, verdict, game audio and a sample of frames are copied to
OUT, and the temporary root is removed. Run `bash Tools/play-mac.sh --prepare-only` first
after changing source art. Use one review at a time: each game needs several GB of memory.

    python3 Tools/review-journey.py OUT [--through twenty-one] [--mobile]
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


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('out', type=Path)
    parser.add_argument('--through', choices=CHAPTERS, default='twenty-one')
    parser.add_argument('--mobile', action='store_true', help='use the Mac mobile renderer (ES3.1)')
    parser.add_argument('--timeout', type=int, default=720)
    args = parser.parse_args()
    flags, marker = CHAPTERS[args.through]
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
                for name in ('actions.csv', 'COMPLETE.txt', 'FAILED.txt', 'game-audio.wav'):
                    if (take/name).exists():
                        shutil.copy(take/name, out/name)
                frames = sorted(take.glob('frame-*.jpg'))
                (out/'frames').mkdir(exist_ok=True)
                # Every sixth frame of the journey, every frame of the last 48 seconds.
                for i, frame in enumerate(frames):
                    if i % 6 == 0 or i >= len(frames) - 720:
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
