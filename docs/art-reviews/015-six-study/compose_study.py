"""Compose labeled, uncropped plates from the fresh Blender import's studio renders."""

import argparse
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

PAPER = "#f1f0eb"
INK = "#252b34"


def caption_font(size):
    return ImageFont.truetype(
        str(
            Path(__file__).resolve().parents[3]
            / "lore_coast/assets/fonts/CharacterBold.ttf"
        ),
        size,
    )


def plate(frames, output, captions):
    sheet = Image.new("RGB", (1646, 702), PAPER)
    text = ImageDraw.Draw(sheet)
    for i, (name, caption) in enumerate(captions):
        x = 18 + 540 * i
        with Image.open(frames / (name + ".png")) as still:
            assert still.size == (530, 640)
            sheet.paste(still.convert("RGB"), (x, 12))
        text.text((x + 2, 662), caption, font=caption_font(22), fill=INK)
    sheet.save(output, quality=94, subsampling=0, optimize=True)


def scale_check(frames, output):
    # The imported 3.30 m character occupies roughly 556 of 640 source pixels.
    sheet = Image.new("RGB", (650, 257), PAPER)
    draw = ImageDraw.Draw(sheet)
    for i, (name, size, caption) in enumerate(
        [
            ("front", (181, 219), "Front · 190 px"),
            ("three-quarter", (104, 126), "Turn · 110 px"),
            ("apex", (104, 126), "Toss · 110 px"),
        ]
    ):
        x = [15, 268, 476][i]
        with Image.open(frames / (name + ".png")) as still:
            sheet.paste(
                still.convert("RGB").resize(size, Image.Resampling.LANCZOS),
                (x, 226 - size[1]),
            )
        draw.text((x, 231), caption, font=caption_font(15), fill=INK)
    sheet.save(output, optimize=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("frames", type=Path)
    args = parser.parse_args()
    output = Path(__file__).resolve().parent
    plate(
        args.frames,
        output / "six-turnaround.jpg",
        [
            ("front", "Front"),
            ("three-quarter", "Three-quarter"),
            ("profile", "Profile"),
        ],
    )
    plate(
        args.frames,
        output / "six-die-gesture.jpg",
        [("cup", "Release"), ("apex", "Highest point"), ("catch", "Catch and settle")],
    )
    scale_check(args.frames, output / "six-readability.png")
