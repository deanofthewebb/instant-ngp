# One · smile revision and profile check

**Owner requested a facial revision.** The revised Blender asset has a shorter upper tooth edge and a fuller lower tooth. The original [three-angle sheet](one-study.jpg) and [initial mesh](../../../unreal/LoreCoast/SourceArt/Characters/SM_CoastOne.glb) preserve the first submission. The close-ups below were rendered from the two independently re-imported GLB files with the same camera, lights and color transform.

![Full revised character and matched before and after Blender renders of the smile](one-smile-revision.jpg)

## Episode evidence

On December 5, 2026, local execution opened the videos embedded by Blocks Universe and inspected paused frames on the verified Numberblocks channel. Times are offsets from the start of the specific video linked in each row.

| Episode and frame | What can be seen |
| --- | --- |
| *One*, 0:27 | The pupil looks right. The lips sit to the viewer's left of the eye centre. A short pale upper shape and a fuller lower shape slope across the smile. The dark opening is widest toward the corners. [Frame](https://www.youtube.com/watch?v=yajPLKqszFA&t=27s) · [Publisher episode page](https://www.blocksuniverse.tv/numberblocks-episodes/one) |
| *One*, 3:37 | One lands in a tilted pose with a smile. The lower white shape has a convex upper contour. The round pupil has one small white glint. The arm and foot nearest the camera curve toward it. [Frame](https://www.youtube.com/watch?v=yajPLKqszFA&t=217s) |
| *Another One!*, 1:05.10–1:05.18 | As One turns in front of the mirror the camera sees almost exactly one side of the nearer character. Frame-step around 1:05.14. A thin white strip of the eye and a smaller lip profile extend beyond the front edge. The arm grows from the lower half of the side, near its depth midpoint. The second arm and leg partly overlap. [Turn](https://www.youtube.com/watch?v=DD9jLCIfOxo&t=65s) · [Publisher episode page](https://www.blocksuniverse.tv/numberblocks-episodes/another-one) |
| *Another One!*, 1:09 and 1:32 | At the mirror, One's smile is tilted and fairly narrow with dark corners. In the later shot the Two Ones have different mouth openings. The upper tooth edge can stay fairly shallow while the rounder lower white area changes exposure. [Mirror smile](https://www.youtube.com/watch?v=DD9jLCIfOxo&t=69s) · [Paired smiles](https://www.youtube.com/watch?v=DD9jLCIfOxo&t=92s) |

The character leans and rotates during the near-profile shot. Using the cube edges in the frame to estimate its front plane, the eye projects roughly a tenth to a sixth of the visible side width. The candidate's 10.6 cm of relief on an 80 cm body falls within this visual estimate. The lip projects about half as far as the eye in the model. The moving frame supports that ordering but gives no reliable millimetre measurement. The changing arm pose supports side mounting. A definite canonical socket, focal length and camera angle could not be recovered.

## Shape change

The neutral near-front cutout on slide 17 remains the geometric reference. Its pale lower tooth occupies more area relative to its cube than in the first asset. The original narrow lower strip followed the bottom lip, leaving a broad continuous band of darkness through the centre. The new lower surface rises into that opening and disappears into the lip at the ends. The upper shelf stops sooner, exposing dark corners at both sides. [Alphablocks-credited still in the NCETM teaching deck](https://www.ncetm.org.uk/media/5mkddxwb/series_01_episode_05_numberblocks-support-materials_one-two-three_april-2018.pptx)

| Near-front measurement | Credited still | First asset | Revised asset |
| --- | ---: | ---: | ---: |
| Upper tooth width as a share of cube width | 22% | 28% | 23% |
| Visible lower tooth area as a share of cube width squared | 0.78% | 0.31% | 0.75% |
| Dark opening area as a share of cube width squared | 0.58% | 1.42% | 1.09% |

The body spans approximately 68 pixels in the credited still and 256 pixels in the studio front view. Within the mouth, pale pixels have each colour channel above 145 and less than 55 levels between their brightest and darkest channels. Dark pixels have all three channels below 72. The table uses the connected upper and lower pale shapes and the main dark regions. Compression, lighting and the small source image limit these estimates. The revised character still shows a larger dark opening through the centre than the teaching still.

To reproduce the revised GLB and three studio views, use the same command as the [initial study](README.md#model-and-reproduction), adding `--smile-revision` after Blender's `--`. The [second GLB](../../../unreal/LoreCoast/SourceArt/Characters/SM_CoastOne_Smile02.glb) has the same grounded pivot, 80 cm cell, material slots and forward direction. Neither study has an expression rig. A close-up in this lighting cannot establish how the finer separation of the teeth will read in motion or at normal iPad distance.

On December 5, 2026, Dean asked to keep the proportions and refine the smile and eye profile. See the [third candidate and matched comparison](../007-one-face/README.md).
