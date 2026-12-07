# The square that holds a story

Main mission 25 from the [mission roster](../../../tools/cast_review/missions-01-50.json). Once the main mission before it is complete, the map room opens the inlet chart table:

- a quay beside the inlet, with the gravel inlet path on the right and a low wall toward the water;
- the chart table with the inlet's chart, a compass and four piles of five story tiles;
- a story panel on two lamp posts beside the path, five places across and five down;
- five reserved windows down the panel's diagonal, each a paper pane in a brass frame;
- three paper shadows waiting behind every window: a ferry, a lantern and a gull;
- a gold marker around the window Five is visiting;
- the sea, a headland and a small lighthouse beyond.

Twenty-Five splits into Twenty and the returning Five. Twenty lays the twenty story tiles around the windows five at a time, Five visits the windows from the top while the Explorer chooses a shadow and the Navigator attaches a sound cue, and the rejoined Twenty-Five reads the panel row by row.

![Twenty-Five from the front, three-quarter and close](twentyfive-studio.jpg)

Twenty-Five is drawn as Twenty beside Five: five columns of five cells, the left four columns white with apricot frames and the right column Five's cyan. The numeral reads 25. The left four columns leave as Twenty, with Twenty's own cells and face, and the right column leaves as Five, with Five's own cells, face and raised glove. This is a first approximation made for the game, not official art. [Authoring](../../../unreal/LoreCoast/SourceArt/Characters/build_twentyfive.py) · [Model](../../../unreal/LoreCoast/SourceArt/Characters/SM_CoastTwentyFive_Panel01.glb) · [Import](../../../unreal/LoreCoast/Content/Python/coast_grid_cast.py)

## In the Mac game

![Twenty and Five at the story panel with the tiles on the chart table, ten tiles laid, twenty tiles around the five windows, a lantern’s shadow in the second window, all five windows dressed, and Twenty-Five reading the finished panel](twentyfive-panel-frames.jpg)

[Watch the mission with the game’s sound](twentyfive-panel.mp4).

- **The tiles:** each lot is a pile of five on the chart table, one tile for every row of the panel. A lot flies to the panel one tile after another with five clicks, and Twenty hops: 5, 10, 15, 20. Every tile carries its row's colour along the foot and a sun that moves one step across the row, so each row reads as a strip of the story. The twentieth tile settles the panel with a lower note.
- **The windows:** they open only when all twenty tiles are laid. The gold marker frames the window Five is visiting. A chosen shadow slides in behind the paper and the window glows. The cue hangs in the window's corner in the colour of its sound, and it sounds once when it is attached. A rest is a cue too: its token stays dark and silent.
- **The cues:** the five cues are the five slots of Nine's kept harbor phrase, one for each window, read from Nine's own save. With no kept phrase the windows use a fixed phrase (knock, rest, slap, rest, reply). The reading line names the cue that belongs to Five's window before it is attached.
- **The reading:** rejoined around a finished panel, Twenty-Five bobs once for every row. The row's tiles and its window light up, and the window gives its cue, with a chime after the fifth. The two post lamps stay lit from then on, and the panel can be played again.
- **Editing later:** split again, Five can walk back to any window. The Explorer changes a shadow without touching its cue. The Navigator's button offers a new cue only when Nine's kept phrase has changed since, and attaching it leaves the shadow alone.

The rules are an engine-free header with its own tests ([rules](../../../unreal/LoreCoast/Source/LoreCoast/CoastTwentyFivePuzzle.h), [tests](../../../unreal/LoreCoast/Tests/CoastTwentyFivePuzzleTests.cpp)):

- Whole, Twenty-Five has no free hands: tiles, shadows and cues all need the split.
- Twenty lays one lot of five at a time, one tile in every row, in the row's next place that is not its window.
- A lot can be taken back only while every window is still empty.
- A window is dressed only when all twenty tiles surround it, and it is finished when it has both a shadow and a cue.
- Five visits the windows in order from the top, and the choice that finishes a window sends her on to the next.
- A finished window's shadow can be changed at any time. Its cue can be attached again only when the offered phrase differs from the kept one.
- Only the whole Twenty-Five plays the panel. The mission is complete once it has: 20 tiles + 5 windows = 25 places.

The tests walk all 22518 reachable save states, and 45036 when either of two offered phrases may arrive between visits. Their last line:

```
Twenty-Five story panel: 20 + 5 cells, four lots of five tiles around five windows, shadows and cues kept apart, 22518 save states (45036 with either offered phrase) passed.
```

The public review (`… -LoreCoastChapter=25 -LoreCoastTwentyFiveReview`) starts at the inlet chart table with every earlier chapter complete:

1. It checks that the whole Twenty-Five can neither lay a tile, choose a shadow nor play the panel, then splits Twenty-Five.
2. It lays five, ten, fifteen and twenty tiles, and checks before each lot that no window can be dressed yet.
3. Before the first shadow it checks that Five cannot skip the empty window and that the last lot could still be taken back. After the first shadow it checks that the tiles now stay.
4. It dresses the five windows from the top (ferry, lantern, gull, lantern, ferry), each with its cue, and checks before every choice that Five stands at the first unfinished window.
5. It checks that the panel cannot be played while split, rejoins Twenty-Five, waits while the panel is read, and reopens the table from its save.

Before every step it checks that all twenty-five cells are in distinct places, that every window shows exactly the shadow and the cue the rules hold, that every tile is on the panel exactly when its lot is laid and otherwise on the chart table, that the laid tiles and the five windows fill distinct places of the panel, and that the gold marker shows only on Five's window. After the reopen it checks the same again.

Built in the Mac editor and run by its scripted review on 12-06, twice: on the desktop renderer and on the Mac’s mobile renderer, each time from a save in which every earlier chapter is complete. Both runs ended with `Twenty-Five panel review completed beats=16 tiles=20 windows=5 filled=25 played=1 completeArt=1 reopened`. Nobody has played this mission by hand yet, and it has not run on an iPad: touch, frame times and thermals have not been measured.

**Departures from the roster, for cloud and the owner:**

- The player does not accompany Twenty-Five as a sibling. There is no sibling switch: the Explorer's and the Navigator's buttons are labelled and sit side by side.
- The windows are fixed on the diagonal, so every lot is one tile for each row. The player does not choose where a tile goes.
- The Explorer picks a shadow directly from three (ferry, lantern, gull). There is no drawing and no cycling.
- The Navigator does not pick the cues: they are the five slots of Nine's kept harbor phrase, in order. A rest in that phrase is a quiet window.
- The panel is mounted on its posts in this set only. It is not yet shown beside the inlet path in the map room or anywhere else.
- "Each sibling can later edit their contribution" is kept as two separate records in one save: changing a shadow never touches a cue, and attaching a cue never touches a shadow.
- The review has sixteen beats, two more than the brief's aim, because every window takes two choices.

**Open for review:**

- Twenty-Five's layout (Five as the right column, not stacked on top).
- Whether the three shadows read at this size: each is a few dark boxes about 13 cm across behind a 21 cm pane.
- Whether the tiles' flight from the chart table to the panel reads well. It is written to pass in front of Five.
- Whether a rest should look different from a window that has no cue yet (today: a dark token against no token).
