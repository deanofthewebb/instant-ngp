#!/usr/bin/env python3
"""Render the real inline SVG animator into a reproducible representative GIF.
Requires Python Playwright, Chromium, and ffmpeg. No runtime/network art dependencies.
"""
from pathlib import Path
import shutil
from tempfile import TemporaryDirectory
import argparse
import subprocess
from playwright.sync_api import sync_playwright

ROOT = Path(__file__).resolve().parents[2]
CASES = [(1, 1, 1), (3, 2, 1), (15, 10, 5), (27, 20, 7), (88, 80, 8), (100, 90, 10)]


def render(output: Path, chromium: str | None, fps: int = 12) -> None:
    source = (ROOT / "tools/cast_review/motion.js").read_text()
    html = '<!doctype html><meta charset="utf-8"><style>body{margin:0;background:#fffaf0}#motion{width:960px}</style><div id="motion"></div><script>' + source + '</script>'
    with TemporaryDirectory(prefix="lore-motion-frames-") as directory:
        frames = Path(directory)
        with sync_playwright() as playwright:
            browser = playwright.chromium.launch(executable_path=chromium, headless=True, args=["--no-sandbox"])
            page = browser.new_page(viewport={"width": 960, "height": 900}, device_scale_factor=1)
            page.set_content(html)
            errors = []
            page.on("pageerror", lambda error: errors.append(str(error)))
            frame_index = 0
            for number, left, right in CASES:
                page.evaluate("""([n,l,r])=>{window.demo=initCastMotion(document.querySelector('#motion'),n,l,r,{reducedMotion:false,showUnitLabels:true});}""", [number, left, right])
                timeline = [0.0] * 4
                timeline += [((i / 16) ** 2 * (3 - 2 * i / 16)) for i in range(1, 17)]
                timeline += [1.0] * 5
                timeline += [1 - ((i / 16) ** 2 * (3 - 2 * i / 16)) for i in range(1, 17)]
                timeline += [0.0] * 4
                for progress in timeline:
                    result = page.evaluate("""p=>{demo.setProgress(p);return demo.getState()}""", progress)
                    expected = 2 if number == 1 else number
                    assert result["cellCount"] == expected and len(set(result["unitIds"])) == expected
                    page.screenshot(path=str(frames / f"{frame_index:04d}.png"))
                    frame_index += 1
                print(f"Rendered {number}: join and subtract, {expected} persistent cells", flush=True)
            browser.close()
            if errors:
                raise RuntimeError(errors)
        output.parent.mkdir(parents=True, exist_ok=True)
        subprocess.run(["ffmpeg", "-hide_banner", "-loglevel", "error", "-y", "-framerate", str(fps), "-i", str(frames / "%04d.png"), "-vf", "scale=720:-1:flags=lanczos,palettegen=max_colors=192:stats_mode=diff", str(frames / "palette.png")], check=True)
        subprocess.run(["ffmpeg", "-hide_banner", "-loglevel", "error", "-y", "-framerate", str(fps), "-i", str(frames / "%04d.png"), "-i", str(frames / "palette.png"), "-lavfi", "scale=720:-1:flags=lanczos[x];[x][1:v]paletteuse=dither=bayer:bayer_scale=3", "-loop", "0", str(output)], check=True)
        print(f"Saved {output} ({frame_index} frames, {frame_index/fps:.2f} seconds)")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--output", type=Path, default=ROOT / "docs/cast/motion-demo.gif")
    parser.add_argument("--chromium", default=shutil.which("chromium"))
    args = parser.parse_args()
    render(args.output, args.chromium)
