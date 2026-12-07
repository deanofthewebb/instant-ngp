# A show you can enter from either side

Main mission 40 from the [mission roster](../../../tools/cast_review/missions-01-50.json). Once the main mission before it is complete, the map room opens the festival pavilion:

- a plank floor on the festival lawn, with the evening sea, a few stars and the moon behind it;
- the paper door on the left: a paper screen on timber ribs, with a paper lantern;
- the sound door on the right: a curtain, with a brass horn;
- two strips of twenty cue lamps along the front, one from each door, each on four boards of five;
- the join between the strips: a post with a lantern in two halves;
- tonight's lantern on a rope between the doors;
- the festival notice behind Forty.

Forty splits into two Twenties, one for each door. Each Twenty rehearses a different opening of twenty cues from its own door, five at a time. The join is tested from both doors, and Forty, rejoined, plays the whole show: all forty cues.

![Forty from the front, three-quarter and close](forty-studio.jpg)

Forty is drawn as two Twenties side by side: forty white cells with green frames, the Forties' colour, in eight columns of five. The numeral reads 40. The left four columns leave as the paper door's Twenty and the right four as the sound door's Twenty, each with Twenty's own cells and face. This is a first approximation made for the game, not official art. [Authoring](../../../unreal/LoreCoast/SourceArt/Characters/build_forty.py) · [Model](../../../unreal/LoreCoast/SourceArt/Characters/SM_CoastForty_Doors01.glb) · [Import](../../../unreal/LoreCoast/Content/Python/coast_grid_cast.py)

## In the Mac game

![Two Twenties between the paper door and the sound door, five paper cues rehearsed, a join test refused with a pointer over the sound opening’s first lamp, both openings at twenty cues with a Twenty at each door, Forty rejoined over a join that holds, and the whole show of forty cues played](forty-doors-frames.jpg)

[Watch the mission with the game’s sound](forty-doors.mp4).

- **The cast:** at the pavilion the cast stands at three quarters of the usual toy size, so that Forty, 130 cm wide, and a Twenty at each door stay in frame.
- **The openings:** each press rehearses five cues. The five lamps light one by one with their notes, and the Twenty at that door nods on each: 5, 10, 15, 20. The paper cues are soft taps that climb through five notes. The sound cues are small bells that come down through them. The Explorer's buttons work the paper door and the Navigator's the sound door.
- **The join:** a test sends a quick light from the door along every rehearsed cue. The join holds only when both openings have reached it, twenty cues and twenty cues, and then that door's half of the join's lantern turns gold. A test made too early is refused: two soft low notes, a red pointer over the first cue lamp that is still dark, and a hint that names the numbers. Nothing is lost.
- **The whole show:** rejoined, Forty plays tonight's opening from its door to the join, the join rings, and the other opening follows from its own door: twenty cues and twenty more. The festival notice then shows an arrow to each door.
- **Tonight's opening:** a gold lantern slides along its rope to the door whose opening begins. It can be changed at any time, before or after the show, and both strips stay lit.

The rules are an engine-free header with its own tests ([rules](../../../unreal/LoreCoast/Source/LoreCoast/CoastFortyPuzzle.h), [tests](../../../unreal/LoreCoast/Tests/CoastFortyPuzzleTests.cpp)):

- An opening is rehearsed only from its own door, with a Twenty standing there.
- Five cues can be taken back until the join has held. After that both openings stay whole.
- The join can be tried from a door as soon as that door has cues. It holds only with twenty cues on both sides, and a refused test changes nothing that is saved.
- The join has to hold from both doors.
- Only Forty, rejoined, plays the whole show, and only over a join that has held from both doors.
- Tonight's opening can be changed at any time, and changing it never touches a cue of either opening.

The tests walk all 772 reachable states, which are 620 different saves (a refused test is part of the state and not of the save). They check that the loader accepts exactly those saves and no other record, and that the steps the game uses to write a complete save for a later review are accepted and finish the mission.

The public review (`… -LoreCoastChapter=40 -LoreCoastFortyReview`) starts at the pavilion doors with every earlier chapter complete:

1. It splits Forty and checks that an opening cannot be rehearsed without its Twenty.
2. It sends a Twenty to the paper door and rehearses five, ten, fifteen and twenty paper cues.
3. It tests the join from the paper door while the sound opening has no cues, and checks that the test is refused and that the pointer hangs over the sound opening's first lamp.
4. It sends the other Twenty to the sound door and rehearses its twenty cues in fives.
5. It tests the join from the sound door and then from the paper door. It checks that the Twenties cannot play the show and that cues can no longer be taken back.
6. It rejoins Forty and plays all forty cues, the paper opening first.
7. It lets the sound opening begin tonight instead, and reopens the pavilion from its save with both openings whole.

Before every step it checks that all forty cells are in distinct places, that each strip shows exactly its rehearsed cues, and that the join's lantern, the pointer, tonight's lantern and the festival notice match the rules.

Built in the Mac editor and run by its scripted review on 12-06, twice: on the desktop renderer and on the Mac’s mobile renderer, each time from a save in which every earlier chapter is complete. Both runs ended with `Forty doors review completed beats=17 cues=20,20 held=11 opener=1 played=1 completeArt=1 reopened`. Nobody has played this mission by hand yet, and it has not run on an iPad: touch, frame times and thermals have not been measured.

**Departures from the roster, for cloud and the owner:**

- The player does not stand at each sibling's saved position. The Explorer's buttons work the paper door and the Navigator's the sound door, and there is no sibling switch.
- The two openings are fixed patterns of five notes. The player rehearses them in fives and does not compose them, and they are not read from the siblings' saved projects.
- Testing the joining point is a light that runs along the rehearsed cues. It is not a performance of the join.
- The festival notice is a board inside the pavilion with an arrow to each door. It is not yet a notice elsewhere in the world.
- The whole show has to be played once, from either door, to finish. Playing it from the other door as well is offered and counted, not required.
- The review has seventeen beats, more than the nine to fourteen asked for, because two openings in fives take eight on their own.

**Open for review:**

- Forty's layout (two Twenties side by side) and the three-quarter cast size at the pavilion.
- Whether the openings should be the siblings' own kept phrases.
- Whether the second half of the show should run outward from the join to the other door, so that the light crosses the pavilion in one line.
- Whether finishing should need the whole show from both doors.
