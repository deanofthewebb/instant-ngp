#!/usr/bin/env python3
"""Make storyboard sheets from a scripted journey: one labelled still for each chosen action.

RUN is a folder written by Tools/review-journey.py (actions.csv, frames.csv, frames/). SHOTS
is a JSON file:

    {"sheets": [{"file": "chapter-3.jpg", "columns": 3, "shots": [
        {"label": "18 · The bridge opens both ways", "action": "eighteen crosses the level bridge"}]}]}

Each still is the picture on screen just before the action that follows the first action
whose text contains "action", when its animation has settled. The sheets are written to
OUT. A shot whose action is not in the run stops the command, so a sheet never shows the
wrong moment.

    python3 Tools/story-sheet.py RUN SHOTS.json OUT
"""
import argparse
import bisect
import csv
import json
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

RATE = 15
WIDTH, HEIGHT, BAR = 640, 480, 44
FONTS = ('/System/Library/Fonts/Supplemental/Arial Bold.ttf', '/System/Library/Fonts/Helvetica.ttc',
         '/Library/Fonts/Arial.ttf')


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('run', type=Path)
    parser.add_argument('shots', type=Path)
    parser.add_argument('out', type=Path)
    args = parser.parse_args()
    with (args.run/'actions.csv').open(newline='') as stream:
        actions = [(float(line[0]), ','.join(line[1:])) for line in list(csv.reader(stream))[1:] if line]
    frames = {int(path.stem.split('-')[1]): path for path in (args.run/'frames').glob('frame-*.jpg')}
    taken = {}
    if (args.run/'frames.csv').exists():
        with (args.run/'frames.csv').open(newline='') as stream:
            taken = {int(Path(line[1]).stem.split('-')[1]): float(line[0]) for line in list(csv.reader(stream))[1:] if line}
    if not taken:
        taken = {number: (number-1)/RATE for number in frames}
    kept = sorted((seconds, number) for number, seconds in taken.items() if number in frames)
    stamps = [seconds for seconds, _ in kept]
    font = next((ImageFont.truetype(name, 22) for name in FONTS if Path(name).exists()), ImageFont.load_default())
    args.out.mkdir(parents=True, exist_ok=True)
    for sheet in json.loads(args.shots.read_text())['sheets']:
        columns = int(sheet.get('columns', 3))
        shots = sheet['shots']
        rows = -(-len(shots)//columns)
        board = Image.new('RGB', (columns*WIDTH, rows*(HEIGHT+BAR)), (38, 50, 56))
        draw = ImageDraw.Draw(board)
        for place, shot in enumerate(shots):
            found = next((i for i, (_, text) in enumerate(actions) if shot['action'] in text), None)
            if found is None:
                raise SystemExit(f'{sheet["file"]}: no action contains {shot["action"]!r}')
            until = actions[found+1][0] if found+1 < len(actions) else actions[found][0]+2.2
            seconds = max(actions[found][0]+.5, until-.15)
            still = frames[kept[max(0, bisect.bisect_right(stamps, seconds+1e-6)-1)][1]]
            x, y = (place % columns)*WIDTH, (place//columns)*(HEIGHT+BAR)
            board.paste(Image.open(still).convert('RGB').resize((WIDTH, HEIGHT), Image.LANCZOS), (x, y))
            draw.text((x+12, y+HEIGHT+9), shot['label'], font=font, fill=(245, 240, 225))
        board.save(args.out/sheet['file'], quality=84)
        print(args.out/sheet['file'], f'{len(shots)} stills')


if __name__ == '__main__':
    main()
