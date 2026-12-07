# The inlet has an answer

Main mission 35 from the [mission roster](../../../tools/cast_review/missions-01-50.json), in chapter 4. When the main mission before it is complete, the map room opens the signal terrace on the near bank of the inlet:

- a strip of thirty marks on a gantry at the water's edge, kept in five runs of 6, 2, 10, 4 and 8 marks from the left, each run in its own colour, with a key for each run on Thirty's desk;
- an instrument cabinet with three ports, of three, six and five lamps, and Salcedo's blue numeral 1, the crossover's scanner guide, who has no cells;
- five reply lamps on posts between them, each post with a rung for every mark of the run it answers;
- the far bank across the water, with a beacon and a line of lamps toward Moon Deck.

Thirty-Five splits into Thirty, who has a cell for every mark on the strip, and the returning Five, who has a cell for every reply lamp: 30 + 5 = 35. The scanner finds the port with a lamp for every run, Thirty lights the runs, and Five answers them with her lamps from the shortest run to the longest: 2 + 4 + 6 + 8 + 10 = 30. Rejoined, Thirty-Five plays the reply across the inlet, and the far beacon answers.

![Thirty-Five from the front, three-quarter and close](thirtyfive-studio.jpg)

Thirty-Five is drawn as Thirty beside Five: six columns of five white cells with the Thirties' yellow frames, and one column of Five's cyan cells on the right. The numeral reads 35. When Thirty-Five splits, the six white columns leave as Thirty, drawn as in mission 30, and the cyan column leaves as Five, who steps to the reply lamps. Every one of the thirty-five cells stays on screen and is counted. In this mission the friends stand at three quarters of the crew's scale, so a cell is 16.2 cm. This is a first approximation made for the game, not official art. [Authoring](../../../unreal/LoreCoast/SourceArt/Characters/build_thirtyfive.py) · [Thirty-Five](../../../unreal/LoreCoast/SourceArt/Characters/SM_CoastThirtyFive_Signal01.glb)

## In the Mac game

![Thirty and Five at the strip keys and the dark reply lamps, the top port barred after the scanner counts its three lamps, the bottom port matched in gold, the first lamp lit for the run of two, all five lamps lit for 2 + 4 + 6 + 8 + 10 = 30, and Thirty-Five whole after playing the reply, with the far beacon and its lamps lit](thirtyfive-signal-frames.jpg)

[Watch the mission with the game’s sound](thirtyfive-signal.mp4).



- **The ports:** **1**, **2** and **3** send the scanner to look at the top, middle or bottom port. It hops, its viewer's beam rests on the port, and the port's lamps are counted one by one. The top port has three lamps and the middle one six. A port without a lamp for every run flickers red while the scanner shakes its head, and is then barred; the hint says why: too few lamps leave runs unanswered, too many leave a lamp with nothing to answer. The bottom port, with five lamps, turns gold, and a cable lights from it to the reply lamps. A barred port is not offered again, and once the match is found no port is.
- **The strip:** **J** splits Thirty-Five. Thirty stays at the keys and Five steps to the reply lamps. **Q**, **W**, **E**, **R** and **T** light the first to the fifth run: its marks light one by one, and the panel names the run and its length. Five answers a lit run with her next lamp, which climbs its post one rung for each mark. Before the port is found her lamps stay dark. The reply climbs from the shortest run to the longest: a longer run is refused while a shorter one still waits. **U** takes the last lamp back.
- **The reply:** with five lamps lit, 2 + 4 + 6 + 8 + 10 = 30 marks are answered. **J** rejoins Thirty-Five, and **P** plays the reply across the inlet: each lamp flashes once for each mark of its run, on a note that climbs from lamp to lamp. The far beacon answers with two long blinks, and the lamps on the far bank light one after another toward Moon Deck and stay lit. **B** returns to the map room.

The rules are an engine-free header with its own tests ([rules](../../../unreal/LoreCoast/Source/LoreCoast/CoastThirtyFivePuzzle.h), [tests](../../../unreal/LoreCoast/Tests/CoastThirtyFivePuzzleTests.cpp)):

- Only the port with as many lamps as the signal has runs matches. A port ruled out stays barred.
- Thirty lights any run that has no lamp yet, and only while Thirty-Five is split.
- A run gets a lamp only after the port is found, and only when every shorter run already has one: the first lamp answers the shortest run.
- The last lamp can be taken back until the reply has been played.
- Only the whole Thirty-Five plays the reply, and only with all five lamps lit.

The tests walk all 128 reachable save states (216 with the refusals) and check that they are exactly the records the loader accepts. They also replay the review's fourteen beats and the save that starts a later chapter's review:

```
Thirty-Five signal: thirty marks in five runs, the five-lamp port alone matches, runs answered only from shortest to longest, last lamp taken back, review and seed replayed, 128 save states (216 with refusals) passed.
```

The public review (`… -LoreCoastChapter=35 -LoreCoastThirtyFiveReview`) starts on the terrace with every earlier chapter complete:

1. It checks that the whole Thirty-Five can light no run, take back no lamp and play nothing, and splits Thirty-Five into Thirty and Five.
2. Thirty lights the first run, six marks, before the port is found: Five's lamps stay dark.
3. The scanner looks at the top port, with three lamps: too few, and it is barred. Then at the bottom port, with five lamps: it matches.
4. Thirty lights the run of six again. It is refused, because shorter runs are waiting.
5. The run of two gets the first lamp and the run of four the second. Five takes the second lamp back and answers the run of four again. The review checks that a run with a lamp is not offered again and that a lamp taken back frees its run.
6. The runs of six, eight and ten get the third, fourth and fifth lamps: 2 + 4 + 6 + 8 + 10 = 30.
7. It checks that the reply cannot be played while Thirty-Five is apart, rejoins Thirty-Five and plays the reply across the inlet. It waits for the far beacon's answer, checks the save and reopens the terrace from it.

Before every step it checks that all thirty-five cells are in distinct places, that the strip lights exactly the runs that have lamps, that the lit rungs are the marks answered and each lamp stands as high as its run is long, that a port is barred exactly when it has been ruled out, that the cable and the scanner's beam show only once the port is found, that Five stands at the reply lamps exactly when Thirty-Five is split, and that the far beacon and its lamps are lit only after the reply has been played.

Built in the Mac editor and run by its scripted review on 12-06, twice: on the desktop renderer and on the Mac’s mobile renderer, each time from a save in which every earlier chapter is complete. Both runs ended with `Thirty-Five signal review completed beats=14 found=1 ruled=10 lamps=5 marks=30 played=1 completeArt=1 reopened`. Nobody has played this mission by hand yet, and it has not run on an iPad: touch, frame times and thermals have not been measured.

**Departures from the roster, for cloud and the owner:**

- The traces recorded in mission 34 are not carried here. The signal is authored as five runs of 6, 2, 10, 4 and 8 marks, and nothing is read from mission 34's save.
- The reply's order is not a free choice. The roster says to choose it; here it is accepted only from the shortest run to the longest, and the hint explains a refusal.
- There is no sibling switch, and the keys are not labelled for the Explorer or the Navigator.
- "Five carries the new cue back to both sibling projects" is not shown. No later mission reads this save; Fifty's harbor reply has its own five cues.
- The route to Moon Deck is the line of lamps on the far bank. There is no walkable route.

**Open for review:**

- Thirty-Five's colours and layout: Thirty's yellow-framed white cells with Five's cyan column on the right.
- Whether the blue scanner reads as Salcedo's numeral 1 at this size.
- Whether the run colours on the strip, the keys and the lamps tell the five runs apart. Lit marks on the strip are pale.
- The shortest-to-longest rule, and whether its hint is clear enough for the first try.
- The reduced scale of the friends in this mission.
- The sound of the reply: one note per lamp, climbing from 220 to 392 Hz, then the far beacon's two-note answer and a chime.

The camera was moved closer after the first run, in which the set filled little more than half the frame and its lower half was empty terrace.
