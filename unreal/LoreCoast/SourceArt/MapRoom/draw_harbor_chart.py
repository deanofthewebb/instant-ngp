"""Engrave the story's two harbor lights and tidal flats on the projection cloth."""
from math import atan2, cos, hypot, pi, sin
from pathlib import Path
from random import Random
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).parent
SCALE = 2
WIDTH, HEIGHT = 1024, 520
ink = Image.new('RGB', (WIDTH*SCALE, HEIGHT*SCALE), '#c8d5cb')
pen = ImageDraw.Draw(ink)

def points(coords):
    return [(round(x*SCALE), round(y*SCALE)) for x, y in coords]

def stroke(coords, tint, width=1):
    pen.line(points(coords), fill=tint, width=round(width*SCALE), joint='curve')

def area(coords, tint):
    pen.polygon(points(coords), fill=tint)

def font(size, italic=False):
    choices = [('Georgia Italic.ttf' if italic else 'Georgia.ttf'),
               ('DejaVuSerif-Italic.ttf' if italic else 'DejaVuSerif.ttf')]
    for folder in ('/System/Library/Fonts/Supplemental','/usr/share/fonts/truetype/dejavu'):
        for name in choices:
            if (Path(folder)/name).is_file():
                return ImageFont.truetype(str(Path(folder)/name), size*SCALE)
    return ImageFont.load_default(size=size*SCALE)

def label(x, y, caption, size=12, color='#546353', italic=False, anchor='mm'):
    pen.text((round(x*SCALE), round(y*SCALE)), caption, font=font(size,italic), fill=color,anchor=anchor)

def shore(samples):
    # The same arm of land forks into channels; each successive contour stays offshore.
    coast=[]
    for a,b in zip(samples,samples[1:]):
        steps=max(2,round(hypot(b[0]-a[0],b[1]-a[1])/4))
        for j in range(steps):
            t=j/steps; x=a[0]+t*(b[0]-a[0]); y=a[1]+t*(b[1]-a[1]);angle=atan2(b[1]-a[1],b[0]-a[0]);
            rough=(sin(.077*x+.121*y)*1.65+sin(.21*x-.08*y)*.7)*sin(pi*t)
            coast.append((x-sin(angle)*rough,y+cos(angle)*rough))
    coast.append(samples[-1]);return coast

west=shore([(-20,-8),(108,21),(105,48),(126,66),(107,95),(119,120),(87,149),(104,182),(151,196),(174,237),(208,242),(210,282),(239,302),(220,312),(180,294),(144,297),(119,277),(120,253),(89,239),(57,252),(64,278),(48,301),(4,296),(-20,320)])
east=shore([(1044,490),(974,466),(927,434),(941,393),(884,364),(863,329),(891,300),(857,269),(813,255),(801,225),(772,211),(782,199),(817,201),(847,220),(896,213),(914,229),(938,227),(944,202),(956,180),(999,165),(1044,173)])

def layered(coast, edge, drift):
    for dist, tint in ((40,'#b8caca'),(24,'#becfc9'),(10,'#cbd7c7')):
        line=[(x+drift*dist*(.73+.22*sin(y*.037)),y+dist*.17*sin(x*.02)) for x,y in coast]
        area([*line,*edge],tint); stroke(line,'#a2b7b3',.7)
    area([*coast,*edge],'#e2d2a9');stroke(coast,'#71817a',1.7)
    for dist in (4,9):
        stroke([(x-drift*dist,y) for x,y in coast],'#c4b78e',.65)
layered(west,[(-40,320),(-40,-20)],1)
layered(east,[(1060,160),(1060,510)],-1)
for x in range(40,1020,96):stroke([(x,14),(x,505)],'#b4c3b7',.55)
for y in range(37,500,78):stroke([(15,y),(1008,y)],'#b4c3b7',.55)
rand=Random(42)
for row in range(4):
    for col in range(8):
        x=82+col*120+rand.randint(-21,21);y=112+row*97+rand.randint(-19,19)
        if (210<x<856 and not 415<x<621) or (row==3 and col<=3):
            label(x,y,str(rand.choice([3,4,6,7,9,11,12,14,18,19])),10,'#91a49e',True)
# Sparse guide marks leave the silhouette and its two windows clear as the player steers.
for j in range(37):
    t=j/36; x=238+(782-238)*t; y=300+(198-300)*t+12*sin(2*pi*t)
    if j%2==0:stroke([(x-2,y+.4),(x+2,y-.4)],'#909d88',1)
for x,y,name,align in ((237,300,'West Light',-1),(782,198,'East Light',1)):
    for r in (10,14):
        pen.ellipse([*points([(x-r,y-r),(x+r,y+r)])],outline='#a99873',width=1*SCALE)
    label(x+align*42,y-24,name,14,'#5a675e',True)
label(521,62,'THE INNER ROADSTEAD',22,'#65756c')
stroke([(420,82),(605,82)],'#829388',.8)
# Eight-point compass rose on the clear southwest apron.
cx,cy=84,408
for k in range(8):
    a=-pi/2+k*pi/4; r=24 if k%2==0 else 14
    tip=(cx+cos(a)*r,cy+sin(a)*r);side=(-sin(a)*3.4,cos(a)*3.4)
    area([(cx,cy),tip,(cx+side[0],cy+side[1])],'#637970');area([(cx,cy),tip,(cx-side[0],cy-side[1])],'#c5b587')
label(cx,cy-34,'N',10);label(790,457,'Depths in fathoms',11,'#718375',True)
for pad in (8,12):stroke([(pad,pad),(WIDTH-pad,pad),(WIDTH-pad,HEIGHT-pad),(pad,HEIGHT-pad),(pad,pad)],'#859487',.7)
for x in range(20,1007,12):
    l=7 if (x-20)%60==0 else 3
    stroke([(x,13),(x,13+l)],'#909d90',.8); stroke([(x,HEIGHT-13),(x,HEIGHT-13-l)],'#909d90',.8)
ink.resize((WIDTH,HEIGHT),Image.Resampling.LANCZOS).save(ROOT/'T_CoastHarborChart.png',optimize=True)
