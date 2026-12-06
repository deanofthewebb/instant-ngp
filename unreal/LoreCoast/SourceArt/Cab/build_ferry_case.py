"""Author the shore courier's hinged canvas case, aligned to the five brass supports."""
from math import cos, pi, sin
from pathlib import Path
import sys
import bpy

OUT = Path(__file__).resolve().parent
sys.path.insert(0, str(OUT.parent))
from coastal_prop_geometry import block, export, line, pin, surface

bpy.ops.wm.read_factory_settings(use_empty=True)
for name, finish in {
    'Case_ocean_canvas': ((.076, .204, .180), .78, 0),
    'Waxed_binding': ((.052, .086, .067), .48, .05),
    'Honey_leather': ((.31, .133, .053), .48, .06),
    'Sand_thread': ((.73, .54, .32), .64, 0),
    'Brushed_brass': ((.55, .32, .112), .31, .76),
    'Blackened_pin': ((.095, .067, .043), .41, .55),
    'Paper_lining': ((.50, .57, .45), .87, 0),
    'Deck_label': ((.76, .65, .44), .72, 0),
}.items():
    surface(name, *finish)

def rounded_rectangle(x, y, width, depth, radius):
    points=[]
    for cx, cy, start in ((width/2-radius, depth/2-radius, 0),
                          (-width/2+radius, depth/2-radius, pi/2),
                          (-width/2+radius, -depth/2+radius, pi),
                          (width/2-radius, -depth/2+radius, 3*pi/2)):
        for i in range(5):
            angle = start + i*pi/8
            points.append((x + cx + radius*cos(angle), y + cy + radius*sin(angle)))
    return points

def welt(name, y, width, depth, z, radius, material):
    points=rounded_rectangle(0, y, width, depth, 3.2)
    line(name, [(x, yy, z) for x, yy in points], radius, material, closed=True)

# The body origin is the tabletop. The paper can physically sit inside the open well.
block('Bound canvas sole', (0,24,3), (102,44,5.5), 'Waxed_binding', 2.15)
block('Loose felt cushion', (0,24,6.7), (96,38,3.3), 'Paper_lining', 1.35)
for sign in (-1,1):
    block('Sewn end wall', (sign*49.6,24,11), (3.2,44,14.4), 'Case_ocean_canvas', 1.35)
    block('Sewn long wall', (0,24+sign*20.6,11), (100,3.4,14.4), 'Case_ocean_canvas', 1.45)
    for x in (-42,42):
        pin('Foot rivet', (x,24+sign*18,1.4), (x,24+sign*18,.1), 1.05, 'Blackened_pin')
welt('Lower leather bead',24,102,44,4.1,.55,'Honey_leather')
welt('Case opening piping',24,100.8,42,17.8,.74,'Honey_leather')
for x in (-35,35):
    block('Luggage dancer plate',(x,2.2,12),(5.8,1.2,7.4),'Brushed_brass',.45)
    for z in (9.8,14.2):
        pin('Peened fastener',(x,1.2,z),(x,1.75,z),.59,'Blackened_pin')
    pin('Hinge barrel',(x-6.2,45.8,18.5),(x+6.2,45.8,18.5),1.15,'Brushed_brass')
for x in (-21,21):
    block('Handle rosette',(x,2.1,11.3),(4.7,1.4,5.2),'Brushed_brass',.6)
line('Leather carry handle',[(-21,1.1,11.4),(-16,-2.5,8.3),(-11,-3.6,7.7),
                             (11,-3.6,7.7),(16,-2.5,8.3),(21,1.1,11.4)],1.5,'Honey_leather',True)
export(OUT, 'SM_CoastCourierCase')

# Separate pivot on the rear hinge. Both faces are visible as the player raises the lid.
block('Padded lid',(0,-22,0),(103.4,45,4.4),'Case_ocean_canvas',1.9)
block('Soft insert',(0,-22,-2.4),(96.2,38.4,1.9),'Paper_lining',.78)
welt('Lid edging',-22,102,44,1.25,.74,'Honey_leather')
welt('Inner seam',-22,96.5,38.5,-2.8,.35,'Sand_thread')
for x in (-35,35):
    block('Saddle strap',(x,-22,2.15),(5.7,44.6,.95),'Honey_leather',.37)
    for side in (-1,1):
        line('Strap stitch',[(x+side*2.17,-42.8,2.67),(x+side*2.17,-1.3,2.67)],.13,'Sand_thread')
    block('Clasp tongue',(x,-43.5,.25),(5.8,2.4,4.8),'Brushed_brass',.68)
    for side in (-1,1):
        pin('Hinge knuckle',(x+side*5.5,0,0),(x+side*3,0,0),1.3,'Blackened_pin')
# Quilting and an embossed ferry emblem make the lid legible when open.
for sign in (-1,1):
    for i in range(3):
        line('Lining seam',[(sign*(14+i*9),-39.5,-3.42),(sign*(28+i*7),-24,-3.42)],.17,'Sand_thread')
block('Oval luggage ticket',(0,-23,2.42),(22,11,1.1),'Deck_label',.5)
line('Ferry hull',[(-7,-23,3.04),(-4,-26,3.04),(3.5,-26,3.04),(7,-23,3.04),(-7,-23,3.04)],.48,'Waxed_binding')
line('Folded sail',[(-2.5,-22.5,3.04),(0,-18.6,3.04),(3,-22.5,3.04)],.4,'Waxed_binding')
export(OUT, 'SM_CoastCourierLid')
