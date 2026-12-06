# One step past the old map

Main mission 21 from the [mission roster](../../../tools/cast_review/missions-01-50.json). Once Twenty has walked the garden trail, the map room opens the garden overlook:

- a terrace with a surveyed path of twenty pegs, every fifth one taller with a brass cap;
- the old survey ribbon on its reel at the path's start;
- a hedge to the north of the path's end and the overlook rail to the east;
- stepping stones leading south to the inlet;
- a compass set in the terrace, its red arm pointing north;
- a chart table with the old map's twenty marks;
- the Navigator's recorder on the rail, and the sea beyond.

Twenty-One splits into Twenty and One. Twenty stretches the ribbon along the path, One finds the step beyond its end, the bend is traced on the chart, and Twenty-One walks the measured route.

![Twenty-One from the front, three-quarter and close](twentyone-studio.jpg)

Twenty-One is drawn as Twenty with One on its corner: twenty white cells with apricot frames in four columns of five, and one of One's red cells above the first column. The numeral reads 21. The twenty leave as Twenty, with Twenty's own cells and face, and the last cell leaves as One, with One's cell and face. This is a first approximation made for the game, not official art. [Authoring](../../../unreal/LoreCoast/SourceArt/Characters/build_twentyone.py) · [Model](../../../unreal/LoreCoast/SourceArt/Characters/SM_CoastTwentyOne_Overlook01.glb) · [Import](../../../unreal/LoreCoast/Content/Python/coast_grid_cast.py)

## In the Mac game

![Twenty-One on the overlook, Twenty stretching the ribbon in fives, One at the ribbon's end, the closed ways, the flag at mark twenty-one, the bend on the chart and Twenty-One walking the route](twentyone-overlook-frames.jpg)

[Watch the mission with the game's sound](twentyone-overlook.mp4).

- **The ribbon:** each stretch unrolls five marks from the reel with five ticks, and the measured pegs glow: 5, 10, 15, 20. The ribbon ends exactly where the old map ends.
- **The step beyond:** One tries a way and comes back from the hedge or the rail. To the south One steps onto the stone, plants a flag at mark 21, and the recorder's lamp turns green as it keeps the overlook's wind.
- **The chart:** the old map's marks sit in four fives with north at the top. A wrong trace flashes red and is refused. The right one adds the bend in gold, and the Explorer's paper-route fold appears on the table.
- **The walk:** rejoined, Twenty-One walks the pegs with one tick a mark and a firmer step on every fifth, then takes the one step south, with a chime on the twenty-first.

The rules are an engine-free header with its own tests ([rules](../../../unreal/LoreCoast/Source/LoreCoast/CoastTwentyOnePuzzle.h), [tests](../../../unreal/LoreCoast/Tests/CoastTwentyOnePuzzleTests.cpp)):

- The ribbon needs Twenty to hold it.
- One walks only a fully laid ribbon, and each closed way can be tried once.
- The ribbon stays down once One has explored beyond it.
- The chart takes only the way the ground goes, and only after the flag is planted.
- Only Twenty-One, rejoined, walks the route.

The tests walk all 200 reachable save states. The search found one fault while the rules were being written: the ribbon could be rewound after One had tried a way, which left a save the loader refused.

The public review (`… -LoreCoastTwentyReview -LoreCoastTwentyOneReview`) continues from Twenty's garden in a fresh save:

1. It splits Twenty-One and checks that the ribbon will not unroll without Twenty.
2. It stretches the ribbon to five, ten, fifteen and twenty marks, and checks that One cannot walk it before it is laid.
3. It sends One to the end, tries east and north, and checks that the chart cannot be traced yet.
4. It steps south, tries a wrong trace (east) and checks that it is refused, then traces south.
5. It rejoins Twenty-One, walks the route and reopens the overlook from its save.

Before every step it checks that all twenty-one cells are in distinct places, that the ribbon shows its lengths, that the flag and the chart's bend match the rules, and that One stands on the new stone once it is marked. All fourteen beats and the reopen passed on the first fresh-save run on desktop Metal, from the dock through every chapter, on this build. The Mac mobile renderer has not been run for this mission.

**Departures from the roster, for cloud and the owner:**

- The player does not accompany Twenty-One as a sibling. There is no sibling switch.
- The bend is fixed (south, toward the inlet). It is found on the ground and then traced on the chart by compass direction.
- The shared map is this chart table. It is not yet the map room's own chart.
- The Explorer's paper-route fold and the Navigator's wind recording are shown as props. They are not yet kept items.

**Open for review:**

- Twenty-One's layout (One on Twenty's corner).
- Whether the chart should be turned, so that reading it against the ground takes more thought.
- Whether the bend should differ from save to save.

Touch, frame times and thermals on a physical iPad have not been measured for this mission.
