# Three · performer study 01

**Owner selected this face for performance testing.** On December 5, 2026, the owner said **“Keep these faces and test their performances”** about Two and Three. The studio mesh stays at Study 01 for the gameplay test. Her lever reach, expression in motion and iPad appearance still await owner review.

Three holds one hand on her hip and lifts the other to address the audience. The three gold tips, red buttons and separate yellow blocks stay visible in the front and three-quarter views. The profile exposes the depth of her eyes, lips and cap. These are studio stills from a fresh Blender import of the [authored GLB](../../../unreal/LoreCoast/SourceArt/Characters/SM_CoastThree_Study01.glb).

![Front, 32-degree three-quarter and profile views of Three on a studio sweep](three-turnaround.jpg)

## Reference and sculpt

| Feature | Evidence used |
| --- | --- |
| Eyes and expression | In NCETM’s *One, Two, Three!* support deck, slide 8 shows Three glancing aside. Slides 9 and 17 show different eye openings and different amounts of visible tooth. These are credited show stills. Study 01 uses the open eye pose, with a narrow band of ochre around each white, a slightly sideways gaze and an upturned red mouth. [NCETM teaching deck](https://www.ncetm.org.uk/media/5mkddxwb/series_01_episode_05_numberblocks-support-materials_one-two-three_april-2018.pptx) |
| Crown and three buttons | The front view on slide 17 gives the cap three separate gold tips. The middle point stands highest, the outer tips lean outward and the lower red edge arches above the eyes. Three round objects are attached vertically to the middle cell in this pose. The sculpt retains all three on the chest. [NCETM teaching deck](https://www.ncetm.org.uk/media/5mkddxwb/series_01_episode_05_numberblocks-support-materials_one-two-three_april-2018.pptx) |
| Stage gesture | The publisher depicts Three with a hand at her hip and the other raised below three airborne balls. That illustration supplies the arm gesture. The teaching-deck still supplies the button position, so the mesh has exactly three red buttons and no extra airborne copies. Three’s introductory episode supplies the performance reference for a later moving study. [Publisher illustration](https://www.blocksuniverse.tv/numberblocks/how-it-works) · [Three](https://www.blocksuniverse.tv/numberblocks-episodes/three) |

At play distance the red crown and three buttons read first. The side glance is much subtler. The full-figure profile shows how quickly the raised hand hides its wrist and both eyes align into a single silhouette. The ochre rims and open mouth hold a fixed stage smile. In the credited front still the eyelids relax and the smile changes shape. A moving likeness review should test the transition from a half-lidded glance to eye contact, then the beat when the buttons lift from her chest. The turn needs enough time for a child to count all three objects. The gold tips also need a check against the bright sky on the pier.

## Geometry and reproduction

Three uses three 80 cm cells. The span from the underside of the lowest cell to the top of the stack is 240 cm. The eye pair spans about 72 cm across the face. The buttons measure 18 cm across. The model has one static mesh, 21,828 triangles, nine opaque material slots and no textures. Its feet are within 2 mm of the ground plane. The GLB includes the held pose and floating numeral. The exported studio model has a held expression. A separate derived runtime arm performs the lever reach. Juggling animation, recorded performance review and physical iPad assessment remain open.

The [Blender source](../../../unreal/LoreCoast/SourceArt/Characters/build_three.py) uses the same cell size and base modeling helpers as the first two cast studies. It exports the model, clears the scene and imports the written file again. The render path checks the imported mesh name, sole height and overall height before creating the studio. The three 490 × 710 px orthographic views use the same camera distance, studio lighting and color transform. The sheet arranges the original pixels left to right.

```sh
chars=unreal/LoreCoast/SourceArt/Characters
blender -b --factory-startup --python-exit-code 2 -P "$chars/build_three.py" -- \
  "$chars/SM_CoastThree_Study01.glb" --render /tmp/coast-three-review
```

Reviewed export SHA-256 `3cc9dfae32349447cb7150a6452c81f2c2e48f71d8d3553aa3b54e514a3391f6`.
