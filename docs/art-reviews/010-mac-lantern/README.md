# First playable lantern on Mac

![Three reaches for the shore lever](three-reaching.jpg)

The standalone Mac game ran on Apple M4 and Unreal Engine 5.8.4 with the Metal SM6 renderer. The frame shows Three holding the shore lever. The geometry came from the authored character models. The camera, motion, materials and HUD came from the running game.

[Watch the 21-second manual playthrough with game audio](lantern-first-play.mp4). Keyboard input through the Mac game window joined the three loose cells, reached, split, selected each group and cleared the signal. The review export crops the unused border that the first Metal readback left around the full game image.

A separate capture at 1280 × 960 saved eleven frames and checked the contact, both occupied pads, One’s turn, the ferry’s cue and the original camera on return. In a second isolated run, nine frames checked a partly boarded crew across one level reopen and a welcomed Five across another. [Five after reopening the level](five-after-reopen.jpg)

## Art critique

The first frame makes the lever contact and cell seams visible. The angular eye rims and dark canopy shade flatten the faces. The distant wharf lacks depth, the water repeats in bands, and the action labels lack contrast. Compare the same camera after correcting the imported mesh settings, sky lighting, water, harbor and HUD.

The owner approved Two and Three’s studio faces for a performance test. Character performance, the waterfront and iPad presentation are open for review.

## Revised Mac performance review · 03:07:01 UTC

These two full-frame JPEGs come from the eleven-frame scripted standalone Lantern run on December 6. The capture recorded Unreal 5.8.4, Metal Bindless SM6, 1280 × 960, and build label `f38cee6-with-local-role-controls`. Both keep the live HUD, original exposure and camera framing.

The [full sequence](revised-sequence) runs from the approach and concourse through joining, reaching and splitting. It finishes with both occupied pads, the passenger’s reaction, the ferry’s answer and the restored player view.

![Three pulls the lever before the split](revised-030701-three-at-lever.jpg)

**Frame 06 · Hand on lever.** Three’s fist meets the handle, with all three cells and buttons visible. Compared with the first capture above, warm light rounds the eye rims and the smile reads from across the frame. The pupils still point screen-right while the working hand is screen-left. A glance toward contact would give the pull intention. The clock tower crowds the right crown point.

![The same three units clear the signal as One and Two on separate marked stations](revised-030701-one-and-two-on-stations.jpg)

**Frame 08 · Both stations.** The camera stays put through the split. One stands over a single dot and Two over a pair. Their separation, the tilted green signal and the live Join and Split controls make the result and the next choice readable in one view. The lit lamp loses its rim in a white disc, and Two’s numeral overlaps the clock tower. Resolve those silhouettes before judging the final scene lighting. These frames cover the shore signal. Five’s boarding workshop and physical iPad playback need their own review.

## Ferry horn timing in the two manual films

The game calls the wheelhouse horn 0.34 seconds into the waterline shot, while the boarding lamp is coming on. Each original master WAV captured 1.771 seconds around that sound because the mixer suspended during silence. For these two exports, the encoder preserved the recorded waveform and restored the surrounding silence. It copied every original picture packet with its original timestamps.

| Manual film | First waterline source frame | Cut in the edited picture | Audible horn in the MP4 | Picture / sound duration |
| --- | --- | --- | --- | --- |
| [First, 720 × 540](lantern-first-play.mp4) | 216 at 14.138974 s | 14.152174 s | 14.492167 s | 21.065217 / 21.065000 s |
| [Revised, 1280 × 960](lantern-revised-play.mp4) | 269 at 16.416260 s | 16.416000 s | 16.756021 s | 23.952000 / 23.952000 s |

The preceding source frame shows One and the shore lamp in each take. The next shows the moored ferry. Matching that transition in the existing 21-second edit accounts for its crop and frame timing. The horn first crosses −60 dBFS at 0.141833 seconds in both source WAVs. Decoding the final AAC tracks gives the onset times above. Source picture packet hashes and all 315 and 393 packet timestamps matched across the repair.

To reproduce with the local take and its existing film, run `python3 Tools/encode-play-recording.py TAKE --repair-picture FILM --horn-at CUE --output NEW.mp4` from the Unreal project. Use 14.492174 for the first film and 16.756000 for the revised film. New recordings ask the master mixer to stay awake through silence and log the horn cue on the frame clock.

## Three at the lever and the signal after the split

![Three turns both pupils toward the hand pulling the lever](three-finds-the-grip.jpg)

At the same camera position, Three now glances across to the lever hand. The clock tower leaves clear sky around all three crown points. Her elbow and the line of her gaze both lead to the handle. The smile stays fixed through contact. Watch the held expression in the next movement review.

![One and Two occupy their own pads with the lamp lit above them](signal-lens-after-split.jpg)

The new bronze housing gives the lit lens a visible edge. Two’s numeral has cleared the tower. The rim still reads bright yellow when lit, and the low horizon has little cloud detail. Both images come from the same 1280 × 960 Metal SM6 standalone run at 03:27 UTC.

### The waterfront at gameplay distance

![Three at the lantern, with the palm crowns silhouetted against the cloud bank](three-at-the-harbor.jpg)

The photographed cloud bank gives the crown, pupils and signal arm a common light direction. The M4 standalone game captured this frame during the eleven-shot signal sequence on December 5. The enamel mouth and eyes remain readable at this distance. The conspicuous horizontal bands across the water still compete with Three's face.

![The answering ferry against the extended horizon](ferry-on-the-open-water.jpg)

The water extends past the visible horizon and the evening sky continues through the open cabin. The hull reads clearly against the clouds. The cabin interior and nearby architecture still need the lived-in detail of the waterfront art target.
