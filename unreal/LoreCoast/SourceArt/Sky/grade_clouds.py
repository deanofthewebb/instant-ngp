"""Bake the upper hemisphere of the published Belfast Sunset HDR to a mobile sky map."""
import argparse
import hashlib
from pathlib import Path

import cv2
import numpy as np
from PIL import Image


SOURCE_SHA256 = 'cafc52b99ce15d84bd039826a0333f5ab0259d8c1f4feb2f7faf5fafa039108a'


def bake(source, output):
    if hashlib.sha256(source.read_bytes()).hexdigest() != SOURCE_SHA256:
        raise ValueError('Expected the original Poly Haven 4K Belfast Sunset (Pure Sky) HDR.')
    raw = cv2.imread(str(source), cv2.IMREAD_UNCHANGED)
    if raw is None or raw.shape != (2048, 4096, 3):
        raise ValueError('Expected a 4096 × 2048 RGB panorama.')
    sky = raw[:1024, :, ::-1].copy()
    luma = np.maximum(sky @ np.array([.2126, .7152, .0722], np.float32), 1e-6)
    # Give the low, warm opening headroom; deepen cool cloud undersides while
    # preserving the photographed hue of the sunset and its spatial falloff.
    light = .061 * luma ** 1.65
    value = light / (1 + light / 1.6)
    warm = np.clip((sky[..., 0] / luma - 1.02) / .42, 0, 1)
    warm = (warm * warm * (3 - 2 * warm))[..., None]
    cool_tint = np.array([.69, .85, 1.21], np.float32)
    warm_tint = np.array([1.08, .83, .84], np.float32)
    graded = sky / luma[..., None] * value[..., None] * (cool_tint + warm * (warm_tint - cool_tint))
    # Store RGB radiance divided by two as sRGB. The material restores the scale
    # before the scene tonemapper. Both the sky and water use this same texture.
    linear = np.clip(graded * .5, 0, 1)
    srgb = np.where(linear <= .0031308, linear * 12.92, 1.055 * linear ** (1 / 2.4) - .055)
    image = Image.fromarray(np.rint(srgb * 255).astype(np.uint8))
    image.save(output, quality=97, subsampling=0, optimize=True)


if __name__ == '__main__':
    args = argparse.ArgumentParser(description=__doc__)
    args.add_argument('source', type=Path)
    args.add_argument('output', type=Path)
    options = args.parse_args()
    bake(options.source, options.output)
