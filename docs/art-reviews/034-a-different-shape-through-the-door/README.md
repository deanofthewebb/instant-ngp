# A different shape through the door

Main mission 24 from the [mission roster](../../../tools/cast_review/missions-01-50.json), in chapter 3. When the main mission before it is complete, the map room opens the workshop doors:

- a workshop with a board floor and a clear turning mat in the middle;
- a wide hatch in the back wall, 6 cells wide and 4 tall, and a tall door, 3 wide and 8 tall;
- on each door's frame, one pale mark for every cell it lets through, across its head and up one side;
- a striped bar across each door on the lane side, and a lamp over each door that turns from red to green when its bar is up;
- a side passage between the doors, 2 cells wide;
- a display trolley, a low deck on four casters that grows as wide as the outline it carries;
- a board beside each door that shows the outline that fits, once the trolley has been through;
- behind the wall the paved delivery lane, and beyond its kerb the inlet.

Twenty-Four splits into two Twelves. Each Twelve takes the side passage and lifts one bar from the lane side. Rejoined on the trolley, Twenty-Four rearranges the same twenty-four cells and tries the doors: four outlines, and one fits each door.

![Twenty-Four from the front, three-quarter and close](twentyfour-studio.jpg)

Twenty-Four is drawn as Twenty with Four on top: four columns of six, twenty white cells with apricot frames counted in rows from the floor, and Four's four green cells along the top row. The eyes sit on the green row with the smile just below, and the numeral reads 24. The left two columns and the right two each leave as one Twelve, using Twelve's own cells and face from the crane. Whole, the cells also fly from their standing places into three other rectangles: 6 by 4, 3 by 8 and 8 by 3. The face shows only in the standing outline, 4 by 6. In this mission the friends stand at 85 hundredths of the crew's scale, so that the 8-tall and the 8-wide outline stay in frame. This is a first approximation made for the game, not official art. [Authoring](../../../unreal/LoreCoast/SourceArt/Characters/build_twentyfour.py) · [Model](../../../unreal/LoreCoast/SourceArt/Characters/SM_CoastTwentyFour_Trolley01.glb) · [Import](../../../unreal/LoreCoast/Content/Python/coast_grid_cast.py)

## In the Mac game

![A Twelve back from lifting the wide hatch’s bar, Twenty-Four refused at the wide hatch for standing too tall, the cells laid six wide and four tall after passing the hatch, the same outline refused at the tall door, the cells stacked three wide and eight tall after passing the tall door, and the eight-wide outline refused at the hatch](twentyfour-trolley-frames.jpg)

[Watch the mission with the game’s sound](twentyfour-trolley.mp4).

- **The side passage:** whole, Twenty-Four is 4 wide in every outline it can stand in, and the passage is 2 wide. A Twelve is 2 wide and 6 tall. Each press sends one Twelve from its place beside the mat through the passage and along the lane to the back of a door, where it lifts the bar and walks back. The bar rises behind the opening, and the lamp over the door turns green. The two Twelves can go in either order.
- **The outlines:** on the turning mat each press sends the cells hopping into another rectangle: 4 by 6, 6 by 4, 3 by 8 or 8 by 3. The cells keep their counting order from the floor up, and the trolley's deck stretches or shrinks to carry them. The panel reads the outline as a product, for example 6 × 4 = 24, beside each door's width and height.
- **The doors:** the trolley rolls from the mat to a door. An outline that fits in width and in height goes through to the lane, a chime rings the first time, and the door's board fills with twenty-four small cells in that outline. An outline that does not fit stops at the frame, knocks twice and rolls back to the mat. The hint then names the two numbers that did not agree, for example that the trolley is 6 tall and the wide hatch is only 4 tall. Nothing is lost, and there is no timer.

The rules are an engine-free header with its own tests ([rules](../../../unreal/LoreCoast/Source/LoreCoast/CoastTwentyFourPuzzle.h), [tests](../../../unreal/LoreCoast/Tests/CoastTwentyFourPuzzleTests.cpp)):

- A bar is lifted only by a Twelve, and either bar can be lifted first.
- A barred door cannot be tried. With one bar up, that door can be tried before the other bar is lifted.
- Whole, Twenty-Four can always rearrange. All four outlines hold twenty-four cells, and none is as narrow as the passage.
- An outline passes a door only if it fits in width and in height. Exactly one outline fits each door: 6 by 4 fits the wide hatch and 3 by 8 fits the tall door. Standing 4 by 6 fits neither.
- A try that does not fit changes nothing that is saved. A template, once kept, stays kept.
- Twenty-Four can split or rejoin in every state, and rejoins standing 4 wide and 6 tall.
- From every state both templates can still be earned.

The tests walk all 90 reachable save states and check that the loader accepts exactly those records and no other. They also check that the steps the game uses to write a complete save for a later review are accepted and finish the mission.

The public review (`… -LoreCoastChapter=24 -LoreCoastTwentyFourReview`) starts at the workshop doors with every earlier chapter complete:

1. It checks that no door can be tried and no bar lifted while Twenty-Four is whole, then splits Twenty-Four.
2. It sends a Twelve through the passage to the wide hatch, checks that only that bar is up, and sends the other Twelve to the tall door.
3. It rejoins Twenty-Four and tries the wide hatch standing 4 wide and 6 tall. The try must be refused as too tall.
4. It lays the cells 6 wide and 4 tall and passes the wide hatch. The hatch's template must be kept.
5. It tries the tall door with the same outline. The try must be refused as too wide.
6. It stacks the cells 3 wide and 8 tall and passes the tall door. Both templates must be kept.
7. It stretches the cells 8 wide and 3 tall and tries the wide hatch, which must refuse it as too wide.
8. It stands Twenty-Four 4 wide and 6 tall again and reopens the workshop from its save.

Before every step it checks that all twenty-four cells are in distinct places, that they stand in the columns and rows of the outline the rules give, or as two Twelves beside the mat, that the trolley is on its mat, that each bar is up or down as its door says, that a template shows only for a door the trolley has passed, and that the face shows only in the standing outline.

Built in the Mac editor and run by its scripted review on 12-06, twice: on the desktop renderer and on the Mac’s mobile renderer, each time from a save in which every earlier chapter is complete. Both runs ended with `Twenty-Four trolley review completed beats=13 bars=11 templates=11 outline=4x6 completeArt=1 reopened`. Nobody has played this mission by hand yet, and it has not run on an iPad: touch, frame times and thermals have not been measured.

**Departures from the roster, for cloud and the owner:**

- The roster names two footprints, three by eight and four by six. Here the turning mat offers four outlines of the same twenty-four cells, and the two that are kept as templates are 6 by 4 for the wide hatch and 3 by 8 for the tall door. Standing 4 by 6 is the outline Twenty-Four arrives in, and it fits neither door.
- An outline is a width and a height in the plane of the door, not a footprint on the floor. The trolley's display is Twenty-Four's own cells standing as a wall.
- In the roster the split is another way through. Here it has its own job: both doors are barred from the lane, and only a Twelve fits the side passage to lift a bar.
- The trolley comes back to the turning mat after each door, so that every outline can be tried at every door again. The delivery passage to the inlet is the lane behind the wall. It is not yet a route in the wider world.
- The portable exhibit's paper props wait on the workshop shelves and are not carried on the trolley.
- There are no sibling roles in this mission.

**Open for review:**

- Twenty-Four's colours and layout (Twenty with Four on top, four by six).
- Whether the rearranged outlines should have a face. Now only the standing outline has one.
- The side passage stands behind Twenty-Four until the split, when the Twelves step aside.
- Whether a refused try should also light the mark on the frame that the outline goes past.
- The reduced scale of the friends in this mission.
