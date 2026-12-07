# The path out of the paper forest

Main mission 45 from the [mission roster](../../../tools/cast_review/missions-01-50.json), in chapter 5, "Festival Rehearsal and Moon Deck". Once the main mission before it is complete, the map room opens the folded-map garden:

- a paved terrace one step above the lawn, where Forty-Five stands, with a station mat at each side: Thirty-Six's long map press on the left and Nine's place at the window cord on the right, each with a lamp and a brass cable to the map table;
- a map table on the lawn, leaning toward the camera, with the garden gate on its near margin and the Moon Deck gate on its far margin;
- the trail map: thirty-six squares, six by six, under a frame of nine windows, three rows of three, each with a paper shutter. Folded, it is a tied packet of nine panels;
- the marked trail in red dashes through five of the windows, and rocks, paper trees or a pond in the other four;
- a paper walker with a lantern, who follows the trail a window at a time;
- behind the terrace the paper forest of folded trees, the hedge, and the footpath gate to Moon Deck, shut until the walked route has been compared with the map.

Thirty-Six and Nine have come back to the garden together as Forty-Five. Their map springs shut unless somebody holds it flat, so Forty-Five splits again: Thirty-Six holds the map flat, and Nine opens the nine windows a row of three at a time. The walker follows the marked trail one step at a time from the garden gate to the Moon Deck gate. Rejoined, Forty-Five compares the walked route with the opened map, and the footpath gate opens.

![Forty-Five from the front, three-quarter and close](fortyfive-studio.jpg)

Forty-Five is drawn as Forty with Five on top: five columns of nine, forty white cells with green frames counted in rows from the floor, and five of Five's cyan cells along the top row. The eyes look out of the cyan row, the smile sits just below it, and the numeral reads 45. The left four columns, four nines, leave as Thirty-Six and regroup six by six, using Thirty-Six's own cells and face from the festival pavilion. The right column of nine leaves as Nine and regroups three by three, using Nine's own cells and face from the listening bench. This is a first approximation made for the game, not official art. [Authoring](../../../unreal/LoreCoast/SourceArt/Characters/build_fortyfive.py) · [Model](../../../unreal/LoreCoast/SourceArt/Characters/SM_CoastFortyFive_Forest01.glb) · [Import](../../../unreal/LoreCoast/Content/Python/coast_grid_cast.py)

## In the Mac game

![Thirty-Six and Nine beside the folded trail map, the map held flat under nine closed windows, the first row of windows open with the trail in two of them, a step onto a window without the trail not taken, all nine windows open with the walker on the trail, and Forty-Five holding the opened map beside the open footpath gate](fortyfive-forest-frames.jpg)

[Watch the mission with the game’s sound](fortyfive-forest.mp4).

- **The map and its press:** with Thirty-Six on the press the packet unfolds into the flat map, and the press's lamp turns green. When Thirty-Six steps off, or Forty-Five rejoins early, the map folds shut again. Nothing is lost: the opened windows and the walker's place are kept for the next time the map lies flat.
- **The windows:** with the map flat and Nine at the cord, each press rolls back the shutters of the next row of three, one after another, from the garden side: 3, 6, 9. Each window covers four of the map's squares, 9 × 4 = 36. An open window shows whether the trail crosses it. The first row shows the trail in two windows and rocks in the third, the second row paper trees and then the trail in two, and the third row a pond, more trees and the trail's last window: five with the trail and four without.
- **The walker:** the arrow keys, or W, D, S and A, or the four buttons step the walker north, east, south or west. North is up the map, away from the player. A step is taken onto the trail's next window once that window is open, or back along the trail. Any other step is not taken: the walker leans toward the way that was tried and comes back, a soft double knock sounds, and the panel says why (the window is still closed, no trail crosses it, or the way leads off the map). The dashes of every step taken turn gold. The way through is north, east, north, east, north and north again, out through the Moon Deck gate.
- **The comparison:** rejoined with all nine windows open and the route walked end to end, Forty-Five keeps the map open in its own hands. Both station lamps turn gold, the footpath gate behind the terrace swings open and the footpath beyond it glows. The panel's reading line shows 9 windows × 4 squares = 36 squares, and 5 trail windows + 4 without = 9.

The rules are an engine-free header with its own tests ([rules](../../../unreal/LoreCoast/Source/LoreCoast/CoastFortyFivePuzzle.h), [tests](../../../unreal/LoreCoast/Tests/CoastFortyFivePuzzleTests.cpp)):

- Whole, Forty-Five can neither hold the map, nor open a window, nor walk.
- The map lies open only while Thirty-Six holds it flat, and a window opens only with Nine at the cord as well. Either can be sent first, and either can step away again.
- The windows open a row at a time from the garden side and stay open. The trail shows in two windows of the first row, two of the second and one of the third.
- A step is taken only onto the trail's next window, when that window is open, or back along the trail. Every other step changes nothing in the save, and the rules give its reason: a closed window, a window without the trail, or the edge of the map.
- No two trail windows touch unless they are neighbours on the route, so the trail cannot be cut short.
- The walker passes the Moon Deck gate only once all nine windows are open.
- Rejoining early compares nothing. Rejoining with every window open and the route walked compares the route with the map, and the comparison is kept from then on.
- Forty-five cells are accounted for across the split: Thirty-Six takes four whole columns and Nine the fifth, each in counting order.

The tests walk all 228 reachable save states.

The public review (`… -LoreCoastChapter=45 -LoreCoastFortyFiveReview`) starts in the garden with every earlier chapter complete. It has fourteen beats and a reopen:

1. It checks that the map table does nothing for a whole Forty-Five, then splits Forty-Five.
2. It checks that the walker cannot set off across a folded map, and sends Thirty-Six to hold the map flat.
3. It checks that no window opens without Nine, and sends Nine to the cord.
4. It checks that there is no way on under closed windows, opens the first row, and walks north and east along the trail.
5. It steps east again, onto an open window that the trail does not cross, and checks that the step was not taken and that the rules give that reason.
6. It opens the second row and walks north and east. It checks that the walker cannot pass the closed third row, opens it, and walks north twice, out through the Moon Deck gate.
7. It checks that nothing has been compared yet and rejoins Forty-Five.
8. It reopens the garden from its save and checks the open map and the open footpath gate.

Before every beat it checks that all forty-five cells are in distinct places, that the map lies open or folded as the rules say, that each shutter is rolled back only for an opened row, that the walker stands on its place of the route, and that the footpath gate is open only for a compared map.

Built in the Mac editor and run by its scripted review on 12-06, twice: on the desktop renderer and on the Mac’s mobile renderer, each time from a save in which every earlier chapter is complete. Both runs ended with `Forty-Five forest review completed beats=14 opened=3 step=6 compared=1 completeArt=1 reopened`. Nobody has played this mission by hand yet, and it has not run on an iPad: touch, frame times and thermals have not been measured.

**Departures from the roster, for cloud and the owner:**

- The mission begins with Forty-Five already whole in the garden. "Bring returning Thirty-Six and Nine to the garden and join them" is told in the first hint and not played, because every mission in this build starts with its number standing whole.
- Nine opens the windows a row of three at a time, three presses in all, not one window at a time. An opened window stays open. What closes is the map itself, whenever Thirty-Six lets go.
- The marked path is walked by a paper walker on the map table, as at the lock bridge, not by a sibling. Explorer is not shown, and "Explorer's windowed trail map" is the map the garden keeps.
- There is no compare action. The comparison happens when Forty-Five rejoins with every window open and the route walked.
- The garden-to-Moon-Deck footpath is a gate that opens behind the terrace, and the map room's lasting entry. It is not yet a route in the wider world.
- "Thirty-Six's earlier square-puzzle discovery" appears only as the map's own six-by-six square, the shape Thirty-Six took at the pavilion. Nothing is read from mission 36's save.
- Thirty-Six and Nine are whole columns of Forty-Five's standing shape that regroup into their own squares, so thirty-two white cells and four cyan ones become Thirty-Six. The split does not follow Forty-Five's colours.
- This mission's units are drawn at seven tenths of the crew's toy scale, as at the pavilion, so that Forty-Five, nine cells tall, fits the frame.

**Open for review:**

- Forty-Five's colours and layout (Forty with Five on top, five by nine), and its height in the frame.
- Whether the windows should open one at a time, nine presses, instead of a row at a time.
- Whether the map reads well on an iPad: one window is about a seventeenth of the screen's width, and one square half of that.
- Whether a step that is not taken should lean and knock, as now, or whether the ways that cannot be taken should hide their buttons.
- With the map flat and Nine at the cord nine buttons show at once, so the button bar wraps to two rows.
