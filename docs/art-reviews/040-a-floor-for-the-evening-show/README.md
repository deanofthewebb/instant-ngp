# A floor for the evening show

Main mission 36 from the [mission roster](../../../tools/cast_review/missions-01-50.json), in chapter 5, "Festival Rehearsal and Moon Deck". Once the main mission before it is complete, the map room opens the festival pavilion at dusk:

- a timber deck with a clear planning mat, ruled into six columns as wide as Thirty-Six's own;
- two brass floor latches, one at each end of the deck, each with a lamp and a cable to a bolt on the planning table;
- a planning table on the lawn, leaning toward the camera, with the pavilion's fixed walls on it: the door and its ramp in the left wall, and the audience steps along the front;
- the floor plan on a turntable: thirty-six positions, six rows of six, carrying a screen, an aisle and a listening bench;
- a paper walker with a lantern, who tries the way in from the door;
- the pavilion's back wall with the show screen and six paper lanterns, dark until the plan is locked.

Thirty-Six splits into two Eighteens, one for each latch, and the plan comes free only while both latches are held at once. Rejoined on the mat, Thirty-Six turns the plan a quarter turn at a time until the screen, the aisle and the bench all fit. The walker tries the route, and then the plan is locked for the show.

![Thirty-Six from the front, three-quarter and close](thirtysix-studio.jpg)

Thirty-Six is drawn as Thirty with Six on top: six columns of six, thirty white cells with yellow frames counted in rows from the floor, and six of Six's indigo cells along the top row. The eyes look out of the indigo row, the smile sits just below it, and the numeral reads 36. The left three columns and the right three columns each leave as one Eighteen, using Eighteen's own cells and face from the lock bridge. This is a first approximation made for the game, not official art. [Authoring](../../../unreal/LoreCoast/SourceArt/Characters/build_thirtysix.py) · [Model](../../../unreal/LoreCoast/SourceArt/Characters/SM_CoastThirtySix_Floor01.glb) · [Import](../../../unreal/LoreCoast/Content/Python/coast_grid_cast.py)

## In the Mac game

![Two Eighteens beside the planning table, both Eighteens on the floor latches with the lamps green, Thirty-Six rejoined with the aisle missing the door, the plan turned until it fits, the walker at the listening bench, and the locked plan with the show screen lit](thirtysix-floor-frames.jpg)

[Watch the mission with the game’s sound](thirtysix-floor.mp4).

- **The latches:** an Eighteen on a latch sinks its pad, turns its lamp amber and draws back that latch's bolt at the side of the plan. One bolt is not enough, and the plan stays put. With both held at once the lamps turn green, both bolts stay back and the plan floats a little above the table. It stays free after the Eighteens step off.
- **The plan:** each press lifts the plan clear of the rails, turns it a quarter turn and sets it down. The door, the ramp and the audience steps belong to the table and never turn. Of the four ways the plan can lie only one fits: the screen faces the steps, the aisle's brass threshold meets the door, and the bench keeps out of the doorway. A turn that does not fit makes one piece glow and fade, and the panel names it: the aisle misses the door by one step (as found), the bench lands in the doorway (one turn on), the screen stands across the door (two turns on). The panel's reading line shows 6 × 6 = 36 positions and the state of the screen, the aisle, the bench and the route.
- **The route and the lock:** on the plan that fits, the walker goes in at the door, along the seven positions of the aisle and up to the bench, and the carpet lights behind them. Turning the plan afterwards forgets the walk. Only a walked plan can be locked. Locking sends both bolts home, turns the lamps gold, and lights the pavilion's show screen and lanterns.

The rules are an engine-free header with its own tests ([rules](../../../unreal/LoreCoast/Source/LoreCoast/CoastThirtySixPuzzle.h), [tests](../../../unreal/LoreCoast/Tests/CoastThirtySixPuzzleTests.cpp)):

- Either latch can be held first, and an Eighteen can step off again.
- One held latch does not free the plan. Both held at once free it for good.
- The plan turns only for Thirty-Six, whole, and only once it is free.
- Exactly one of the four quarter turns fits, and each of the other three names a different piece.
- Only a plan that fits can be walked, a turned plan has not been walked, and only a walked plan can be locked.
- Thirty-six cells are accounted for across the split: each Eighteen takes three whole columns in Eighteen's own order.

The tests walk all 68 reachable save states.

The public review (`… -LoreCoastChapter=36 -LoreCoastThirtySixReview`) starts at the pavilion with every earlier chapter complete. It has eleven beats and a reopen:

1. It checks that neither the plan nor a latch moves before the split, then splits Thirty-Six.
2. It sends an Eighteen to the left latch and checks that one latch does not free the plan.
3. It sends the other Eighteen to the right latch, checks that the plan is free and that it will not turn for two Eighteens, and rejoins Thirty-Six.
4. It turns the plan three times. Before each turn it checks that the plan names the piece the rules give (aisle, bench, screen) and cannot be walked.
5. It turns the plan back and forward again, to show that a turn can be undone.
6. It checks that the fitting plan cannot be locked before its route is walked, walks the route and locks the plan.
7. It reopens the pavilion from its save and checks the turn, the lock and the lit show screen.

Before every beat it checks that all thirty-six cells are in distinct places, that the plan lies at the turn the rules give, that each bolt is where its latch says, that the walker is on the ramp or at the aisle's bench end as the rules say, and that the show screen is lit only for a locked plan.

Built in the Mac editor and run by its scripted review on 12-06, twice: on the desktop renderer and on the Mac’s mobile renderer, each time from a save in which every earlier chapter is complete. Both runs ended with `Thirty-Six floor review completed beats=11 freed=1 turn=3 walked=1 locked=1 completeArt=1 reopened`. Nobody has played this mission by hand yet, and it has not run on an iPad: touch, frame times and thermals have not been measured.

**Departures from the roster, for cloud and the owner:**

- The floor plan is a model on a planning table. The pavilion's own floor is not rebuilt at full size. Locking the plan lights the show screen and the lanterns instead.
- The roster's rotation is a quarter turn at a time, four ways in all, and the three pieces turn together as one plan.
- "The bench must not sit in the aisle" became "the bench must not sit in the doorway". The pieces are fixed to one plan, so they can never overlap each other. What changes with a turn is which piece lands at the door.
- The route is walked by a paper walker, as at the lock bridge, not by a sibling. The siblings' rehearsal from the payoff is not shown.
- The "six-by-six arrangement" is Thirty-Six's own standing shape. Rejoining on the mat is the arrangement, and the plan turns only while Thirty-Six stands there whole.
- This mission's units are drawn at seven tenths of the crew's toy scale, so that Thirty-Six and both Eighteens fit the frame.

**Open for review:**

- Thirty-Six's colours and layout (Thirty with Six on top, six by six).
- Whether the plan reads well on an iPad: one position is about a thirtieth of the screen's width.
- Whether the wrong piece should glow, or whether the player should find it from the panel's reading line alone.
- The found plan fits after three turns forward or one turn back. The review turns forward so that it meets both wrong turns.
