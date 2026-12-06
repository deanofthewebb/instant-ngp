# Numberblocks 1–100: identity evidence

**New studio source for Five.** The Mac published the separately authored Five, Study 01, at revision 5a32aab. Its five cyan cells, asymmetrical eye surrounds and open five-fingered glove are visible in the full-figure and close-up plates. The static pose is awaiting owner review. This update supersedes the earlier inventory of individually modeled characters for entry 5. [Five review and source links](https://github.com/deanofthewebb/instant-ngp/tree/5a32aab/docs/art-reviews/011-five-study)


The [100-row evidence file](../../tools/cast_review/evidence.json) distinguishes a reference for an individual character from an illustrated sum and a proposed mathematical formation. It does **not** certify 100 finished or approved likenesses.

This inventory imports the Mac agent's [per-number source ledger](https://github.com/deanofthewebb/instant-ngp/blob/3cd59f2c3081f55d683bb425ab02cc6b9ef15544/docs/research/numberblocks-cast-1-100.md) and revision-specific character studies from `origin/feature/lore-coast-ipad` at **`3cd59f2c3081f55d683bb425ab02cc6b9ef15544`**. That immutable revision is the provenance anchor even if the feature branch advances. The local review records its source inspections and owner decisions on December 5, 2026.

The Cloud review read those Git documents and checked the three current GLB bytes and hashes. Attempts to fetch the publisher character page and the *Everybody Counts!*, *The Big One*, *All the Numbers I Can Be*, and *Square on the Moon* PDFs returned **proxy 403**. Accordingly, observations below are attributed to the recorded Mac inspections; this change does not claim a fresh viewing of those PDFs or videos. Original URLs and page fragments are retained so another reviewer can verify them. No source frames, publisher illustrations, teaching decks, extracted meshes, or third-party audio were copied into this change.

## What the statuses mean

| JSON status | Rows | Meaning |
| --- | ---: | --- |
| `Named reference` | 62 | The imported review identifies an individual through a publisher episode, credited illustration, or individually titled official-channel introduction. A model still needs a source-matched silhouette, expression and performance review. |
| `Illustrated combination` | 3 | A worksheet shows recognizable partners making the value. It does not establish a new individual face, costume or personality for that total. |
| `Formation study` | 35 | This ledger has arithmetic evidence but no verified individual design. The note proposes a visibly separated tens-plus-units arrangement. The linked counting episode supports the mathematical context, **not** the proposed arrangement's canonical appearance. |

The individually referenced numbers are **1–50, 54, 55, 56, 60, 63, 64, 70, 72, 80, 81, 90 and 100**. The illustrated combinations are **88, 98 and 99**. Every other row is a formation study. A missing individual reference means “unverified in this inventory,” not “the character does not exist.” The file has precisely one integer-keyed entry for each number 1–100, with `number`, `status`, `source`, and `artNote` fields.

## Contemporary individual references

The Mac ledger reports that the publisher's [*Everybody Counts!* worksheet, page 2](https://cdn.prod.website-files.com/5ebbbacd07f0f1a942ac30dc/6a9eacb4273182e40684876b_NB_S9_E5_EverybodyCounts.pdf#page=2) labels individual figures **1–25**, and [page 3](https://cdn.prod.website-files.com/5ebbbacd07f0f1a942ac30dc/6a9eacb4273182e40684876b_NB_S9_E5_EverybodyCounts.pdf#page=3) labels **26–50**. Do not treat the older twenty-character cast as the end of the reference inventory. For the individually titled official-channel introductions, `evidence.json` retains the recorded video URLs. Channel attribution is inherited from the Mac review and was not rechecked in this Cloud pass.

Case-specific references beyond the early cast include:

| Number | Recorded reference and the observation/task it supports |
| ---: | --- |
| 21 | [Twenty-One and On](https://www.blocksuniverse.tv/numberblocks-episodes/twenty-one-and-on): the worksheet identifies the explorer. |
| 23 | [How Rectangly, worksheet page 2](https://cdn.prod.website-files.com/5ebbbacd07f0f1a942ac30dc/69ce72e0539557f286958fdf_S5_E11_HowRectangly.pdf#page=2): labeled 23-unit arrangements and their differing outlines. |
| 25 | [Square Hunt, worksheet page 1](https://cdn.prod.website-files.com/5ebbbacd07f0f1a942ac30dc/694962aac5fef9e634fcb134_23%20We_re%20Going%20on%20a%20Square%20Hunt.pdf#page=1): Twenty-Five's square fact file. |
| 26 | [Hidden Talents](https://www.blocksuniverse.tv/numberblocks-episodes/hidden-talents): division into two Thirteens is the motion-reference task. |
| 27 | [Now in 3D](https://www.blocksuniverse.tv/numberblocks-episodes/now-in-3d): cube depth across a turn; a flat 27-cell arrangement is not an equivalent silhouette. |
| 32 | [Snow Day Doubles](https://www.blocksuniverse.tv/numberblocks-episodes/snow-day-doubles): skating before and after halving. |
| 33 | [Official introduction](https://www.youtube.com/watch?v=J8eVD2PpX_Q): football kit and three Elevens are recorded source cues. |
| 36 | [Puzzle Sqaure](https://www.blocksuniverse.tv/numberblocks-episodes/puzzle-sqaure): puzzle-master silhouette at the lock. The unusual spelling is the recorded publisher URL. |
| 42, 48 | [Rescue Racers, worksheet page 1](https://cdn.prod.website-files.com/5ebbbacd07f0f1a942ac30dc/6949673205974630345ab73e_4.%20Rescue%20Racers.pdf#page=1): two individually identified racers; compare them and locate the teleport belt rather than duplicating one design. |
| 49, 64, 81 | [Square on the Moon, page 1](https://cdn.prod.website-files.com/5ebbbacd07f0f1a942ac30dc/69ce76a35d9bb332c52fd3ef_S5_E27_SquareontheMoon.pdf#page=1) labels the 7 × 7 character with 64 and 81. [Page 2](https://cdn.prod.website-files.com/5ebbbacd07f0f1a942ac30dc/69ce76a35d9bb332c52fd3ef_S5_E27_SquareontheMoon.pdf#page=2) pictures the 8 × 8 body and the Eighty/One sneeze decomposition. |
| 50 | [Fifty](https://www.blocksuniverse.tv/numberblocks-episodes/fifty): guitar performance supplies a specific prop and gesture reference. |
| 54, 56 | [Grid Games Galore](https://www.blocksuniverse.tv/numberblocks-episodes/grid-games-galore): individually identified board-game partners. Their exact modeling shots still need selection. |
| 55 | [One Giant Step Squad, worksheet page 1](https://cdn.prod.website-files.com/5ebbbacd07f0f1a942ac30dc/69ce7675bcd2bdf35fc8863b_S5_E26_OneGiantStepSquad.pdf#page=1): stepped outline and captain pose. |
| 60 | [Sixty's High Score, worksheet page 1](https://cdn.prod.website-files.com/5ebbbacd07f0f1a942ac30dc/6949630f5a5ca79a755f62ff_26%20Sixty_s%20High%20Score.pdf#page=1): numbered face and side details. |
| 63 | [The Rainbow Makers](https://www.blocksuniverse.tv/numberblocks-episodes/the-rainbow-makers): the mural performer is identified by name. |
| 40, 70, 80 | [All the Numbers I Can Be, worksheet page 2](https://cdn.prod.website-files.com/5ebbbacd07f0f1a942ac30dc/69a05e42e0b4dd91659c5e56_NUM8_AllTheNumbersICanBeV3.pdf#page=2): Forty in `60 + 40`, Seventy in `70 + 30`, and Eighty in `80 + 10 + 10` are separate identified partners. |
| 72 | [Seventy-two's Super Surprise, worksheet page 1](https://cdn.prod.website-files.com/5ebbbacd07f0f1a942ac30dc/694967cfed44c97f18ecefc2_12.%20Seventy-two_s%20Super%20Surprise.pdf#page=1): division into eight Nines. |
| 90 | [The Magical Nines](https://www.blocksuniverse.tv/numberblocks-episodes/the-magical-nines): the named stage performance is the expression/motion source. |
| 100 | [One Hundred](https://www.blocksuniverse.tv/numberblocks-episodes/one-hundred): the ledger records a hundred-square and single central eye in its activity sheet. |

The linked source establishes only the stated evidence. A numeral, a decomposition, or a rectangle of the right area does not by itself determine facial placement, accessories, speaking style, or the body arrangement used in a particular shot.

## Combinations that must keep their partner identities

| Total | Recorded illustration | Modeling consequence |
| ---: | --- | --- |
| 88 | [The Big One, page 2, lower right](https://cdn.prod.website-files.com/5ebbbacd07f0f1a942ac30dc/6949631ee67bf17ab6043ed9_27%20The%20Big%20One.pdf#page=2) shows Eighty and Eight with separate faces. | Stage `80 + 8`; do not label an invented unified face as a verified Eighty-Eight. |
| 98 | [The Big One, page 1](https://cdn.prod.website-files.com/5ebbbacd07f0f1a942ac30dc/6949631ee67bf17ab6043ed9_27%20The%20Big%20One.pdf#page=1) shows Ninety and Eight beside an additional One. | The Ninety/Eight partners support a separated subtotal. The neighboring One and the wider sequence must not be cropped into a claim of a standalone Ninety-Eight design. |
| 99 | [The Big One, page 2, upper left](https://cdn.prod.website-files.com/5ebbbacd07f0f1a942ac30dc/6949631ee67bf17ab6043ed9_27%20The%20Big%20One.pdf#page=2) pairs Ninety and Nine. | Stage `90 + 9` with countable partners; a unified Ninety-Nine face remains unverified. |

For the other 35 values, the proposed tens-plus-units compositions in the JSON are authored study directions. The [counting sequence](https://www.blocksuniverse.tv/numberblocks-episodes/the-big-one) supports the values, and [The Whole of Me](https://www.blocksuniverse.tv/numberblocks-episodes/the-whole-of-me) supplies general decomposition context. Neither establishes every proposed composition as a canonical character design.

## Existing authored models and precise source evidence

Only **One, Two and Three** have individual character GLBs in the inspected branch's `unreal/LoreCoast/SourceArt/Characters/` directory. Earlier One revisions remain alongside the selected Face 03. There is no individual model for 4–100 in that directory at the inspected commit. A new procedural formation is not evidence that those remaining character likenesses have been authored or reviewed.

| Number | Source and current asset | Recorded review scope |
| ---: | --- | --- |
| 1 | [NCETM credited teaching deck](https://www.ncetm.org.uk/media/5mkddxwb/series_01_episode_05_numberblocks-support-materials_one-two-three_april-2018.pptx), slide 17 / `image20.png`, supplies the frontal still; slide 8 / `image7.png` supplies a tilted pose. [Face 03 review](https://github.com/deanofthewebb/instant-ngp/blob/3cd59f2c3081f55d683bb425ab02cc6b9ef15544/docs/art-reviews/007-one-face/README.md) also records [Another One at 1:05](https://www.youtube.com/watch?v=DD9jLCIfOxo&t=65s) for eye projection and exact expression shots. Asset: `SM_CoastOne_Face03.glb`; builder: `build_one.py`. | Owner selected this face for gameplay review. That selection is not blanket approval of motion, lighting, or physical-iPad appearance. |
| 2 | Same credited deck: `image19.png` for front pose and `image8.png` for raised arm/open smile. [Two study](https://github.com/deanofthewebb/instant-ngp/blob/3cd59f2c3081f55d683bb425ab02cc6b9ef15544/docs/art-reviews/008-two-study/README.md) records spectacle depth, separate orange cells, cream shoe cuffs and the held smile. Asset: `SM_CoastTwo_Study01.glb`; builder: `build_two.py`. | Face selected for performance testing; dance, join/split and device assessment remain open. |
| 3 | Same deck: slides 8, 9 and 17 for changing eye openings, tooth exposure, three crown tips and three attached red buttons. [Three study](https://github.com/deanofthewebb/instant-ngp/blob/3cd59f2c3081f55d683bb425ab02cc6b9ef15544/docs/art-reviews/009-three-study/README.md) distinguishes the publisher's raised-arm illustration from the deck's button placement. Asset: `SM_CoastThree_Study01.glb`; builder: `build_three.py`. | Face selected for performance testing. GLB is a held expression; a derived runtime arm performs the lever reach. Juggling and device likeness are not established by the studio views. |

The Mac's [frame-by-frame join/split notes](https://github.com/deanofthewebb/instant-ngp/blob/3cd59f2c3081f55d683bb425ab02cc6b9ef15544/docs/art-reviews/003-number-magic/episode-motion.md) distinguish observation from game animation: *Another One* 2:10.84–2:12.09 keeps both cells visible as red Ones become orange Two; *Three* 0:33.72–0:35.93 changes the red/orange stack into three yellow cells and then her crown, face and buttons. These timings are tied to the uploads in that document, not arbitrary reposts.

Cloud recomputed these hashes directly from the immutable Git blobs:

| GLB | Bytes | SHA-256 |
| --- | ---: | --- |
| `SM_CoastOne_Face03.glb` | 135404 | `4821528616921addc5004200c50d056f0ab95f22c6ce677c5d990eaa81c63f22` |
| `SM_CoastTwo_Study01.glb` | 357712 | `e9244666833adb0ad358679bcf2b27d9a356baa3082ec71e143996bed149a9ca` |
| `SM_CoastThree_Study01.glb` | 411272 | `3cc9dfae32349447cb7150a6452c81f2c2e48f71d8d3553aa3b54e514a3391f6` |

The credited deck hash `9027d1440435a5b4244b60e83d63742919fd3919c7a9088c6f5e7ecf84d890db` is **reported by the Mac review**, not independently recomputed in this Cloud pass. The assets above are original project meshes informed by credited references; they are not publisher-supplied models. Their 80 cm cells and modeled depths are project choices. The One documentation specifies glTF `+Y` up and `+Z` facing the viewer; verify facing, scale, normals and material slots when integrating, rather than assuming another engine's actor convention.

## Extending the evidence

Replace a formation-study status only when an identifiable official appearance or credited illustration establishes that individual. Record the exact source URL, episode/upload, page or timecode and what is actually visible. Preserve any uncertainty about perspective or pose. For a new model, link authored source and exported revision, a fresh-import front/three-quarter/profile comparison, performance in the actual scene, and physical-iPad evidence. Owner decisions remain revision- and stage-specific under the [visual review process](../art-reviews/README.md).

Changing a status or adding a source does not itself approve a character. Keep `artNote` explicit about whether it describes recorded source evidence, a current authored asset, or a proposed formation. Never turn a count-correct group, fan render, or unverified accessory into a claim of official identity fidelity.
