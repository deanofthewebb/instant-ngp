# The bridge opens both ways

Main mission 18 from the [mission roster](../../../tools/cast_review/missions-01-50.json), the first of chapter 3. Once Fifteen's exhibit is confirmed, the map room opens the dry demonstration lock between the market and the garden:

- a drained chamber with rungs on its wall and mitre gates at its head;
- a two-leaf bridge, each leaf hinged at its own bank under a lifting frame;
- a winch on each bank with a board of nine marks, three rows of three;
- a brick bank path that leads around the lock head;
- a paper walker with a lantern, who stands for the player.

Eighteen splits into two Nines, one for each winch. The walker lowers the leaf on their own bank, takes the bank path around the lock head and lowers the other. Rejoined, Eighteen raises and lowers the whole bridge.

![Eighteen from the front, three-quarter and close](eighteen-studio.jpg)

Eighteen is drawn as Ten with Eight on top: three columns of six, ten white cells with red frames counted in rows from the floor, and eight of Eight's magenta cells above them. The face sits on the magenta rows, and the numeral reads 18. The lower three rows and the upper three rows each leave as one Nine, using Nine's own cells and face from the listening bench. This is a first approximation made for the game, not official art. [Authoring](../../../unreal/LoreCoast/SourceArt/Characters/build_eighteen.py) · [Model](../../../unreal/LoreCoast/SourceArt/Characters/SM_CoastEighteen_Bridge01.glb) · [Import](../../../unreal/LoreCoast/Content/Python/coast_grid_cast.py)

## In the Mac game

![Eighteen at the lock, a Nine at the market winch, the market leaf coming down, the walk around the lock head, both leaves level, the crossing, the whole bridge raised and lowered](eighteen-lock-frames.jpg)

[Watch the mission with the game's sound](eighteen-lock.mp4).

- **The winches:** each press pays out three marks and lights one row of the board: 3, 6, 9. Nine marks lay a leaf level. The panel shows both winches as 3 × turns and the bridge's total out of 18.
- **The banks:** a leaf moves only from its own bank, with its Nine at the winch. The walker changes banks by the path around the lock head, which never closes, or across the bridge once both leaves are level.
- **The whole bridge:** after the Nines have opened it, Eighteen works both winches at once. The pawls click through all eighteen marks in one run.

The rules are an engine-free header with its own tests ([rules](../../../unreal/LoreCoast/Source/LoreCoast/CoastEighteenPuzzle.h), [tests](../../../unreal/LoreCoast/Tests/CoastEighteenPuzzleTests.cpp)):

- Either bank can be opened first.
- A Nine on the far winch does not move the leaf on this bank.
- The bridge can be crossed only with both leaves level.
- The whole-bridge actions need Eighteen rejoined and a bridge the Nines have opened.
- The bank path is open in every reachable state.

The tests walk all 2,220 reachable save states.

The public review (`… -LoreCoastFifteenReview -LoreCoastEighteenReview`) continues from Fifteen's workbench in a fresh save:

1. It splits Eighteen and checks that a leaf will not move without its Nine.
2. It lowers the market leaf in three turns and checks that half a bridge cannot be crossed.
3. It crews the garden winch and checks that the garden leaf cannot be moved from the market bank.
4. It walks the bank path, lowers the garden leaf and crosses the bridge.
5. It rejoins Eighteen and raises the whole bridge. It checks that the raised bridge cannot be crossed, then walks the bank path anyway.
6. It lowers the whole bridge, crosses back and reopens the lock from its save.

Before every step it checks that all eighteen cells are in distinct places, that each leaf sits at the angle its marks give, that the walker stands on the bank the rules say, and that the bank path is open. All sixteen beats and the reopen passed in three fresh-save runs on desktop Metal while the set was enlarged, the last on this build, from the dock through every chapter. A fourth run on this build passed on the Mac mobile renderer (`--mobile`, feature level ES3_1).

![The mobile renderer: Eighteen at the lock, both leaves level with the Nines at their winches, and the whole bridge raised](mobile-eighteen-frames.jpg)

**Departures from the roster, for cloud and the owner:**

- The player is a paper walker, not a sibling. There is no sibling switch.
- The pedestrian connection between the market and the garden is this lock's bridge and the map room's lasting entry. It is not yet a route in the wider world.

**Open for review:**

- Eighteen's colours and layout (Ten with Eight on top, three by six).
- The walker's look.
- Whether the winches should pay out one mark at a time instead of three.

Touch, frame times and thermals on a physical iPad have not been measured for this mission.
