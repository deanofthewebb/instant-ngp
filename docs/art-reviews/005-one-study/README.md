# One · character likeness study

**Owner review pending.** These three studio views show a hand-built 3D asset rendered in Blender 5.2.1 LTS with Cycles. The near-front view tests the recognisability of One's eye, smile, limbs and floating numeral. The other angles expose the decisions about depth. Unreal gameplay capture and physical iPad review are still pending.

![One shown near-front, at three-quarter and in profile in Blender](one-study.jpg)

## Reference and measurements

On December 5, 2026, local execution inspected slide 17 of the NCETM's *Numberblocks Support Materials, Series 1 Episode 5, One, Two, Three*. It credits the images to Alphablocks Ltd., 2017. Its near-front One is the embedded 300 × 169 image named `image20.png`. Slide 8's `image7.png` shows One in a tilted, bent-arm pose with the side of the block visible. Both are stills. The publisher independently identifies the bright red single block and its large round eye. [NCETM original teaching deck](https://www.ncetm.org.uk/media/5mkddxwb/series_01_episode_05_numberblocks-support-materials_one-two-three_april-2018.pptx) · [Publisher's character guide](https://www.blocksuniverse.tv/numberblocks/how-it-works)

The inspected teaching deck's SHA-256 is `9027d1440435a5b4244b60e83d63742919fd3919c7a9088c6f5e7ecf84d890db`. The geometry and all three review images here were made locally. Compare the near-front projection with slide 17. The measurements below use the apparent block width, approximately 68 pixels in the reference and 256 pixels in the original 540 × 650 studio frame. A pixel of threshold or edge uncertainty matters at the reference's scale.

| Feature | Reference | Rendered candidate |
| --- | --- | --- |
| Visible eye white, including the area behind the pupil | 30 × 33 px. Width is 44% of the block. | 116 × 127 px. Width is 45% of the block. |
| Dark pupil | 18 × 20 px. Width is 26% of the block. | 66 × 74 px. Width is 26% of the block. |
| Numberling | Plain round-ended stroke, about 6 × 34 px. Height is 50% of the block width. | 22 × 126 px. Height is 49% of the block width. |
| Bright torso patch | Frequently sampled rendered sRGB around (226, 22, 31). | Median sRGB (237, 26, 34) in a flat left-cheek patch. The studio face is slightly brighter. |

The red eye surround, continuous tapered limbs, slightly asymmetric smile and two narrow tooth edges were modeled from the visible near-front shapes. The eye catchlight comes from the studio lights. Color samples include each scene's lighting and color transform. They do not determine the underlying series shader.

## Model and reproduction

The [Blender builder](../../../unreal/LoreCoast/SourceArt/Characters/build_one.py) generates [SM_CoastOne.glb](../../../unreal/LoreCoast/SourceArt/Characters/SM_CoastOne.glb) as one grounded static mesh with eight texture-free material slots and 6,130 triangles. The neutral cube is 0.80 m wide. Its underside is 0.38 m above the soles and its top is at 1.18 m. The numberling starts at 1.233 m and ends at 1.63 m. Blender uses +Z up and the face points toward −Y. The glTF file uses +Y up and +Z toward the viewer. Its origin lies between the soles at ground level.

From the repository root, the following rebuilds the GLB and renders the original three study views into a local review directory.

```sh
blender -b --factory-startup --python-exit-code 2 \
  --python unreal/LoreCoast/SourceArt/Characters/build_one.py \
  -- --render-dir /tmp/lore-coast-one-views
```

## Critique and next review

At full size, the front eye and numeral track the reference proportions. The smile reads as two bright arcs in the three-quarter view. Compare its tooth exposure against a second smiling episode frame before settling the expression. The rim and projecting eye extend approximately 10.6 cm forward of the cube at the pupil. From the side the separate face relief is conspicuous. A verified episode profile is needed to judge that projection, the limb depth, and the thickness of the numberling. The three-quarter studio lighting leaves the eye catchlight less distinct than in front. Recheck the eye and the dark numberling against the actual terminal sky and canopy.

A static study cannot establish the quality of a blink, an expression change, a join or a split. The neutral stance has a fixed gaze and no rig. The next character review needs motion and a normal gameplay-distance frame, with separate owner decisions on the likeness, expression and movement. This sheet carries no owner approval.

The [smile revision and episode profile check](smile-revision.md) follow this submission. The two studies can be reviewed side by side.
