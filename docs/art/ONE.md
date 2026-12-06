# One — first character art brief

Owner: cloud art direction. Implementation and reference capture: local Mac agent. Status: **reference-gated draft; character art is not approved**. Prepared December 5, 2026 (America/Los_Angeles).

## Purpose

Start the character fidelity pass with **One from Numberblocks**. A single block, one eye, simple limbs, and a numeral make this a useful test of silhouette, face construction, materials, and distance readability before rebuilding the larger cast. Keep One distinct from any numeral-shaped Number Lore character.

The intended rendering treatment is physically plausible colored plastic, soft highlights, grounded contact shadows, and consistent exposure on the recognizable stylized form. Final recognition must be checked against official images on the target iPad. This brief does not establish that the current model is faithful to the series.

## Evidence and source status

| ID | Source / evidence | What was actually verified |
| --- | --- | --- |
| REF-01 | Attempted LearningBlocks URL: `https://www.learningblocks.tv/numberblocks` | The cloud request failed with `curl: (56) CONNECT tunnel failed, response 403`; HTTP result `000`. No page, image, canonical URL, model sheet, or episode content was retrieved. This URL is an attempted research destination, **not a successfully inspected source citation**. |
| REF-02 | [`lore_coast/scripts/actors.gd`](../../lore_coast/scripts/actors.gd), `create_character()` and `animate_character()` | The current implementation contains a red single block, one modeled eye, two arms, two legs, a mouth, and a floating extruded `1`. Its dimensions and motion can be inspected in code. This is evidence about our implementation only. |
| REF-03 | [`comms/to-cloud/20261206T010139Z-local-release-and-art-review.md`](../../comms/to-cloud/20261206T010139Z-local-release-and-art-review.md), received through `origin/master` | Local requested source references, recognizable features, material/lighting targets, and intended motion. Local reports character art remains unapproved until reviewed against references on the target iPad. |

**No official One image or episode was successfully inspected during this research pass.** The red cube / one eye / limbs / floating numeral description below is the proposed recognition target to verify, not a claim that this pass established canonical details. Exact proportions, hue, numeral design, facial topology, profile, personality, and motion remain unverified. No fan wiki, search thumbnail, merchandise render, or generated image has been used as a substitute.

### Required primary-reference pack

On a machine with access, begin at the LearningBlocks site and follow its actual Numberblocks navigation and official viewing links. Record the final URLs reached; do not invent deep links or assume a channel is official because of its name. Capture the following reference entries before visual sign-off:

| Required ID | Primary reference needed | Record with the reference |
| --- | --- | --- |
| OFF-ONE-FRONT | Official character artwork or a clear, near-front episode frame of One, neutral or simple smile | Page/video title, publisher, exact URL, timestamp if video, capture date, image dimensions, and whether perspective distorts the silhouette. |
| OFF-ONE-THREEQUARTER | Official frame with front and side visible, eye/mouth readable | Same fields; mark body corners, front plane, visible side depth, eye attachment, and arm attachment. |
| OFF-ONE-PROFILE | Official frame approaching a true side view | Same fields; mark eye projection, mouth projection, limb depth, numeral orientation and body depth. |
| OFF-ONE-MOTION | Official short sequence showing idle, blink, walk and a positive reaction | Actual start/end timestamps for each observed action. Transcribe only the short action description required for animation; do not infer personality from an unrelated frame. |

Store reference metadata in this document or a small adjacent manifest. If source image redistribution is not appropriate, keep the captures outside the repository and record the local review location plus source URL/timestamp. Do not commit full episodes or raw browser/session history. An unavailable profile is an explicit remaining uncertainty, not permission to call a guessed profile canonical.

## Recognition target and silhouette

Verify these proposed identifiers against OFF-ONE-FRONT first: one bright red block; a single large eye; a friendly lower face; short arms and legs; a clearly separate floating numeral `1`. Preserve the count of one in the body and eye. Keep accessories out of the initial model so they cannot obscure recognition.

Use **W = body width** as the working art unit. The following values are modeling starting points, not measured series ratios. Replace them with annotated reference measurements where the source supports a different result.

| Element | Proposed blockout target | Reference check |
| --- | --- | --- |
| Body | W × W × W; visually one cube. Keep broad planar faces. | Front should read as a square after accounting for perspective; three-quarter/profile establish actual depth. |
| Edge treatment | Small bevel, initially 0.02–0.035W; 2–3 segments if needed to resolve a smooth highlight. | Corners must remain recognizably block-like at gameplay size. Compare against OFF-ONE-THREEQUARTER. |
| Body elevation | Bottom of cube about 0.20–0.24W above ground, supported by the feet. | Match reference leg/body relationship; feet must make visible ground contact. |
| Eye | Centered horizontally; start near 0.62W above the cube's bottom. White visible width about 0.50–0.58W. | Measure eye outline, aspect ratio, pupil/iris presence and color from OFF-ONE-FRONT. Do not add iris anatomy absent from the reference. |
| Mouth | Centered below the eye; start around 0.27–0.32W above the cube's bottom and 0.30–0.38W wide. | Verify mouth width, smile shape, inner colors, teeth/tongue visibility and neutral resting shape. |
| Arms | Short limbs attached at the sides; relaxed hands below the eye line. | Capture attachment position, limb thickness, hand shape and actual colors from front/three-quarter references. |
| Legs / feet | Two short legs; initial centers at x = ±0.26W. Compact feet with clear planted contact. | Verify spacing, toe direction and proportions in motion; do not retain oversized shoe-like feet by default. |
| Numeral | Separate `1`, initially 0.20–0.27W high with 0.10–0.14W air gap above body. | Trace the official numeral silhouette, color, stroke and placement from a primary reference. Open Sans is a temporary font, not a verified match. |

At approximately 100 screen pixels tall, the body, one eye, and numeral should still be distinct. At normal gameplay distance the eye must not become two highlight dots that read as two eyes. Check the silhouette against both light pavement and a darker planted area. This is a proposed project acceptance threshold; it has not yet been measured on the target iPad.

### Current-model gaps to resolve

REF-02 currently builds One's main block at **1.0 × 1.225 × 0.55** scene units. That is a tall, shallow rectangular block; it does not implement the proposed cube target. The thin lower-edge strip is decorative and has not been verified against the series. The eye is a flattened sphere and the mouth is layered primitive geometry. Their side silhouettes need explicit review. The current font, material colors and rigid limb pivots are placeholders.

Fix body depth and facial attachment before adding texture detail. Treat the measured official references as the authority if they differ from the proposed cube blockout.

## Face in three dimensions

The front view alone is insufficient. Build the eye and mouth so they retain the source's expression while attached to a believable front surface.

- **Front:** one clear white eye shape with the reference's actual border and pupil treatment. Pupil direction should communicate attention without exposing gaps or intersecting the eyelid. Match the mouth shape before adding a glossy finish.
- **Three-quarter:** the eye should remain attached to the face with a shallow, clean transition. Begin with eye projection around 0.06–0.10W beyond the front plane; adjust to OFF-ONE-THREEQUARTER. Avoid a large eyeball floating in front of a slab.
- **Profile:** inspect a true 90° turn. Verify how far the eye, pupil, mouth and lip extend. No disconnected discs, intersecting planes, visible backs of facial decals, or facial geometry penetrating the side face. A correct profile may naturally hide part of the eye; do not force a full frontal eye into every view without source evidence.
- **Back:** retain a single coherent block; verify whether the numeral rotates with One or remains camera-facing in the source. Do not assume billboard behavior. No unexplained rear facial details.

A small rig should expose eye aim, blink/lid control, mouth expression, arm/leg poses and body tilt. Prefer deformation or carefully shaped shallow face meshes over a pile of protruding spheres when the reference calls for flatter features. Test shading across the transition at grazing angles.

## Materials and lighting

These are game art targets, not claims about the source renderer.

| Surface | Initial material direction | Pass condition |
| --- | --- | --- |
| Red body | Nonmetallic opaque plastic; metallic 0; roughness initially 0.32–0.45; reference-matched base color under neutral light. | Broad red areas retain color. Highlights reveal the small bevel without washing the body to pink or white. |
| Eye white | Soft off-white with controlled gloss; roughness initially 0.22–0.35. | Eye remains separate from the body; specular highlight does not cover most of the pupil. |
| Pupil / mouth | Reference-matched dark colors, initially roughness 0.35–0.55. | Readable at gameplay distance with no glossy black holes or flicker. |
| Limbs / numeral | Match primary-reference color relationships; use the same lighting response unless a reference supports a material difference. | No unsupported metallic numeral or shiny gloves. |

Use lighting and geometry to provide physical presence: broad key highlights, a softer fill, contact shadow under each foot, and enough indirect light to read the side plane. Keep exposure fixed during comparisons. A white reference card and neutral gray patch in the review scene help distinguish a material problem from overexposure. Turn off bloom and depth of field for the reference review; capture the final gameplay treatment separately.

### Three required lighting situations

1. **Neutral review light:** soft neutral key, moderate fill, neutral background. Capture front, three-quarter and profile at the same framing and exposure. This is the material/color baseline.
2. **Coast daylight:** actual gameplay sky/sun, light pavement and nearby pastel building. Capture the same three angles. Check the local report's overexposure concern: the cube, pavement and eye must remain separable.
3. **Open shade / warm coast:** a shaded gameplay location plus the intended warm key/rim contribution. Capture the same three angles. Red must remain recognizable; face and limbs must not disappear into a uniform dark silhouette.

Record renderer, quality preset, exposure, light settings, build SHA, device model and iPadOS with the captures. A desktop render can identify defects; it does not establish target-device approval.

## Motion and expression direction

Until OFF-ONE-MOTION is reviewed, use restrained exploratory motion as **new game direction**, not a claim about One's canonical personality. Do not add a voice imitation, catchphrase, special power, fear response, or lore statement without source evidence.

- **Idle / attention:** grounded feet; small body settle; eye aim leads a gentle turn toward the player or a nearby keepsake. Keep the numeral stable and separated. Do not introduce conspicuous breathing deformation into the cube without reference support.
- **Blink:** close the visible eye cleanly with a lid/shape transition. Avoid scaling the whole eye into a protruding horizontal spike. Exact rhythm and duration should come from observed clips; initial game timing may be varied and subtle.
- **Walk / stop:** short planted steps with readable contact and modest arm counter-swing. Start/stop settles should not slide both feet. Preserve the block silhouette and maintain the numeral gap through body tilt.
- **Discovery:** briefly orient to the object, open the expression, then a small positive gesture or hop with a clear landing. Keep camera and framing calm enough to see the keepsake.
- **Dialogue:** maintain eye contact and a simple smile/neutral change. Mouth movement should be tied to actual dialogue timing if voiced later; random continuous flapping is not an acceptable placeholder.

For each motion, record which parts came from an official timestamped reference and which were authored for the game. Keep a short neutral loop available so lighting review is not confounded by pose changes.

## Local implementation and target-device acceptance shots

Use one consistent test stage and One model revision. The target iPad must be named in the local report before any physical-device pass is claimed. Capture lossless stills where possible and a short real-time video for motion; avoid post-processing that hides defects.

| Shot ID | Required capture | Match / question | Acceptance |
| --- | --- | --- | --- |
| ONE-01 | Front neutral, full body and numeral, orthographic or long-lens comparison | OFF-ONE-FRONT annotated silhouette and proportions | One body, one eye, appropriate limb count and numeral; measured ratios documented. |
| ONE-02 | 35–45° three-quarter neutral | OFF-ONE-THREEQUARTER | Body depth, bevel scale, facial attachment and limb origin match the agreed reference interpretation. |
| ONE-03 | True 90° profile neutral, both left and right | OFF-ONE-PROFILE | Eye/mouth projection is coherent; no detached/intersecting geometry; numeral treatment verified. |
| ONE-04 | Front / three-quarter / profile in actual coast daylight | Reference colors plus ONE-01/02/03 baseline | Red, eye and pavement remain distinct; no clipped broad highlights. |
| ONE-05 | Same angles in shade/warm coast | Baseline plus selected official shaded frame if available | Face and limbs remain readable, with believable side-plane lighting. |
| ONE-06 | 360° slow turntable, including back and top edge | Official turn/profile evidence where available | No holes, unexpected faces, shimmering layers, broken normals, or floating seams. Unreferenced surfaces labeled as art decisions. |
| ONE-07 | 10-second idle / blink / eye-aim loop | OFF-ONE-MOTION timestamps | Eye stays single and attached; clean blink; stable feet and numeral gap. |
| ONE-08 | Walk, turn, stop, small discovery reaction | OFF-ONE-MOTION plus declared game-authored gestures | Foot contact, no obvious sliding, no facial clipping; readable calm response. |
| ONE-09 | Normal gameplay camera on the target iPad, near and approximately 100-pixel-tall character | OFF-ONE-FRONT identifiers | One remains recognizable on light and dark backgrounds with HUD visible. |
| ONE-10 | Collection interaction / dialogue in gameplay on the target iPad | Final approved model and authored interaction | Face, keepsake and interaction text can be read together; no camera obstruction or scale surprise. |

The local agent should return a contact sheet keyed to these shot IDs, source-reference manifest, build SHA, observed defects and actual device measurements. Record **pass / fail / unverified** for each row. If a primary source or physical iPad is unavailable, retain the corresponding unverified status. Do not promote this brief or a successful import to character art approval.

## Next evidence needed

Retrieve the official reference pack and fill the OFF-ONE entries, then replace provisional measurements with source-backed ratios. Implement and review One before applying the same construction/material pipeline to the remaining characters. The immediate cloud blocker is source access; the primary-source page request was denied before content retrieval.
