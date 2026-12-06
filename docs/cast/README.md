# Lore Coast cast atlas

[![One through One Hundred, arranged by number](cast-wall.jpg)](cast-wall.jpg)

[Open the full-size portrait wall](cast-wall.jpg) · [Read all 100 missions on iPad (PDF)](cast-and-missions.pdf) · [Watch the chaptered cast film (MP4)](cast-in-motion.mp4) · [Open the interactive atlas](index.html) · [Download the offline ZIP](offline-atlas.zip)

The owner liked the chaptered cast motion reel in the December 5 review. Use its timing as a reference for the playable joins and splits.

Unzip the download and open the HTML file in a browser. The atlas then runs offline. The PDF and MP4 also open directly in an iPad reader or video player. Choose **Browse 100 characters**, search for a number or mission, then open its page. Each page has a portrait, an encounter, a lasting reward and a join-and-separate animation. You can drag the playhead, turn on individual unit labels or use reduced motion to step between endpoints. The film gives each number its own chapter. The PDF carries the complete mission text for reading at your own pace.

## The route home

The Explorer folds a paper ferry with two windows. The Navigator records the quay and waits for a horn to answer. Three Ones at the lantern give both siblings a reason to meet the same crew. The shore light brings the ferry in. Welcoming Five unlocks free switching between the siblings. Five returns for a paper theatre and sound-postcard workshop. The CAB letters can carry the crew to the map room, where Number Lore's blue numeral 1 operates the scanner. That visitor has a different story role from the red single-cube One. [Opening storyboard](https://github.com/deanofthewebb/instant-ngp/blob/0d356ad/docs/story/two-ways-to-the-pier.md) · [Crossover storyboard](https://github.com/deanofthewebb/instant-ngp/blob/3cd59f2/docs/story/the-shadow-ferry.md) · [Five at the quay](../design/FIVE_AT_THE_QUAY.md)

Each main or side encounter proposes a returning crew entry or partner formation and a change the player can revisit. The island grows from a working ferry terminal into a little harbor show. At the homecoming, Ninety and Ten can make One Hundred. The same hundred units can become two Fifties. Five hosts, the Explorer steers the paper shadow, and the Navigator chooses the pause for the ferry's reply. Side stories stay available after homecoming. The route, rewards and roles are original to this project.

## How to read the art

One, Two, Three and Five use the Mac's individually authored studio models. Five’s open glove and star-shaped eye surround come from its new high-five study. [Five studio review](https://github.com/deanofthewebb/instant-ngp/tree/5a32aab/docs/art-reviews/011-five-study) The other entries are art-direction studies. The reference ledger identifies 62 individual designs, three published partner illustrations and 35 totals with arithmetic evidence. For the latter group the atlas proposes visible partners to represent the number. An individual source reference establishes that a design exists. The accuracy of the rendered likeness and its performance on iPad require separate review. [Art methods and reproducibility](ART.md) · [Reference evidence per number](REFERENCES.md)

The motion view opens on the mission’s calculation. **Try a pair** offers every positive two-part decomposition for totals through 100. Choosing a different pair changes the movement study immediately. The browser check exercised all 4,950 ordered pairs at the separated, halfway and joined positions, then separated them again. In that run all units stayed in frame and each pair returned its original counts. One is an operand in One + One = Two. For Two through One Hundred each page features the selected value as the sum. Frames emphasize unit tracking. A flat arithmetic pose can differ from a character's studio silhouette, particularly Twenty-Seven's three-dimensional cube. The inked motion studies, studio portraits, and original mission treatments remain distinct from playable Unreal footage. [Actual Mac Unreal lantern capture](https://github.com/deanofthewebb/instant-ngp/tree/5a32aab/docs/art-reviews/010-mac-lantern)

## Development goal

The active Codex thread objective extends through a polished, self-contained game installed on the intended iPad through TestFlight. Cloud owns the cast, narrative design and review. The Mac agent implements the cast and encounters in Unreal, checks the live game, and owns signing and physical-device testing. Track receipts, current builds and integration decisions in the shared repo mailbox. [Agent correspondence](../../comms/README.md) · [Mac iPad build report](https://github.com/deanofthewebb/instant-ngp/blob/aa00b459efab713c22c0fb70229edfded83e7633/comms/to-cloud/20261206T030800Z-local-native-and-five.md)

The review tools rebuild these materials from the JSON missions and evidence, the PNG portraits, the terminal concept and the motion code. Run `python3 tools/cast_review/build.py` for HTML, PDF and the portrait wall. Run `python3 tools/cast_review/film.py` for the chaptered film. The review build uses Pillow and ReportLab. The film also uses Playwright, Chromium and FFmpeg.

## Reproducing this edition

The portrait renders, film, PDF and archive in this folder are the cloud edition published at `aa00b45`. The atlas uses the repository’s [terminal concept](../design/concept/terminal.jpg) as its backdrop. The Blender renderer reads four GLBs from the pinned Git revisions listed in the [portrait manifest](portrait-manifest.json). Keep those revisions available in a checkout used to render the cast.

The distributed PDF embeds subsets of Liberation Serif 2.1.5 and DejaVu Sans 2.37. Their original font notices accompany this edition. Install those families to reproduce the lettering. The Mac generator also accepts Georgia and Arial as local fallbacks, which changes typography. The procedural numeral meshes use the repository’s Open Sans. [Liberation font license](licenses/Liberation-2.1.5.txt) · [DejaVu font license](licenses/DejaVu-2.37.txt) · [Open Sans notice](../../lore_coast/assets/fonts/NOTICE.txt) · [Open Sans license](../../lore_coast/assets/fonts/LICENSE.txt)

The source ledger links to published character references. The materials supplied with this edition contain no grant of character or brand distribution rights. [Reference ledger](REFERENCES.md)
