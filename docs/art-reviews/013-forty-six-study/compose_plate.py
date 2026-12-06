"""Lay out the actual Blender renders and an explicitly labeled count diagram."""
import json
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

OUT=Path(__file__).resolve().parent
ROOT=OUT.parents[2]
FONT=ROOT/'lore_coast/assets/fonts/CharacterBold.ttf'
INK='#203745';MUTED='#5A6D76';PAPER='#F6F2E8';GREEN='#65B742';PURPLE='#8651AB'


def font(size):return ImageFont.truetype(str(FONT),size)


def main():
    evidence=json.loads((OUT/'counts-and-render-evidence.json').read_text())
    image=Image.new('RGB',(2048,1240),PAPER);draw=ImageDraw.Draw(image)
    draw.text((44,30),'FORTY-SIX  /  A FACE YOU CAN FIND',font=font(43),fill=INK)
    draw.text((46,91),'013 • Comparative concept • Fresh Blender renders • Awaiting owner review',font=font(20),fill=MUTED)
    for x in [32,704,1376]:
        draw.rounded_rectangle((x,150,x+640,1142),radius=22,fill='#FFFFFF',outline='#DDD9CF',width=2)
    draw.text((57,174),'A   CURRENT FORMATION',font=font(23),fill=INK)
    draw.text((57,210),'2 columns × 23 rows = 46',font=font(21),fill=MUTED)
    draw.text((729,174),'B   PROPOSED SECOND POSE',font=font(23),fill=INK)
    draw.text((729,210),'6 × 7 base + 4-cell cap = 46',font=font(21),fill=MUTED)
    for filename,at in [('current-2x23.png',(32,254)),('proposed-6x7-plus4.png',(704,254))]:
        with Image.open(OUT/filename) as render:
            image.paste(render,at,render)
    current,compact=evidence['variants']
    old_w=current['face_bbox_pixels'][0];new_w=compact['face_bbox_pixels'][0]
    draw.text((57,1104),f'Face spans {old_w:.0f}px in this full-figure frame',font=font(18),fill=MUTED)
    draw.text((729,1104),f'Same face geometry • {new_w/old_w:.1f}× screen width',font=font(18),fill='#347C6A')
    draw.text((1401,174),'C   FACE DETAIL',font=font(23),fill=INK)
    draw.text((1401,210),'Same compact scene; only camera changes',font=font(19),fill=MUTED)
    with Image.open(OUT/'face-detail.png') as render:
        image.paste(render,(1376,254),render)
    draw.text((1401,705),'COUNT AUDIT  /  46 UNIQUE UNITS',font=font(22),fill=INK)
    draw.text((1401,741),'Diagram below is a count key, not a render.',font=font(17),fill=MUTED)
    tile=37;x0=1403;y0=786
    for row in compact['units']:
        x,y,z=row['center'];grid_col=round(x+2.5);grid_row=round(z-min(r['center'][2] for r in compact['units']))
        left=x0+grid_col*tile;top=y0+(7-grid_row)*tile
        color='#'+row['color']
        draw.rounded_rectangle((left,top,left+tile-2,top+tile-2),radius=4,fill=color,outline='#FFFFFF',width=1)
        text=str(row['id']);bounds=draw.textbbox((0,0),text,font=font(13))
        draw.text((left+(tile-2-(bounds[2]-bounds[0]))/2,top+8),text,font=font(13),fill='#FFFFFF' if row['color']=='8651AB' else '#183720')
    tx=1660
    for index,line in enumerate(['7 complete rows','of 6 = 42', '', '+ 4 on top', '= 46', '', '40 green units','+ 6 violet units', '', 'No units added','or hidden in depth.']):
        draw.text((tx,790+index*25),line,font=font(20 if index in (3,4) else 18),fill=INK if index in (3,4) else MUTED)
    draw.line((44,1170,2004,1170),fill='#CFCABC',width=2)
    draw.text((46,1187),'CONCEPT, NOT CANON  •  Same palette, face dimensions and studio recipe  •  Catalog 046 and native atlases unchanged',font=font(18),fill=MUTED)
    image.save(OUT/'forty-six-comparison.jpg',quality=94,subsampling=0)
    print(OUT/'forty-six-comparison.jpg')


if __name__=='__main__':main()
