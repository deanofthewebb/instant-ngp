# Hear the inlet from both banks

Main mission 34 from the [mission roster](../../../tools/cast_review/missions-01-50.json), in chapter 4. When the main mission before it is complete, the map room opens the inlet's paired listening dishes:

- a listening dish on a post at the edge of each bank: amber on the west bank, on the left, and teal on the east bank, on the right;
- five buoys stepping up the channel between them, one of which is the bell;
- a trace board over the water at the back, with a row of seventeen marks for each dish and a lamp for each mark between the two rows.

Thirty-Four splits into two Seventeens, one for each dish: 17 + 17 = 34. Each dish draws what it hears as a trace of seventeen marks, and the two traces agree on every mark only when both dishes point at the bell. Then the Seventeens record a channel each. Rejoined, Thirty-Four compares the two channels, west on the left and east on the right.

![Thirty-Four from the front, three-quarter and close](thirtyfour-studio.jpg)

![Seventeen from the front, three-quarter and close](seventeen-studio.jpg)

Thirty-Four is drawn as Thirty with Four on top: six columns, thirty white cells with yellow frames counted in rows from the floor, and Four's four green cells in a short sixth row. The numeral 34 stands in the open corner beside that row. Seventeen is new here and is drawn as Ten with Seven on top: three columns, ten white cells with red frames, and Seven's seven rainbow cells above them, from red to violet, ending in a row of two. When Thirty-Four splits, its left three columns leave as the west Seventeen and its right three as the east one. Each takes two of the four green cells for its own short top row, so the two green cells over the middle columns step one column to the right as they leave. Every one of the thirty-four cells stays on screen and is counted. In this mission the friends stand at eight tenths of the crew's scale, so that a Seventeen six rows high fits beside its dish. This is a first approximation made for the game, not official art. [Authoring](../../../unreal/LoreCoast/SourceArt/Characters/build_thirtyfour.py) · [Thirty-Four](../../../unreal/LoreCoast/SourceArt/Characters/SM_CoastThirtyFour_Dishes01.glb) · [Seventeen](../../../unreal/LoreCoast/SourceArt/Characters/SM_CoastSeventeen_Dishes01.glb) · [Import](../../../unreal/LoreCoast/Content/Python/coast_grid_cast.py)

## In the Mac game

![Two Seventeens waiting on the banks of the inlet, both listening with fourteen of seventeen marks agreeing, the west dish turned to the bell with sixteen agreeing, both dishes on the bell with all seventeen marks agreeing, both channels recorded, and Thirty-Four comparing the two channels](thirtyfour-dishes-frames.jpg)

[Watch the mission with the game’s sound](thirtyfour-dishes.mp4).

- **The dishes:** a Seventeen walks to the dish on its own bank and listens. A thin beam in the dish's colour runs from the dish to the lamp of the buoy it is aimed at, and that lamp takes the dish's colour. The Navigator turns the west dish and the Explorer the east dish, one buoy farther or nearer at a time. A dish turns only while its own Seventeen listens at it. After every move the dish plays back softly what it hears.
- **The board:** the west dish's row is on top and the east dish's row below, each with a tag in its dish's colour. A tall bar stands at every mark where the dish hears a ring. A dish aimed at the bell draws all ten rings of the pattern: ring, rest, ring, ring, rest, over seventeen marks. For every buoy it is off it loses one ring, the west dish from the end of the pattern and the east dish from the beginning. A lamp between the rows is green where the two traces agree and red where they differ. The panel counts the marks that agree.
- **The recording:** when all seventeen marks agree, the two Seventeens record, one channel each, and the bell's buoy turns gold. Rejoined, Thirty-Four carries both channels and compares them: the west channel plays on the left and the east channel on the right, and each mark lights on the board as it sounds.

The rules are an engine-free header with its own tests ([rules](../../../unreal/LoreCoast/Source/LoreCoast/CoastThirtyFourPuzzle.h), [tests](../../../unreal/LoreCoast/Tests/CoastThirtyFourPuzzleTests.cpp)):

- A dish needs its own Seventeen. Without one it does not turn and draws nothing.
- A dish turns one buoy at a time and stops at the first and the fifth buoy. Every turn can be turned back.
- The traces agree on seventeen marks less one for every buoy either dish is off. Only both dishes on the bell give seventeen. Two dishes on the same wrong buoy do not agree.
- Only traces that agree on every mark can be recorded, and only once.
- Only Thirty-Four, rejoined, compares the channels.
- The dishes keep their aims when the Seventeens leave and when Thirty-Four rejoins, and both can be visited and turned again after the recording.

The tests walk all 750 reachable save states and check that they are exactly the records the loader accepts. They also replay the review's eleven beats, with every count and refusal the review checks, and the save that starts a later chapter's review.

The public review (`… -LoreCoastChapter=34 -LoreCoastThirtyFourReview`) starts at the dishes with every earlier chapter complete:

1. It checks that no dish can be worked before the split, and splits Thirty-Four into two Seventeens.
2. It checks that no dish turns without a listener, and sends a Seventeen to the west dish, whose trace shows eight rings.
3. It checks that the east dish will not turn without its own Seventeen, and sends the other Seventeen there. Its trace shows nine rings, and 14 of 17 marks agree.
4. The Navigator turns the west dish two buoys farther: 15, then 16 marks agree, and the west trace is whole.
5. The Explorer turns the east dish one buoy nearer, the wrong way, and a ring is lost: 15. Then two buoys farther: 16, then 17.
6. Before every one of those turns it checks that traces that differ cannot be recorded.
7. It records, checks that two Seventeens can neither compare the channels nor record them twice, and rejoins Thirty-Four.
8. Thirty-Four compares the channels. The review waits for the playback to end and reopens the dishes from their save.

Before every step it checks that all thirty-four cells are in distinct places, that one face or two stand on the banks as the split says, that each Seventeen is on its own bank and beside its dish exactly when it listens there, that each dish's beam ends on the lamp of the buoy it is aimed at and shows only while its Seventeen listens, that the board draws for each dish exactly the rings the rules say it hears, and that the aims agree on the expected number of marks.

Built in the Mac editor and run by its scripted review on 12-06, twice: on the desktop renderer and on the Mac’s mobile renderer, each time from a save in which every earlier chapter is complete. Both runs ended with `Thirty-Four dishes review completed beats=11 split=0 aims=3,3 agree=17 recorded=1 compared=1 completeArt=1 reopened`. Nobody has played this mission by hand yet, and it has not run on an iPad: touch, frame times and thermals have not been measured.

**Departures from the roster, for cloud and the owner:**

- There is no sibling switch and no call across the water. The west dish's buttons are labelled for the Navigator and the east dish's for the Explorer, and one player can press both. So the roster's choice of whether to take over the other dish's alignment is not a separate step.
- Recording is its own step, allowed only when all seventeen marks agree. The roster goes from matching the traces straight to rejoining.
- What a dish hears is a rule made for the game, not acoustics: one ring lost for every buoy the dish is off. The bell is always the fourth buoy, and the dishes are always found on the second and third.
- The two listening viewpoints are the two dishes. Each keeps its aim in the save and can be visited and turned again, but one camera shows the whole inlet. There is no separate view from each bank.
- Where the next signal should be tested is shown by the bell buoy's gold lamp and said in the hint. Nothing in the wider world changes yet, and no later mission reads this save.
- The recording is not stored as sound. The save keeps that the channels were recorded and compared, and both aims. The comparison is synthesized again each time from the bell's pattern.
- Seventeen is a new character authored here. No earlier mission has one.

**Open for review:**

- Thirty-Four's colours and layout (Thirty with Four on top, six columns with a short sixth row) and Seventeen's (Ten with Seven on top, three columns ending in a row of two).
- Whether the amber and teal tags are enough to tell the two rows apart. There is no lettering in the scene.
- The bell's pattern, and whether losing rings from opposite ends reads as pointing away from the bell.
- The buoys stepping from side to side of the channel, so that none hides the next.
- The reduced scale of the friends in this mission.
- The sound of the comparison, the project's first two-channel sound. In the review's own recording the left and right channels are identical until the comparison and differ during it, with the east channel 12 ms behind the west. Nobody has listened to it yet. Summed into one speaker the two channels partly cancel, to about 5 dB below one channel alone, so it wants a listen on the iPad's speakers.
