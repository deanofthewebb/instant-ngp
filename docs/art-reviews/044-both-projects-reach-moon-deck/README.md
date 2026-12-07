# Both projects reach Moon Deck

Main mission 48 from the [mission roster](../../../tools/cast_review/missions-01-50.json), in chapter 5. When the main mission before it is complete, the map room opens the final cart lift below Moon Deck:

- a quay at night, with Moon Deck standing out from a stone terrace and the moon over the water behind it;
- two cart lifts, one at each side of the deck, each with a platform on a rope, a frame with a pulley, and a wheel on the deck's corner post;
- beside each lift a board of twenty-four marks, with a long mark where each turn of that lift's wheel ends;
- the paper-theatre case on a cart on the left platform, and the sound kit on a cart on the right one;
- on the deck, a station for each project: a mat in its colour, rails from the lift, and a lantern;
- a string of lamps along the terrace rail.

Forty-Eight splits into two Twenty-Fours, one for each wheel. The case lift rises six marks a turn and the kit lift eight, so four sixes, or three eights, bring a platform level with the deck. There each project rolls onto its station. With both there, Forty-Eight rejoins.

![Forty-Eight from the front, three-quarter and close](fortyeight-studio.jpg)

Forty-Eight is drawn as Forty with Eight on top: eight columns of six, forty white cells with green frames counted in rows from the floor, and Eight's eight magenta cells along the top row. The eyes sit on the magenta row with the smile just below, and the numeral reads 48. The left four columns and the right four each leave as one Twenty-Four, using Twenty-Four's own cells and face from the workshop doors: twenty white cells with apricot frames under a green top row. In this mission the friends stand at seven tenths of the crew's scale, so that Forty-Eight, eight cells wide, and both lifts stay in frame. This is a first approximation made for the game, not official art. [Authoring](../../../unreal/LoreCoast/SourceArt/Characters/build_fortyeight.py) · [Model](../../../unreal/LoreCoast/SourceArt/Characters/SM_CoastFortyEight_Lift01.glb) · [Import](../../../unreal/LoreCoast/Content/Python/coast_grid_cast.py)

## In the Mac game

![Two Twenty-Fours below Moon Deck between the two cart lifts, the case platform one turn up at six marks, the case still aboard at eighteen of twenty-four marks with the hint naming the marks to go, the paper-theatre case at its station under a lit lantern, both projects at their stations, and Forty-Eight whole on the quay with the terrace lamps lit](fortyeight-lift-frames.jpg)

[Watch the mission with the game’s sound](fortyeight-lift.mp4).

- **The wheels:** each lift has its own wheel, and one friend cannot hold two. A Twenty-Four is sent to each wheel, and a wheel turns only while its own Twenty-Four holds it. Each press is one turn: the pawl clicks once for every mark, the platform rises, and a note sounds a step higher for every turn up. A second button winds the turn back.
- **The marks:** both platforms have twenty-four marks to climb. The case lift's wheel is geared six marks a turn: 6, 12, 18, 24. The kit lift's wheel is geared eight marks a turn: 8, 16, 24. Each board lights the marks its platform has passed, and a pointer on the platform runs up the board. The panel reads both lifts as a product, for example 6 × 3 = 18 of 24 marks, and counts the projects on the deck.
- **Unloading:** a platform unloads only at the top, level with the deck. Tried lower down, the project rocks on the platform with two knocks and stays aboard, and the hint names the mark the platform is at and the marks still to go. At the top the cart rolls along its rails to the station, a chime rings, and the station's lantern lights. Nothing is lost by an early try, and there is no timer.
- **Moon Deck:** the two lifts can be worked in either order, or a turn at a time each. When both projects are at their stations and Forty-Eight rejoins, the string of lamps along the terrace comes on and the moon brightens. The empty platforms can still be wound down and up.

The rules are an engine-free header with its own tests ([rules](../../../unreal/LoreCoast/Source/LoreCoast/CoastFortyEightPuzzle.h), [tests](../../../unreal/LoreCoast/Tests/CoastFortyEightPuzzleTests.cpp)):

- Whole, Forty-Eight cannot hold a wheel. A wheel turns only for the Twenty-Four that holds it, and that does not move the other lift.
- One turn is six marks on the case lift and eight on the kit lift. Four sixes and three eights both make twenty-four, and no platform goes past the deck.
- Every turn up can be wound back, and every turn down can be made again.
- A platform unloads only at twenty-four marks. An early try is refused and changes nothing that is saved.
- A project that has reached its station stays there.
- Moon Deck is reached only when Forty-Eight rejoins with both projects at their stations, and it stays reached.
- Forty-Eight can split or rejoin in every state, and from every state both projects can still reach the deck.

The tests walk all 920 reachable save states and check that the loader accepts exactly those records and no other. The first run found forty records that the loader accepted and play could not reach, and the loader now refuses them. The tests also replay the review's fourteen beats and the steps the game uses to write a complete save for a later review.

The public review (`… -LoreCoastChapter=48 -LoreCoastFortyEightReview`) starts at the lift with every earlier chapter complete:

1. It checks that no wheel can be held or turned while Forty-Eight is whole, then splits Forty-Eight and checks that no wheel turns with nobody holding it.
2. It sends a Twenty-Four to the case wheel and checks that the kit lift cannot be worked from there.
3. It turns the case wheel three times, to six, twelve and eighteen marks.
4. It tries to unload at eighteen marks. The try must be refused, with the case still aboard.
5. It turns the wheel once more, checks that four sixes have reached the deck and that the wheel turns no further, and rolls the case onto its station.
6. It sends the other Twenty-Four to the kit wheel and turns it three times, to eight, sixteen and twenty-four marks.
7. It rolls the sound kit onto its station and checks that Moon Deck does not count as reached yet.
8. It rejoins Forty-Eight and reopens the lift from its save.

Before every step it checks that all forty-eight cells are in distinct places, that they stand eight wide and six tall on the quay, or as two Twenty-Fours each beside the middle or at its own wheel, that each platform stands at the height its marks give and its board has lit that many marks, that each project is on its platform until it is unloaded and at its station afterwards, that one face or two show as the split says, and that the terrace lamps are on only once Moon Deck is reached.

Built in the Mac editor and run by its scripted review on 12-06, twice: on the desktop renderer and on the Mac’s mobile renderer, each time from a save in which every earlier chapter is complete. Both runs ended with `Forty-Eight lift review completed beats=14 marks=24,24 unloaded=11 reached=1 completeArt=1 reopened`. Nobody has played this mission by hand yet, and it has not run on an iPad: touch, frame times and thermals have not been measured.

**Departures from the roster, for cloud and the owner:**

- The two wheels are geared differently: six marks a turn for the case and eight for the kit. The roster says only that each lift wheel is turned, and the first suggestion for this build had six on both.
- The final cart lift is drawn as two lifts side by side, one for each project.
- Unloading can be tried at any height and is refused below the deck. A route counts as clear when its project has left the platform for its station.
- Moon Deck's two project stations are this set's deck. They are not yet places in the wider world, and the first joint rehearsal is not part of this mission.
- There are no sibling roles in this mission, so nobody is led to the rehearsal here.

**Open for review:**

- Forty-Eight's colours and layout (Forty with Eight on top, eight by six).
- The two gears, six and eight, or six on both wheels.
- Whether the early try at unloading helps, or the button should wait until the platform is at the top.
- Whether the night set is bright enough, and the look of the two projects on their carts.
- The reduced scale of the friends in this mission.
