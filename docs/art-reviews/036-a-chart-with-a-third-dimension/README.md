# A chart with a third dimension

Main mission 27 from the [mission roster](../../../tools/cast_review/missions-01-50.json), in chapter 4. When the main mission before it is complete, the map room opens the chart table:

- a chart table with a slate base, where the inlet model is built;
- three low stands, each holding one layer of the model: nine cells on a tray, three by three, every cell land, water or path;
- a wall chart behind the table that shows the model from above, nine tiles and never more;
- three lamps beside the chart that count the layers on the model, each in its tray's colour.

Twenty-Seven splits into Eighteen and Nine, and Eighteen into two Nines: 9 + 9 + 9 = 27. Each Nine lifts its own layer to be looked at, and the layers slide onto the model one at a time. Rejoined, Twenty-Seven reverses the stack, and the seabed's low route comes to the top.

![Twenty-Seven from the front, three-quarter and close](twentyseven-studio.jpg)

Twenty-Seven is drawn as Twenty with Seven on top: three columns of nine, twenty white cells with apricot frames counted in rows from the floor, and Seven's seven rainbow cells above them, from red to violet. The face sits on the rainbow rows, and the numeral reads 27. The upper three rows leave as Nine and the lower six as Eighteen. Eighteen's halves then leave as two more Nines. The parts use Eighteen's and Nine's own cells and faces from the lock bridge and the listening bench. In this mission the friends stand at seven tenths of the crew's scale, so that nine rows fit the frame. This is a first approximation made for the game, not official art. [Authoring](../../../unreal/LoreCoast/SourceArt/Characters/build_twentyseven.py) · [Model](../../../unreal/LoreCoast/SourceArt/Characters/SM_CoastTwentySeven_Model01.glb) · [Import](../../../unreal/LoreCoast/Content/Python/coast_grid_cast.py)

## In the Mac game

![Eighteen and Nine beside the three loose layers, a Nine lifting the seabed layer, two layers on the model with the chart showing only the top nine, the cube of twenty-seven cells, Twenty-Seven beside the reversed stack with the low route lit on the chart, and the chart table reopened from its save](twentyseven-model-frames.jpg)

[Watch the mission with the game’s sound](twentyseven-model.mp4).

- **The layers:** the seabed is six cells of water and a path of three from bank to bank. The shore has land at its four corners and five cells of water. The hilltops are two banks of three land cells with a channel of three between them. Brass studs on each tray's front edge count the layer: one, two, three. A Nine lifts its layer and tips it toward the camera, and only a layer that has been looked at can go onto the model.
- **The model:** layers go on in any order, and only the top one pulls off. Three layers make a cube three cells wide, three deep and three high: twenty-seven cells and no more. The wall chart shows the top nine. The panel counts the layers looked at, the cells on the model, and how many lie beneath the top view.
- **The reverse:** Twenty-Seven, rejoined, turns the stack over. The bottom layer draws out to the left and climbs to the top, the top layer draws out to the right and comes down, and the middle layer stays. When the seabed comes to the top, its three path cells light on the chart and on the model.

The rules are an engine-free header with its own tests ([rules](../../../unreal/LoreCoast/Source/LoreCoast/CoastTwentySevenPuzzle.h), [tests](../../../unreal/LoreCoast/Tests/CoastTwentySevenPuzzleTests.cpp)):

- A layer needs its own Nine, and it is looked at before it goes on.
- Layers stack in any order. Only the top layer pulls off, so every model can be taken apart again.
- From above only the top layer shows: nine cells at most, with nine or eighteen beneath.
- Only Twenty-Seven, rejoined, reverses the stack, and only a whole cube.
- Reversing swaps the top and the bottom. A seabed built in at the bottom is found by one reverse. A seabed in the middle is never found that way, and the hint says to stack the layers in another order.
- The route counts as found only when a reverse brings it to the top.

The tests walk all 504 reachable save states. They also replay the review's thirteen beats and the save that starts a later chapter's review.

The public review (`… -LoreCoastChapter=27 -LoreCoastTwentySevenReview`) starts at the chart table with every earlier chapter complete:

1. It splits Twenty-Seven into Eighteen and Nine, then Eighteen into two Nines, and checks that a layer cannot go on before it has been looked at.
2. It lifts the seabed and slides it on. The chart must show its three path cells.
3. It lifts the shore and slides it on. The chart must show no path: the route lies beneath the top view.
4. It checks that the buried seabed cannot be moved, pulls the shore off again, sees the path return, and slides the shore back.
5. It lifts the hilltops and slides them on, and checks that two layers did not count as a cube.
6. It checks that the cube will not turn for three Nines or for Eighteen and Nine, and rejoins Twenty-Seven.
7. It reverses the stack and reopens the chart table from its save.

Before every step it checks that all twenty-seven cells are in distinct places, that one, two or three faces stand on the floor as the split says, that each layer lies where the rules put it, and that the chart's nine tiles show the top layer and nothing from beneath.

Built in the Mac editor and run by its scripted review on 12-06, twice: on the desktop renderer and on the Mac’s mobile renderer, each time from a save in which every earlier chapter is complete. Both runs ended with `Twenty-Seven model review completed beats=13 parts=1 layers=3 seen=7 assembled=1 revealed=1 completeArt=1 reopened`. Nobody has played this mission by hand yet, and it has not run on an iPad: touch, frame times and thermals have not been measured.

**Departures from the roster, for cloud and the owner:**

- A layer goes onto the top of the model in an arc from its stand. It does not slide in from the side.
- Looking at a layer is required, not optional: an unseen layer is refused with a hint.
- "Reverse the layers" swaps the top and the bottom, and the middle layer stays. The player chooses the order of the layers, so the route is found only if the seabed was built in at the bottom. A model with the seabed on top needs two reverses.
- The explorable model is the chart table's own saved model, which can be pulled apart and looked at again. The lower path is not yet a route in the wider world.
- There are no sibling roles in this mission.

**Open for review:**

- Twenty-Seven's colours and layout (Twenty with Seven on top, three by nine).
- The three layers' patterns, and whether the brass studs are enough to tell the layers apart.
- Whether the lamps beside the chart say too much about what lies beneath.
- The reduced scale of the friends in this mission.
