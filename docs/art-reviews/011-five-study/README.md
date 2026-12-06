# Five · The high five

**Studio study 01 · owner requested a glove silhouette revision.** Five meets the viewer’s eye and offers an open palm. All five fingers separate against the background. The five cyan cells remain individually countable down to the feet. The dock greeting now uses this sculpt in the playable review path. The images below are the Blender studio renders.

![Close view of Five offering a padded blue glove, with a pale star on the palm](five-high-five.jpg)

![Five’s front, three-quarter and profile views from a fresh GLB import in Blender](five-turnaround.jpg)

## What shaped the model

| Feature | Evidence and interpretation |
| --- | --- |
| Stance and invitation | The publisher identifies Five as the band leader and depicts her facing outward, smiling, with one arm down and her gloved hand fanned open. The space between the thumb and the face keeps the invitation legible. This pose supplies the reference for the study. [Blocks Universe character guide](https://www.blocksuniverse.tv/numberblocks/how-it-works) · [Five’s introductory episode](https://www.blocksuniverse.tv/numberblocks-episodes/five) |
| Face and materials | Slide 9 of the NCETM teaching deck for *Five* shows a dark blue star around her right eye, a round surround around her left, a coral open smile at the seam between the top two blocks and a small highlight on each pupil. The sculpt preserves that asymmetry. Each rim has depth around the white of the eye. The five cells use a satin cyan finish picked against the publisher’s illustration. [NCETM’s illustrated Five deck](https://www.ncetm.org.uk/media/nhxhgzwv/series_01_episode_07_numberblocks-support-materials_five_august_2018.pptx) |
| Glove | The credited teaching image and broadcaster’s episode description place the glove on her left hand, on the viewer’s right in the frontal view. The hand has a short inward thumb, four fingers fanning outward and a pale five-pointed star on the blue palm. The modeled fingers join a single padded surface with open spaces between their tips. [NCETM teaching deck](https://www.ncetm.org.uk/media/nhxhgzwv/series_01_episode_07_numberblocks-support-materials_five_august_2018.pptx) · [TVO Kids episode transcript](https://www.tvokids.com/transcript/125244/preschool/numberblocks/videos/five) |

The frontal pose reads most clearly. The three-quarter view brings out the padded heel of the hand and the rolled edges around the fingers. In profile the fingertips overlap and the flat numberling turns edge-on. Stage the eventual high five largely facing the player, with the palm turned out before contact. The studio smile holds one expression. A performance review still needs the anticipatory glance, the change in finger pressure on contact and a welcoming release. Those tests also need to show the star against the ferry’s blue water at actual play distance.

## Export and checks

The Blender authoring script constructs the geometry in metres. Five separate 80 cm cyan cells form a four-metre stack above the two feet. The soles are within 2 mm of the floor. The exported figure spans 2.180 m across the raised hand, 0.916 m in depth and 4.942 m to the top of the numeral. It contains one static mesh with 20,022 triangles, ten opaque material slots and zero textures. The authoring pass verifies the five cell positions. The fresh import checks the five cyan height bands, sole and figure height. The study contains a held pose. Finger articulation, contact performance and iPad rendering remain open. [Authoring source](../../../unreal/LoreCoast/SourceArt/Characters/build_five.py) · [Reviewed GLB](../../../unreal/LoreCoast/SourceArt/Characters/SM_CoastFive_Study01.glb)

The dock preserves its five passenger IDs. After the last berth is filled and the player chooses **Welcome Five**, each cyan cell rises to its own tier and the five move together. The character stands on the central brass berth marker with one sculpted numberling above the head. The geometry check reconstructs the original 20,022 triangles with their source normals and materials from five instances of the base cell, the stationary features and the raised glove. The recorded dock image shows the original held pose.

The revised runtime gives the wrist 0.16 seconds of anticipation, presents the palm star from 0.42 to 0.61 seconds and settles at 1.22 seconds. The gesture invites a high five. It plays once after **Welcome Five** stacks the cells. The isolated Mac review frames are `08-welcome-five` for the offered hand and `09-reopened-five` for the original pose after reopening the saved dock. A new live capture is needed to judge the motion and fingertip separation at device size.

![Five on the dock in the standalone Mac game](five-on-the-dock.jpg)

In the Mac game at 03:27 UTC, the original five cells rose into the same five tiers. The open fingers hold their silhouette against the harbor, but the pale star loses contrast inside the dark glove. The dark feet and gray berth discs also merge. The next matched capture tests a hooded dock lamp, brass discs and a moving wrist against this frame.

![Five turns the palm toward the player](dock-open-palm.jpg)

The next Mac run at 03:38 UTC caught the hand at the offered pose. The cuff stayed fixed while the glove turned more than nine degrees and returned to its authored rest pose on reload. The warm work light separates the palm star and fingertips. Five's feet also separate from the five brass berth discs. The fingers move together. Contact with the player and independent finger pressure remain future performance work. [Five at the workshop](../012-five-at-the-quay/README.md)

A second independent export reproduced the same GLB byte for byte. The studio renders use Blender 5.2.1 LTS and Cycles. The script clears the authoring scene, imports the exported file, and adds the studio sweep, lights and cameras. The three full-figure views use the same lens and image scale. The high-five detail uses its own closer camera.

```sh
chars=unreal/LoreCoast/SourceArt/Characters
blender -b --factory-startup --python-exit-code 2 -P "$chars/build_five.py" -- \
  "$chars/SM_CoastFive_Study01.glb" --render /tmp/coast-five-review
```

Reviewed GLB SHA-256 `536571f006b9344d5d007a6135006bf78cca314a8222a64c3f56f382b51899d3`.

## Glove silhouette study 02

![The original and revised glove in the same studio camera](five-glove-comparison.jpg)

The owner requested a silhouette pass before the next dock animation. The revised glove has a shorter opposed thumb, rounded finger pads, deeper webs and a softer heel. A second pass brought the thumb away from the cheek in the oblique camera. All five digits and the pale palm star remain visible. The fingers still share one padded surface, so the moving gesture will need a separate review at gameplay distance. [Larger study](five-rounded-palm.jpg)

The studio imported the exported GLB and verified five 80 cm body cells and ten materials. The complete sculpt contains 19,862 triangles. Pass `--rounded-glove` to the authoring script to reproduce the candidate. The owner selected this hand for a moving dock test. [Watch the matched cuff gestures in the game camera](../012-five-at-the-quay/five-glove-waves-compared.mp4). [Glove study model](../../../unreal/LoreCoast/SourceArt/Characters/SM_CoastFive_Glove02.glb)
