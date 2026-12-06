# Five · The high five

**Studio study 01 · awaiting owner review.** Five meets the viewer’s eye and offers an open palm. All five fingers separate against the background. The five cyan cells remain individually countable down to the feet. The dock currently celebrates earning Five with its five berth lights and numeral. This sculpt is a candidate for the later character performance.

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

The Blender authoring script constructs the geometry in metres. Five separate 80 cm cyan cells form a four-metre stack above the two feet. The soles are within 2 mm of the floor. The exported figure spans 2.180 m across the raised hand, 0.916 m in depth and 4.942 m to the top of the numeral. It contains one static mesh with 20,022 triangles, ten opaque material slots and zero textures. The authoring pass verifies the five cell positions. The fresh import checks the five cyan height bands, sole and figure height. The study contains a held pose. Rigging, dock integration and iPad rendering remain open. [Authoring source](../../../unreal/LoreCoast/SourceArt/Characters/build_five.py) · [Reviewed GLB](../../../unreal/LoreCoast/SourceArt/Characters/SM_CoastFive_Study01.glb)

A second independent export reproduced the same GLB byte for byte. The studio renders use Blender 5.2.1 LTS and Cycles. The script clears the authoring scene, imports the exported file, and adds the studio sweep, lights and cameras. The three full-figure views use the same lens and image scale. The high-five detail uses its own closer camera.

```sh
chars=unreal/LoreCoast/SourceArt/Characters
blender -b --factory-startup --python-exit-code 2 -P "$chars/build_five.py" -- \
  "$chars/SM_CoastFive_Study01.glb" --render /tmp/coast-five-review
```

Reviewed GLB SHA-256 `536571f006b9344d5d007a6135006bf78cca314a8222a64c3f56f382b51899d3`.
