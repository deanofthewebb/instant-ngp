# The little harbor big top

Main mission 30 from the [mission roster](../../../tools/cast_review/missions-01-50.json), in chapter 4. When the main mission before it is complete, the map room opens a small outdoor canopy beside the inlet:

- a timber stage with a step, a painted mark for Thirty and three spots along its front edge;
- a striped canopy in two halves, each hinged along its own eave, with a ridge pole above the gap between them and a brass latch at its front;
- a mast at each front corner with fifteen marks up its face, every fifth one larger, and a handwheel on a stand beside it;
- a roll-up paper screen in its case and a sound tray of five brass cups, waiting on the terrace by the step;
- the inlet on the near side, with a signal buoy and a line of pale studs that marks the sight line from the water to the stage.

Thirty splits into two Fifteens, one for each handwheel. Each turn raises that half of the roof five marks, and the ridge latch closes only when both halves stand at fifteen. Rejoined, Thirty rehearses beneath the joined roof and then brings the paper screen and the sound tray to the front of the stage, one to each side.

![Thirty from the front, three-quarter and close](thirty-studio.jpg)

Thirty is drawn as three Tens side by side: six columns of five, thirty white cells, each with a yellow frame. The face sits on the two middle cells of the top row, and the numeral reads 30. The left three columns and the right three columns each leave as one Fifteen, using Fifteen's own cells and face from the portable harbor. In this mission the friends stand at three quarters of the crew's scale, so that six columns and both handwheels fit the frame. This is a first approximation made for the game, not official art. [Authoring](../../../unreal/LoreCoast/SourceArt/Characters/build_thirty.py) · [Model](../../../unreal/LoreCoast/SourceArt/Characters/SM_CoastThirty_Canopy01.glb) · [Import](../../../unreal/LoreCoast/Content/Python/coast_grid_cast.py)

## In the Mac game

![Two Fifteens beside the folded canopy, the left half raised to fifteen marks, an uneven roofline with the ridge latch refused, the ridge latched over the level roofline, Thirty rehearsing beneath the big top, and the paper screen and the sound tray set at the front of the stage](thirty-canopy-frames.jpg)

[Watch the mission with the game’s sound](thirty-canopy.mp4).

- **The handwheels:** each press turns a wheel once and raises its half five marks: 5, 10, 15. The marks light up the mast as the half climbs, and the half's inner edge stands level with the top lit mark, so an uneven roofline shows at the gap. The panel shows both halves as 5 × turns and the roofline's total out of 30.
- **The ridge latch:** the latch can be tried at any time while both Fifteens hold their wheels. It drops over the two ridge beams only at fifteen and fifteen. Tried on an uneven roofline, or on a level one that is still low, it shakes red and stays open, and the hint gives the numbers.
- **The rehearsal:** Thirty steps onto the stage once the roofline is joined. The rehearsal counts the marks again in fives, up the left mast and then the right, with a knock, a slap and a reed horn from the sound tray.
- **The props:** the paper screen travels rolled in its case and stands up only where it is set down. The two side spots are brass and the centre spot is pale. A prop sent to the centre goes there, the spot glows red, and the prop comes back. One side holds one prop, and two placed props trade sides.

The rules are an engine-free header with its own tests ([rules](../../../unreal/LoreCoast/Source/LoreCoast/CoastThirtyPuzzle.h), [tests](../../../unreal/LoreCoast/Tests/CoastThirtyPuzzleTests.cpp)):

- Either half can be raised first.
- A half moves only with a Fifteen at its own wheel, five marks up or five marks down.
- The latch needs both Fifteens at their wheels. It closes only with both halves at fifteen: 15 + 15 = 30.
- An uneven roofline and a low level roofline are both refused, and nothing changes.
- A latched roofline stays latched, and its halves no longer move.
- Only Thirty, rejoined beneath the joined roof, rehearses. The props move only after the rehearsal.
- The centre spot is refused for both props. A waiting prop needs a free side, and two placed props trade sides.

The tests walk all 240 reachable save states, 265 with the refusals that the hint remembers, and check that the loader accepts those 240 records and no others. They also replay the review's sixteen beats and the save that starts a later chapter's review.

The public review (`… -LoreCoastChapter=30 -LoreCoastThirtyReview`) starts at the big top with every earlier chapter complete:

1. It splits Thirty and checks that neither half will rise without a Fifteen at its wheel.
2. It sends a Fifteen to the left handwheel and raises the left half in three turns: 5, 10, 15.
3. It checks that the right half and the latch do not answer while one Fifteen is away, sends the other Fifteen to the right handwheel and raises the right half to ten.
4. It tries the ridge latch. Fifteen against ten must be refused as uneven.
5. It raises the right half to fifteen and latches the ridge. A latched half must no longer move, and the rehearsal must wait for Thirty.
6. It rejoins Thirty, checks that no prop can be set down before the rehearsal, and rehearses.
7. It sends the paper screen to the centre, which must be refused, and then to the front left. One prop must not open the pavilion.
8. It sends the sound tray to the front right and reopens the pavilion from its save.

Before every step it checks that all thirty cells are in distinct places, that each half stands at the height its marks give, that the roofline is level only when the halves are even, that the latch is down only on a joined ridge, that Thirty stands beneath the roof only once it is joined, that each prop stands where the rules put it, and that the paper stands up only where the screen is set down.

Built in the Mac editor and run by its scripted review on 12-06, twice: on the desktop renderer and on the Mac’s mobile renderer, each time from a save in which every earlier chapter is complete. Both runs ended with `Thirty canopy review completed beats=16 marks=30 joined=1 rehearsed=1 screen=1 tray=3 completeArt=1 reopened`. Nobody has played this mission by hand yet, and it has not run on an iPad: touch, frame times and thermals have not been measured.

**Departures from the roster, for cloud and the owner:**

- "Inspect the joined roofline" is the ridge latch. The player tries the latch, and it closes or refuses.
- The handwheels raise five marks a turn, and each half can be lowered again until the ridge is latched. The latch itself cannot be reopened.
- The portable paper screen is a roll-up screen in a case. It is not Fifteen's exhibit from the portable harbor.
- The player looks in from the inlet, so the inlet view is the camera's own view of the stage.
- The "first exhibit layout" is which side each prop stands, kept in the pavilion's own save. No other mission reads it yet.
- The pavilion is this place and the map room's lasting entry. It is not yet a destination in the wider world.
- There are no sibling roles in this mission.
- The scripted review has sixteen beats, two more than the brief's nine to fourteen: the shortest way through the rules is fourteen actions, and the review also shows the two refusals.

**Open for review:**

- Thirty's colours and layout (three Tens side by side with yellow frames, six by five).
- The reduced scale of the friends in this mission.
- Whether the handwheels should raise one mark at a time instead of five.
- Whether the low sound tray should be refused at the centre as the tall paper screen is.
- The look of the roll-up screen, the sound tray and the striped canopy.
- Whether the ridge latch should open again.
