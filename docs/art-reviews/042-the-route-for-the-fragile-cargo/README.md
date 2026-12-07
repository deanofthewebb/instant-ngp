# The route for the fragile cargo

Main mission 42 from the [mission roster](../../../tools/cast_review/missions-01-50.json). Once the main mission before it is complete, the map room opens the festival-cart depot:

- a gravel yard in front of the depot shed, with the hills the roads go around behind it;
- the depot pad in the middle of the front, where the paper screen and the sound cart wait on their carts;
- the west road to the left and the east road to the right, each with twenty-one marker posts on three boards of seven;
- a gate on every board, with its width shown as a row of planks, and a post with a pennant at each road's end;
- the arrival mat in front of the shed;
- the atlas board over the shed door.

Forty-Two splits into two Twenty-Ones. Each scouts one road seven markers at a time and finds its bumps and its gates. The paper screen takes the smoother road and the sound cart the wider one, both are steered to the pavilion, and Forty-Two rejoins on the arrival mat.

![Forty-Two from the front, three-quarter and close](fortytwo-studio.jpg)

Forty-Two is drawn as forty and two, row by row from the floor: forty white cells with green frames, the Forties' colour, and then two cells in Two's apricot, which end the top row. It stands seven columns wide and six tall, and the numeral reads 42. When it splits, the cells regroup into two Twenty-Ones, each with Twenty-One's own cells and face:

- the left four columns of the lower five rows are the west scout's twenty;
- the other three columns keep their places as the east scout's second, third and fourth columns, and the top row's five white cells come down as its first column;
- the two apricot ones part, one to each scout, and become the two Twenty-Ones' ones.

This is a first approximation made for the game, not official art. [Authoring](../../../unreal/LoreCoast/SourceArt/Characters/build_fortytwo.py) · [Model](../../../unreal/LoreCoast/SourceArt/Characters/SM_CoastFortyTwo_Routes01.glb) · [Import](../../../unreal/LoreCoast/Content/Python/coast_grid_cast.py)

## In the Mac game

![Two Twenty-Ones at the cart depot, the west road scouted to its twenty-first marker, the paper screen refused on the east road, the sound cart refused on the west road, the paper screen arriving at the pavilion, and Forty-Two rejoined on the arrival mat](fortytwo-routes-frames.jpg)

[Watch the mission with the game’s sound](fortytwo-routes.mp4).

- **The cast:** at the depot the cast stands at seven tenths of the usual toy size, so that Forty-Two, 106 cm wide, and a Twenty-One at each road's end stay in frame.
- **Scouting:** each press sends a scout seven markers along its road in seven small steps. The seven lamps light one by one with a step sound, a bump shows with a knock, and the board's gate appears with its planks. The line of numbers under the hint keeps count: bumps so far and the narrowest gate so far.
- **The two roads:** the west road has 2 bumps and gates of 5, 3 and 4 planks, so it narrows to 3. The east road has 5 bumps and gates of 6, 5 and 6 planks, so it narrows to 5.
- **The choice:** each cart shows its width in planks along its deck: 2 for the paper screen and 4 for the sound cart. The paper screen is fragile and takes the road with fewer bumps. The sound cart takes the road it fits through. A road that does not suit is refused with two soft low notes, a red pointer over the road's first bump or its narrowest gate, and a hint that names both roads' numbers. Nothing is lost.
- **Steering:** each press rolls a cart seven markers, with a click a marker and a knock over each bump. There is no timer, and the two carts can be steered in any order. A gold pennant rises at the road's end when its cart arrives.
- **The atlas board:** the board over the shed door shows the paper screen on its west half and the sound cart's horn on its east half once each has its road, and keeps them.
- **The arrival mat:** the mat glows while both carts are in and Forty-Two is still apart, and turns gold when Forty-Two rejoins on it.

The rules are an engine-free header with its own tests ([rules](../../../unreal/LoreCoast/Source/LoreCoast/CoastFortyTwoPuzzle.h), [tests](../../../unreal/LoreCoast/Tests/CoastFortyTwoPuzzleTests.cpp)):

- Only the two Twenty-Ones scout, each its own road, seven markers at a time.
- A cargo is offered a road only when both roads are scouted to the end.
- The paper screen takes only the road with fewer bumps, and the sound cart only a road whose narrowest gate is at least as wide as the cart. A refused offer changes nothing that is saved.
- A cargo keeps the road it was given, and moves only along it.
- Forty-Two arrives only by rejoining after both carts are delivered, and stays arrived.

The tests walk all 172 reachable states, which are 162 different saves (a refused offer is part of the state and not of the save). They check that all forty-two cells are used once by the two Twenty-Ones, that the loader accepts exactly those saves and no other record, and that the steps the game uses to write a complete save for a later review are accepted and finish the mission. The loader check found nothing; the first run of the tests found a bump placed under a gate, which was moved.

The public review (`… -LoreCoastChapter=42 -LoreCoastFortyTwoReview`) starts at the cart depot with every earlier chapter complete:

1. It checks that a road cannot be scouted while Forty-Two is whole, then splits Forty-Two.
2. It scouts the west road to seven, fourteen and twenty-one markers, and checks that no cargo can be offered a road yet.
3. It scouts the east road to twenty-one markers.
4. It offers the paper screen the east road and checks that the offer is refused, then gives it the west road.
5. It offers the sound cart the west road and checks that the offer is refused, then gives it the east road.
6. It steers the paper screen and then the sound cart to the pavilion, seven markers a press.
7. It rejoins Forty-Two on the arrival mat and reopens the depot from its save.

Before every step it checks that all forty-two cells are in distinct places, that each road shows exactly the markers, bumps and gates its scout has counted, that each scout and each cart stands where its count says, and that the pennants, the atlas board and the pointer match the rules.

Built in the Mac editor and run by its scripted review on 12-06, twice: on the desktop renderer and on the Mac’s mobile renderer, each time from a save in which every earlier chapter is complete. Both runs ended with `Forty-Two routes review completed beats=18 scouted=21,21 roads=0,1 moved=21,21 arrived=1 completeArt=1 reopened`. Nobody has played this mission by hand yet, and it has not run on an iPad: touch, frame times and thermals have not been measured.

**Departures from the roster, for cloud and the owner:**

- The player does not steer a cart along a drawn route. Steering is a press for every seven markers, and the cart rolls along its road by itself.
- The two roads and their numbers are fixed, so each cargo has exactly one right road. They do not differ from save to save.
- Scouting and steering only go forward and cannot be taken back. A wrong road is refused instead, so nothing needs undoing.
- The shared atlas is the board over the depot's shed door. It is not yet the map room's own chart.
- Both roads end at the edges of the set, where the pavilion is not shown. The arrival mat is in front of the depot shed.
- The two Twenty-Ones are not contiguous blocks of Forty-Two's standing shape: the cells regroup, as the assignment allows.
- There is no sibling switch. The Explorer's buttons work the paper screen and the Navigator's the sound cart.
- The review has eighteen beats, more than the nine to fourteen asked for.

**Open for review:**

- Forty-Two's layout (seven columns of six with the two ones ending the top row) and the regrouping into two Twenty-Ones.
- Whether the plank counts on the gates and the carts can be read at iPad size, or need numerals.
- Whether the roads' numbers should differ from save to save.
- Whether the pavilion from mission 40 should stand at the roads' ends.
