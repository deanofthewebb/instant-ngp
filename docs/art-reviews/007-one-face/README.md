# One · eye and smile, revision 03

**Selected by Dean for gameplay review.** On December 5, 2026, Dean’s direction on the preceding still-likeness study was “Keep the proportions and refine the smile and eye profile”. After seeing the Face 03 comparison, Dean chose “Keep this face for the gameplay review”. This carries the face into the lantern sequence. Its expression and readability in motion, and its physical iPad presentation, await review.

![Matched front, three-quarter and side close-ups from independent Blender imports of Smile 02 and Face 03](one-face-comparison.jpg)

**Eye.** In the right column, follow the leading edge from red through white to black. Smile 02 has a separate protruding pupil and a ridge around the white. Face 03 uses one curved shell. The red, white and black surfaces meet at two rings of 56 vertices each. The exported positions and normals coincide exactly at every seam vertex. The central projection from the front of the cube decreases from 10.6 cm to 8.5 cm, or 13.3% to 10.6% of the cube width. The frontal outer rim remains 52.6 × 56.4 cm, the sclera footprint 36.6 × 40.0 cm and the pupil footprint 21.2 × 23.6 cm.

**Smile.** The corner openings move inward and the lower tooth rises 2.5 mm at the centre. The original outer lip, its asymmetric sweep and its 40.6 cm width are retained. In the front frame, two pale shapes now nearly meet in the middle and a dark pocket remains on either side. The angled eye has a weaker catchlight than the front eye. The smile corners still read darker and broader than in the credited still. The terminal lighting and the size of One's face on an iPad screen may change how much expression survives.

![Matched full-figure near-front, three-quarter and profile views of Smile 02 and Face 03](one-turnaround.jpg)

## Reference evidence

| ID | Observation |
| --- | --- |
| OFF-ONE-FRONT | NCETM’s *One, Two, Three*, slide 17, contains a near-frontal 300 × 169 still credited to Alphablocks Ltd. The two pale tooth shapes approach each other centrally, leaving two separate dark corners. The body spans about 68 pixels. The image used here was extracted from the publisher’s deck on December 5. [Credited teaching deck](https://www.ncetm.org.uk/media/5mkddxwb/series_01_episode_05_numberblocks-support-materials_one-two-three_april-2018.pptx) |
| OFF-ONE-PROFILE | During One’s turn at the mirror in *Another One!*, a narrow white edge projects beyond the red plane, and the lip projects less. The prior frame-by-frame inspection estimated the eye relief at roughly 10–17% of visible cube depth around 1:05.14. Body tilt and camera perspective limit precision. The continuous curve is a modeling choice. [Publisher episode page](https://www.blocksuniverse.tv/numberblocks-episodes/another-one) · [Turn at 1:05](https://www.youtube.com/watch?v=DD9jLCIfOxo&t=65s) |
| Expression in motion | In *One* at 0:27 the dark mouth is strongest at the corners. At 3:37 the lower tooth rises in the centre and the eye carries a small glint. These are two expressions observed in the [previous local episode review](../005-one-study/smile-revision.md). [First expression](https://www.youtube.com/watch?v=yajPLKqszFA&t=27s) · [Landing](https://www.youtube.com/watch?v=yajPLKqszFA&t=217s) |

The following measurements compare pixels in the credited still with both matched, independently imported near-front renderings. Areas are percentages of cube width squared. The pale shapes are four-connected regions with every colour channel above 145 and a channel range below 55. The dark area sums the main mouth pockets with all channels below 72. The final row counts thresholded dark pixels in a column through the smile centre. The source body is 68 pixels wide and each rendered body is 256 pixels wide. A one-pixel edge difference matters at the source resolution.

| Near-front measurement | Credited still | Smile 02 | Face 03 |
| --- | ---: | ---: | ---: |
| Visible pale lower tooth | 0.78% | 0.75% | 0.78% |
| Visible pale upper tooth | 0.52% | 0.48% | 0.53% |
| Dark mouth | 0.58% | 1.09% | 0.79% |
| Dark pixels at the centre | 0 | 1 | 0 |

## Lantern gameplay review

The three loose Ones start on the actual lantern apron. The gameplay importer derives the body and the remaining features from the same Face 03 GLB. A Blender re-import reproduced every triangle position and corner normal across all eight material slots and all 6,732 triangles. Each loose One retains the full grounded 163 cm silhouette, including its own numeral. When a group joins, its features contract toward the soles as its persistent 80 cm body settles, then the cells lift and stack. A split reverses that sequence. Two and Three use prototype colours, seams and group numerals. The signal post moved 18 cm outward to clear One’s hand when she reaches the single-dot station.

The Mac capture checks three full-size loose Ones in frame 03, one in frame 04, none while Three is together, and one again after the split and at the stations. It checks grounded placement, whole-body presence and that the generic numeral is hidden on the loose figures. The standalone C++ geometry test sampled all eight combinations of first partner, split side and station order, with 1,001 samples per transition. It checked the character bounds against the other units, stations and lever assembly. The first engine frames still need a visual check of the eyes and smile at playing distance, the disappearing facial details during the fold, and the depth of the contact shadows. The sheets above are studio renders.

## Asset and reproduction

[Face 03](../../../unreal/LoreCoast/SourceArt/Characters/SM_CoastOne_Face03.glb) is one texture-free, 6,732-triangle static mesh with eight material slots. Comparing the exported vertex positions and normals confirms exact agreement with [Smile 02](../../../unreal/LoreCoast/SourceArt/Characters/SM_CoastOne_Smile02.glb) for the body, all four limbs and the numberling. Both have an 80 cm cube and a grounded overall height of 163 cm. The [first study](../005-one-study/README.md) and Smile 02 remain available. The hall review slot selects Face 03. The playable lantern also uses this face for each loose One.

| Asset | SHA-256 |
| --- | --- |
| Smile 02 | `8d440631dc09c5e524c7c0e0f9e457acad892514784362c9117fe3854e2374b9` |
| Face 03 | `4821528616921addc5004200c50d056f0ab95f22c6ce677c5d990eaa81c63f22` |
| NCETM source deck | `9027d1440435a5b4244b60e83d63742919fd3919c7a9088c6f5e7ecf84d890db` |

Each sheet pairs Blender 5.2.1 Cycles renders made by importing each GLB into an empty scene. The close-ups use an orthographic camera at eye level at 0°, 32° and 90°. The full-body views retain the original study rig. Both assets have the same lighting, camera and colour transform within each view. No expression rig, Unreal capture or physical iPad assessment is part of these images.

From the repository root, these commands reproduce the candidate and all twelve individual stills.

```sh
character_dir=unreal/LoreCoast/SourceArt/Characters
blender -b --factory-startup --python-exit-code 2 -P "$character_dir/build_one.py" -- --face-revision
for model in SM_CoastOne_Smile02 SM_CoastOne_Face03
do
  blender -b --factory-startup --python-exit-code 2 -P "$character_dir/build_one.py" -- \
    --review-glb "$character_dir/$model.glb" --render-dir "/tmp/coast-one-review/$model"
done
```
