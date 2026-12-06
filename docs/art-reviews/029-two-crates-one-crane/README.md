# Two crates, one crane

Main mission 12 from the [mission roster](../../../tools/cast_review/missions-01-50.json). Once Ten keeps both verses, the map room opens Twelve's loading bay: a dry dock basin with a little hand-crane on rails, two empty display crates and two plinths across the bay. Twelve splits into two Sixes, one for each arm of the crane's balance beam. With both arms crewed and the beam level, the handwheel carries both crates across. Released on the plinths, they stay there as exhibit cases. After that, Twelve tries uneven placements as balance experiments.

![Twelve from the front, three-quarter and close](twelve-studio.jpg)

Twelve is drawn as Ten with Two on top: two columns of six, ten white cells with red frames and two apricot cells for the ones. The face sits on the apricot row, and the numeral reads 12. The lower three rows and the upper three rows each leave as one Six, using Six's own cell and face. This is a first approximation made for the game, not official art. [Authoring](../../../unreal/LoreCoast/SourceArt/Characters/build_twelve.py) · [Model](../../../unreal/LoreCoast/SourceArt/Characters/SM_CoastTwelve_Crane01.glb) · [Import](../../../unreal/LoreCoast/Content/Python/coast_grid_cast.py)

## In the Mac game

![Twelve beside the crane, one rider tipping the beam, level on matching marks, the crossing, the release, the return with the gate open, and three experiments](twelve-crane-frames.jpg)

[Watch the mission with the game's sound](twelve-crane.mp4). Each arm has six brass marks counted out from the mast, and the mark a Six stands on glows. A Six on mark M pushes the beam with 6 × M; the panel shows both pushes, and the needle on the mast leans with the beam. The handwheel's pawl clicks as the carriage rolls. The release ends with a chime, and the warehouse gate behind the plinths opens as the loading-bay shortcut.

The rules are an engine-free header with its own tests ([rules](../../../unreal/LoreCoast/Source/LoreCoast/CoastTwelvePuzzle.h), [tests](../../../unreal/LoreCoast/Tests/CoastTwelvePuzzleTests.cpp)):

- One rider tips the beam toward her arm.
- The crane rolls only when both arms are crewed and the pushes are equal.
- The Sixes board and leave only at the near apron, and the release needs a level beam over the plinths.
- Experiments count only after the release and a regroup. Each uneven placement counts once.

The tests walk every reachable save state, 1,084 of them apart from the experiment bits. They check that the crane never rolls on a tilted beam.

The public review (`… -LoreCoastTenReview -LoreCoastTwelveReview`) continues from Ten's duet corner in a fresh save:

1. It splits Twelve and seats the left Six. It checks that one rider tips the beam and the handwheel refuses.
2. It crews the right arm and moves the left Six to mark four. It checks that the uneven beam refuses the handwheel.
3. It matches the right Six on mark four and carries the crates across.
4. It releases the crates, rolls back, lets both Sixes step off and rejoins Twelve.
5. It splits again, checks that no experiment counted before both Sixes rode, and tries 6 × 4 against 6 × 3, 6 × 5 against 6 × 3, 6 × 5 against 6 × 4, level at 6 × 5, and 6 × 5 against 6 × 6.
6. It reopens the bay from the save with both crates on their plinths.

Before every step it checks that all twelve cells are in distinct places and that the beam leans the way the arithmetic says. All nineteen beats and the reopen passed in three fresh-save runs on desktop Metal, from the dock through every chapter. A fourth run on the Mac mobile renderer (`--mobile`, feature level ES3_1) also passed, from the dock through Twelve.

![The mobile renderer: level on mark four, and 6 × 5 against 6 × 6 tipping right](mobile-twelve-frames.jpg)

**Departures from the roster, for cloud and the owner:**

- The crates become exhibit cases on the far plinths. The siblings do not carry them yet.
- The loading-bay shortcut is shown as the warehouse gate opening and as the map room's lasting entry. It is not yet a walkable route.
- Uneven placements are made by moving a Six along her arm. Uneven splits of Twelve, such as 4 + 8 balancing at marks 6 and 3, would need Four and Eight on the beam. That is a natural next step for the experiments.

**Open for review:** Twelve's colours and proportions (Ten plus Two, two by six); the crane's size against the Sixes; the warehouse front; whether the experiments should ask for a prediction before the beam moves. Touch, frame times and thermals on a physical iPad have not been measured for this mission.
