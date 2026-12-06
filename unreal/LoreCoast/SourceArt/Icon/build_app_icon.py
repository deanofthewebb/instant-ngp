#!/usr/bin/env python3
"""Draw the Lore Coast app icon: the paper ferry with its two lit windows under the shore lantern.

Original art for this game. Writes the iOS icon set Unreal's Xcode project picks up from
Build/IOS/Resources/Assets.xcassets (no transparency, as the App Store requires).

    python3 SourceArt/Icon/build_app_icon.py
"""
import json
from pathlib import Path

from PIL import Image, ImageChops, ImageDraw, ImageFilter

PROJECT = Path(__file__).resolve().parents[2]
OUT = PROJECT/'Build/IOS/Resources/Assets.xcassets/AppIcon.appiconset'
S = 2048  # drawn at twice the largest size, then reduced


def blend(a, b, t):
    return tuple(round(a[i]+(b[i]-a[i])*t) for i in range(3))


def glow(size, centre, radius, colour, strength):
    layer = Image.new('RGB', (size, size), (0, 0, 0))
    draw = ImageDraw.Draw(layer)
    x, y = centre
    draw.ellipse((x-radius, y-radius, x+radius, y+radius), fill=tuple(round(c*strength) for c in colour))
    return layer.filter(ImageFilter.GaussianBlur(radius*.55))


def main():
    horizon = round(S*.60)
    image = Image.new('RGB', (S, S))
    draw = ImageDraw.Draw(image)
    night, dusk, shore = (22, 34, 66), (33, 92, 112), (247, 190, 120)
    for y in range(horizon):
        t = y/horizon
        draw.line((0, y, S, y), fill=blend(night, dusk, t**1.4) if t < .82 else blend(dusk, shore, ((t-.82)/.18)**2*.55))
    deep, near = (15, 58, 104), (10, 34, 70)
    for y in range(horizon, S):
        draw.line((0, y, S, y), fill=blend(deep, near, (y-horizon)/(S-horizon)))
    # The far shore and its lantern.
    draw.polygon([(0, horizon), (0, horizon-70), (S*.18, horizon-120), (S*.42, horizon-58), (S*.60, horizon-24),
                  (S*.74, horizon)], fill=(24, 62, 74))
    lamp = (round(S*.215), round(S*.33))
    draw.rectangle((lamp[0]-13, lamp[1], lamp[0]+13, horizon-112), fill=(20, 44, 58))
    draw.rounded_rectangle((lamp[0]-54, lamp[1]-70, lamp[0]+54, lamp[1]+46), 20, fill=(255, 214, 122))
    draw.polygon([(lamp[0]-74, lamp[1]-70), (lamp[0]+74, lamp[1]-70), (lamp[0], lamp[1]-128)], fill=(20, 44, 58))
    image = ImageChops.screen(image, glow(S, lamp, 330, (255, 190, 96), .62))
    image = ImageChops.screen(image, glow(S, (lamp[0], lamp[1]-10), 110, (255, 226, 160), .9))
    draw = ImageDraw.Draw(image)
    # Light on the water: short warm strokes under the lantern, cooler ones across the bay.
    for row in range(26):
        y = horizon+26+row*31
        reach = 80+row*15
        for k in range(3):
            x = lamp[0]+((row*97+k*211) % (2*reach))-reach
            draw.rounded_rectangle((x-64, y, x+64, y+9), 5, fill=blend((255, 200, 120), deep, .28+row*.022))
        x = (row*389) % S
        draw.rounded_rectangle((x-120, y+14, x+120, y+21), 4, fill=blend((120, 178, 214), deep, .55))
    # The folded paper ferry.
    cx, deck, keel, top = round(S*.56), round(S*.615), round(S*.775), round(S*.25)
    half, foot, sail = round(S*.36), round(S*.215), round(S*.20)
    paper, shade, fold = (252, 246, 228), (222, 213, 190), (238, 230, 207)
    shadow = Image.new('L', (S, S), 0)
    ImageDraw.Draw(shadow).polygon([(cx-half, keel+34), (cx+half, keel+34), (cx+foot, keel+150), (cx-foot, keel+150)], fill=120)
    image.paste((6, 22, 48), mask=shadow.filter(ImageFilter.GaussianBlur(40)))
    draw = ImageDraw.Draw(image)
    draw.polygon([(cx-sail, deck), (cx, top), (cx, deck)], fill=paper)
    draw.polygon([(cx, deck), (cx, top), (cx+sail, deck)], fill=shade)
    draw.polygon([(cx-half, deck), (cx, deck), (cx, keel), (cx-foot, keel)], fill=fold)
    draw.polygon([(cx, deck), (cx+half, deck), (cx+foot, keel), (cx, keel)], fill=paper)
    draw.polygon([(cx-half, deck), (cx+half, deck), (cx+half-40, deck+26), (cx-half+40, deck+26)], fill=(255, 251, 240))
    # Two punched windows, lit from the lantern.
    for x in (cx-round(S*.118), cx+round(S*.062)):
        window = (x, deck+62, x+112, deck+174)
        image = ImageChops.screen(image, glow(S, (x+56, deck+118), 120, (255, 176, 70), .55))
        draw = ImageDraw.Draw(image)
        draw.rounded_rectangle(window, 14, fill=(255, 196, 92))
        draw.rounded_rectangle((x+16, deck+78, x+96, deck+158), 8, fill=(255, 232, 170))
    OUT.mkdir(parents=True, exist_ok=True)
    sizes = {'Icon1024.png': 1024, 'IPhoneIcon60@2x.png': 120, 'IPadIcon76@2x.png': 152, 'IPadIcon83.5@2x.png': 167}
    for name, size in sizes.items():
        image.resize((size, size), Image.LANCZOS).save(OUT/name, optimize=True)
    (OUT/'Contents.json').write_text(json.dumps({'images': [
        {'size': '60x60', 'idiom': 'iphone', 'filename': 'IPhoneIcon60@2x.png', 'scale': '2x'},
        {'size': '76x76', 'idiom': 'ipad', 'filename': 'IPadIcon76@2x.png', 'scale': '2x'},
        {'size': '83.5x83.5', 'idiom': 'ipad', 'filename': 'IPadIcon83.5@2x.png', 'scale': '2x'},
        {'size': '1024x1024', 'idiom': 'ios-marketing', 'filename': 'Icon1024.png', 'scale': '1x'}],
        'info': {'version': 1, 'author': 'xcode'}}, indent=2)+'\n')
    (OUT.parent/'Contents.json').write_text(json.dumps({'info': {'version': 1, 'author': 'xcode'}}, indent=2)+'\n')
    print('wrote', OUT)


if __name__ == '__main__':
    main()
