# Cast portrait art, 1–100

This set contains 100 independently rendered transparent portraits for the cast review. The images are **authored art studies**. They do not establish 100 approved series likenesses or 100 finished game models. The evidence classification in [REFERENCES.md](REFERENCES.md) and `tools/cast_review/evidence.json` stays separate from the appearance of a portrait.

## What the images represent

| Range / entries | Render source | Art status |
| --- | --- | --- |
| 1 | Fresh import of `SM_CoastOne_Face03.glb` | Existing authored face selected by the owner for gameplay review. This is new studio lighting/framing of that mesh. Motion and physical-device approval remain open. |
| 2–3 | Fresh imports of `SM_CoastTwo_Study01.glb` and `SM_CoastThree_Study01.glb` | Existing authored studio faces selected for performance testing. This set does not change or extend those approvals. |
| 5 | Fresh import of `SM_CoastFive_Study01.glb` from the later Mac revision | Authored Study 01 candidate; owner likeness, motion and device review remain pending. |
| 4–100 with an individual source reference, except 5 | Procedural beveled-unit models built specifically for this portrait set | Count-correct approximation studies. Source existence does not verify the exact colors, face, accessories, body arrangement or expression chosen here. |
| 88, 98, 99 | Two distinct procedural figures in each portrait: 80+8, 90+8, 90+9 | Composition studies retaining separate partner bodies, faces and numerals. The partner likenesses are approximations. |
| The 35 entries marked Formation study | Two visibly separate decades-plus-ones partners, each with its own face and numeral | Proposed arithmetic pairings of individually referenced characters. The exact pairing/pose is not claimed as a publisher illustration or a new solo identity. |

The pinned source revision is `3cd59f2c3081f55d683bb425ab02cc6b9ef15544` from `origin/feature/lore-coast-ipad`. It contains the publisher-source ledger, source-model scripts and the first three reused GLBs. Primary portrait 005 additionally uses `SM_CoastFive_Study01.glb` from Mac revision `5a32aab2b50e450d067b7ce37c486d222b4141d4`, verified SHA-256 `536571f006b9344d5d007a6135006bf78cca314a8222a64c3f56f382b51899d3`. This newer Five is an authored candidate pending owner review. The current cloud attempt to download the publisher's *Everybody Counts!* worksheet returned HTTP 403. No new direct inspection of its images is claimed. Reference classifications are imported from the documented local research, not inferred from these generated pictures.

The renderer reads the four authored GLBs directly from their pinned Git revisions into a temporary directory, imports the written files in Blender, and leaves the source meshes unchanged. It does not reconstruct those faces with generic primitives or replace them with generated pictures. When One, Two or Three appear as the small partner of a larger formation, the same authored mesh is imported and uniformly scaled from its 80 cm cells to the study’s 1 m cells. In this edition, composite Five partners intentionally retain the prior procedural Five construction; only primary 005 uses the newly received authored model. This scope is recorded so those two treatments cannot be mistaken for the same model revision.

## Visual construction

All new portraits use individually separated, softly beveled unit cubes, molded-looking color, shaped eyes and mouths, simple limbs, a floating numeral, and a three-light studio setup. A slightly oblique camera exposes block depth while keeping the face readable. The transparent background allows the review page to place the actual artwork on its own card surface.

Each new body contains exactly its declared number of unit cells. The layout JSON assigns a stable integer ID to every cell. Square numbers use square grids. Twenty-Seven uses a real 3×3×3 cube, with rear units recorded in metadata even where the camera cannot see them. Fifteen, Forty-Five and Fifty-Five use count-correct staircases. Other entries use near-square factor rectangles or a partial final row. These are review arrangements, not claims that every series character uses that particular formation.

The lower-number palette supplies coherent red, orange, yellow, green, blue, violet, rainbow, pink and gray families. Larger formations use family colors and a contrasting remainder. A small number of authored cues distinguish study silhouettes: square eye frames, dice-like pips, extra arms, an explorer hat, a performance guitar, or a stage hat. These are interpretive study decisions where exact reference modeling has not happened. They must not be used as proof of canonical costume or personality.

One Hundred is a 100-cell square with a single central eye, consistent with the structural cue in the reference ledger. Its exact color/material and facial proportions remain study choices. The three publisher-composition portraits preserve separate partners. The other 35 totals without a verified individual identity also use separate decades-plus-ones partners; those are clearly labeled proposed formations rather than publisher-verified illustrations.

## Deliverables and reproducibility

- `portraits/001.png` through `portraits/100.png`: 448×448 RGBA, one portrait per number, with genuine transparent pixels.
- [`tools/cast_art/designs.py`](../../tools/cast_art/designs.py): deterministic unit layouts, palette, source categories and composition partners.
- [`tools/cast_art/designs.json`](../../tools/cast_art/designs.json): 100 machine-readable construction records, including unit IDs, coordinates and colors.
- [`tools/cast_art/render_portraits.py`](../../tools/cast_art/render_portraits.py): the Blender renderer and fresh-import path for the four authored models, with separate source revisions for Five and the earlier trio.
- `portrait-manifest.json`: final image dimensions, alpha checks, per-file SHA-256, source revision and construction metadata. Range render reports retain timing and sample settings for completed batches.

Run from the repository root with Blender 4.3 or later and the pinned Git object available:

```sh
python3 tools/cast_art/designs.py
blender -b --factory-startup -t 4 --python-exit-code 2 \
  -P tools/cast_art/render_portraits.py -- \
  --range 1-100 --size 448 --samples 64
```

The renderer uses Cycles CPU, 64 samples, AgX Medium High Contrast, opaque materials and transparent film. Denoising is disabled because the installed Blender build has no OpenImageDenoise support. Small sample noise can remain in highlights; this is visible in the delivered images and is not hidden by post-processing. Increasing samples is supported. Use `--range 27-27` for a single revision and `--skip-existing` to resume an interrupted batch. The existing bundled Open Sans font supplies provisional numerals for the new studies; the four imported primary studio GLBs retain their authored numeral geometry.

## Motion contract

Portraits are static rendered views, not rig captures. The accompanying review motion study uses persistent vector cells and the layout/color data to account for every unit during a split or join. It must be labeled as a count-preserving motion study. No still-image warp establishes character performance, actual Blender rigging, Unreal animation, or physical-device behavior. Twenty-Seven's rear cells require an explicit depth treatment in a flat diagram. Compositions must retain their separately identified partners.

## Review gates

Check each number independently against its reference classification and source. A named primary-source entry still requires exact shot/timecode selection and likeness review. A formation study must keep its provisional label. Review count, face readability, material/exposure, composition and numeral at normal card size and enlarged size before accepting a portrait for the catalogue. Source-model approval, portrait approval, motion approval, engine integration and iPad approval are different decisions.

Visual checks covered authored One/Three, procedural Four/Five/Seven/Eight, square and staircase figures, Twenty-Seven’s cube, several partner compositions, and One Hundred. A detached staircase arm and a guitar-neck gap were corrected before final delivery. The new authored primary Five is reviewed separately. Full-set validation checks all 100 files for distinct content, 448×448 RGBA dimensions, transparent margins and matching unit totals; it is not a substitute for owner likeness review. Run `python3 tools/cast_art/validate_portraits.py` to regenerate the final manifest.
