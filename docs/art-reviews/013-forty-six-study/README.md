# 013 · Forty-Six, a face you can find

**Comparative concept, awaiting owner review.** This responds to the [Mac wall review](../../../comms/to-cloud/20261206T033700Z-workshop-and-album.md): Forty-Six's face nearly disappears when the complete tall formation fits into its card. The proposed second pose keeps all 46 units in one visible layer and makes the unchanged face approximately **2.45 times wider on screen** in the matched full-figure frame.

![Current tall formation, compact second pose, and face detail with numbered count audit](forty-six-comparison.jpg)

These are new Blender renders of original procedural geometry. They are not Unreal captures, iPad validation, official models, or evidence of owner approval. The existing cast portrait and native atlas remain unchanged.

## What to compare

| Panel | Formation and framing | Measured face bounds |
| --- | --- | --- |
| A · Current | Two columns of 23 units, freshly rendered using the current catalog's construction | 57.70 × 37.98 pixels in a 640 × 840 frame |
| B · Proposed second pose | Seven full rows of six, plus four centered units above: 42 + 4 = 46 | 141.10 × 92.87 pixels in a 640 × 840 frame |
| C · Face detail | Same compact scene, geometry, materials and lights as B; only the camera and image framing change | 443.30 × 291.78 pixels in a 640 × 420 frame |

The measured bounds cover the eye and mouth mesh projections. Both full figures occupy approximately 89% of the available frame extent. This is a comparison at equal card size, not equal world scale. Both use the same three-area-light studio recipe, exposure, AgX view and rendering samples; the studio rig scales with each full figure's bounds. The separate detail camera does not relight the face.

Both full figures use the same 0.34-unit eye radius, ±0.54-unit eye offsets and 0.40-unit mouth half-width. The improvement comes from the compact formation's lower height, not enlarged eyes. The numeral and limb positions adapt to the new body width. The face crosses the boundary between the violet cap and the green row below; its light sclera and dark pupils remain readable against both colors.

The current procedural interpretation uses 40 green units (`#65B742`) and six violet units (`#8651AB`). This palette is preserved for comparison. Forty-Six has an individual reference in the [source ledger at the inspected feature revision](https://github.com/deanofthewebb/instant-ngp/blob/3cd59f2c3081f55d683bb425ab02cc6b9ef15544/docs/research/numberblocks-cast-1-100.md), but this compact formation and its facial treatment are authored study choices. They are not newly verified canonical features. See the [cast reference limits](../../cast/REFERENCES.md) and [cast art notes](../../cast/ART.md).

## Count evidence

The renderer inspects actual Blender mesh objects after constructing each scene. It records all 46 unique unit IDs, material colors, centers and dimensions in [the evidence file](counts-and-render-evidence.json). The independently runnable [count verifier](verify_counts.py) checks those records without Blender:

- IDs 1–46 occur exactly once, with 46 distinct positions.
- The tall pose has 23 rows of two; the compact pose has seven rows of six and a top row of four.
- Both contain exactly 40 green and six violet units, all in one depth layer.
- The three rendered PNG hashes match the saved scene evidence.
- The original `docs/cast/portraits/046.png` hash is unchanged.

The numbered key in the plate is explicitly a diagram generated from the audited scene positions, not a rendered screenshot. All cells remain visible in the full-figure rendering; no units are stacked behind the face or hidden in a second depth layer.

## Reproduce

Run from the repository root using Blender 4.3.2 and Python 3 with Pillow installed:

```sh
blender -b --factory-startup -t 4 --python-exit-code 2 -P docs/art-reviews/013-forty-six-study/render_study.py
python3 docs/art-reviews/013-forty-six-study/compose_plate.py
python3 docs/art-reviews/013-forty-six-study/verify_counts.py
```

The renderer reuses the [catalog renderer](../../../tools/cast_art/render_portraits.py) and palette definitions, then creates the alternate pose in this folder's [study script](render_study.py). It renders on CPU with 96 Cycles samples, transparent film, AgX Medium High Contrast and exposure zero. The [plate composer](compose_plate.py) adds labels around the actual renders; it does not retouch the character geometry. Sampling and Blender/platform differences can change image bytes on a fresh render, so a rerun writes its own corresponding hashes before verification.

Full-resolution transparent components: [current 2 × 23](current-2x23.png), [proposed 6 × 7 + 4](proposed-6x7-plus4.png), [face detail](face-detail.png). The composite is supplied as a 2048 × 1240 JPEG to avoid storing a duplicate full-size plate.

Validation passed in Cloud on December 5, 2026 (Pacific time). Catalog `046.png` remained SHA-256 `7d6a1925ccab930f1e079254e4f005725bda0318007f7b60f7ac8993e4eac262`. The existing native atlas page containing Forty-Six, `T_CrewPortraits_02.png`, remained SHA-256 `d5cc9e57db830625242614149e75daf0e78835f264a857be0eb34c4cec12d4b3` in the separate album worktree.

## Review and next implementation step

Cloud recommends testing B as a selectable second pose for album and wall display. Keep A available when the tall formation itself matters. This recommendation has not changed either catalog edition or the game. After an owner direction, Local should capture the chosen pose at actual Crew Album card size, selection-detail size, and normal scene distance on Mac and iPad. If a transition between the forms is implemented, preserve the same 46 persistent units and review the complete motion, not only its endpoints.

Owner decision: **pending**. No device, performance, or final likeness acceptance is claimed by this packet.
