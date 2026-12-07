# A postcard you can walk through

Main mission 50 from the [mission roster](../../../tools/cast_review/missions-01-50.json), the last main mission of the coast story. Once the main mission before it is complete, the map room opens the moon deck:

- a timber deck with two marks: a paper mat before the paper screen and the round listening platform;
- the Explorer's paper screen in a timber frame on the left, above a shelf with five brass places;
- the Navigator's reply board on the right: five brass cups in a row, counted by chalk pips, above a shelf where the five cues wait;
- Fifty's guitar on its stand at the front of the deck;
- the promenade beyond, with its rail and ten lamps;
- the sea, the sky and, at the end, the moon.

Fifty splits into two Twenty-Fives, one for each mark. The Explorer performs the fold-and-shadow sequence in five counted steps, the Navigator arranges the harbor reply from five cues in an order of their own, and the rejoined Fifty plays the closing phrase on guitar while the promenade lights up lamp by lamp.

![Fifty from the front, three-quarter and close](fifty-studio.jpg)

Fifty is drawn as five Tens side by side in the Fifties' colour: fifty white cells in ten columns of five, each with a cyan frame. The numeral reads 50. The left five columns leave as one Twenty-Five and the right five as the other, and each half wears the Twenty-Five model from mission 25: four white columns with apricot frames and Five's cyan column. This is a first approximation made for the game, not official art. [Authoring](../../../unreal/LoreCoast/SourceArt/Characters/build_fifty.py) · [Model](../../../unreal/LoreCoast/SourceArt/Characters/SM_CoastFifty_Postcard01.glb) · [Import](../../../unreal/LoreCoast/Content/Python/coast_grid_cast.py)

## In the Mac game

![Six frames of Fifty’s moon deck: Fifty whole between a paper screen and a listening platform, the screen’s five cut-paper steps, the reply board with five cues, Fifty whole again, the promenade lamps lit under the moon, and the story’s closing line](fifty-postcard-frames.jpg)

[Watch the mission with the game’s sound](fifty-postcard.mp4).

Fifty’s cells are drawn at 0.62 of the usual size, so the whole Fifty is 134 cm wide.

- **The paper screen:** each step stands a folded paper card on the shelf and unfolds its shadow on the paper, with two creases and a note one step higher each time: the waves, the pier, the ferry, the lighthouse with its lamp alight, and a gull. Five steps make the postcard, and the pane glows a little more with each. A step can be undone.
- **The reply board:** the five cues wait on the shelf as small tokens: a rope knock, a water slap, the ferry's horn, the harbor bell and a gull. A chosen cue flies up into the next cup and sounds once. A cue that is already in the reply has no button, so each is used once. The last cue can always be taken back. When the fifth cue is in, the platform plays the whole reply through in the Navigator's order, and each cup glows in turn.
- **The two Twenty-Fives:** each stands at its own mark under its own project, and hops when it adds to it. The buttons are labelled for the Explorer and the Navigator. There is no sibling switch.
- **The closing phrase:** rejoined between two finished projects, Fifty plays ten plucked notes: nine that climb, turn and come home, and a soft full chord on the tenth. Fifty bobs to each note, the guitar's strings shine at every pluck, and one promenade lamp lights with each note. The first five notes pass over the five folded cards. Under the last five, the harbor reply answers in the Navigator's order, so the chosen order is heard in the finale.
- **The closing view:** evening comes over the water as the lamps light, the moon rises with the tenth, and all ten lamps stay lit from then on. The hint becomes the closing line of the whole story: "That is the whole coast story, from a light on the shore to a postcard you can walk through. The promenade is lit, the crew is all here, and you are welcome back any time."
- **Editing later:** both projects stay open. The Explorer can undo and redo steps and the Navigator can take cues back and choose another order, and neither touches the other's work. The first performance stays kept. Fifty can play the closing phrase again whenever both projects are finished.

The rules are an engine-free header with its own tests ([rules](../../../unreal/LoreCoast/Source/LoreCoast/CoastFiftyPuzzle.h), [tests](../../../unreal/LoreCoast/Tests/CoastFiftyPuzzleTests.cpp)):

- Whole, Fifty has no free hands: both projects need the split.
- The sequence has five steps, taken one at a time, and every step can be undone.
- The reply has five places and five cues. A cue is used once: one that is already in the reply is refused, and nothing changes.
- The reply fills from the front, and only its last cue comes back.
- The Explorer's steps and the Navigator's cues never change each other.
- Only the whole Fifty, around two finished projects, plays the closing phrase. The mission is complete once it has, and it stays complete when a project is changed afterwards.

The tests walk all 15648 reachable save states, check that the loader takes exactly those records and no others, and count the 120 possible replies (5 × 4 × 3 × 2 × 1). Their last line:

```
Fifty postcard: 25 + 25 cells, five counted steps, 120 harbor replies of five cues each used once, 15648 save states (all the loader takes) passed.
```

The public review (`… -LoreCoastChapter=50 -LoreCoastFiftyReview`) starts on the moon deck with every earlier chapter complete:

1. It checks that the whole Fifty can change neither project nor play the closing phrase, then splits Fifty.
2. It checks that there is nothing to undo, then performs the five steps, and checks that there is no sixth step and that the fifth can be undone.
3. It arranges the reply: bell, knock, slap, gull, horn. Before every cue it checks that no cue already in the reply can be used again and that the last one can be taken back.
4. It checks that the closing phrase cannot be played while Fifty is apart, and rejoins Fifty.
5. Fifty plays the closing phrase. The review waits for it and about three seconds more, so that the closing line is seen, checks the save, and reopens the moon deck from its save.

Before every step it checks that all fifty cells are in distinct places, that the two Twenty-Fives stand apart exactly when the rules say Fifty is split, that the screen shows exactly the performed steps, that every cue is in the cup of its place in the reply or on its own place on the shelf, and that the ten lamps are lit exactly when the performance is kept. After the reopen it checks the same again.

Built in the Mac editor and run by its scripted review on 12-06, twice: on the desktop renderer and on the Mac’s mobile renderer, each time from a save in which every earlier chapter is complete. Both runs ended with `Fifty postcard review completed beats=13 steps=5 cues=5 parts=10 closed=1 lamps=10 completeArt=1 reopened`. Nobody has played this mission by hand yet, and it has not run on an iPad: touch, frame times and thermals have not been measured.

**Departures from the roster, for cloud and the owner:**

- The fold-and-shadow sequence and the five cues are authored here. They are not read from the Explorer's and the Navigator's earlier saves: no existing accessor offers a saved fold sequence, and the reply needed five different cues where Nine's kept phrase has three sounds.
- There is no "call Navigator" and no handoff choice. Both siblings' buttons are on the panel together, labelled, and there is no sibling switch.
- The Explorer's steps are counted, not chosen: the sequence is always the same five shadows in the same order. The Navigator's order is the one free choice, and any of the 120 orders is accepted.
- Each half is drawn as mission 25's Twenty-Five, with its apricot frames and Five's cyan column, although Fifty's own cells have cyan frames.
- Fifty's "returning-crew invitation" is the closing line and the lit promenade. Nothing is added to the map room or the album by this mission's code.
- "Its closing view opens the promenade toward the Tidal Arcade chapter" is the lit promenade behind the deck. There is no way onto it.
- The guitar stands on its stand and its strings shine. Fifty does not hold it.

**Open for review:**

- Fifty's layout and size (ten columns of five at 0.62 scale between the two projects).
- Whether the five shadows and the five cue tokens read at this size. The tokens are about 10 cm across.
- Whether the two projects, hung above the Twenty-Fives' heads, are clear of the numerals. By arithmetic the shelves clear them by a little under 2 percent of the frame's height. In the review's frames each 25 sits just under its shelf and can be read.
- The closing phrase itself, and how loud the reply's cues are under its last five notes.
- Up to nine buttons show while Fifty is apart. On an iPad the panel may wrap to three rows. In the review's 1024 × 768 frames eight buttons take two rows.
- Whether the first performance should stay kept after a project is taken apart again (today it does).
