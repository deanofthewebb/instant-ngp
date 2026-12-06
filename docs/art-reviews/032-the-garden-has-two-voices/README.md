# The garden has two voices

Main mission 20 from the [mission roster](../../../tools/cast_review/missions-01-50.json). Once Eighteen's bridge opens both ways, the map room opens the garden sound path:

- ten stepping stones on a gravel path, the first one ringed in gold;
- the wind leaves at the left end, a small tree hung with leaf chimes;
- the water rill at the right end, a stone trough with a spout;
- the Navigator's recorder beside each, with a lamp that turns green once the voice is recorded;
- a ten-mark strip along each edge of the path, timber for the wind and stone for the rill;
- an overlook gate in the hedge.

Twenty splits into two Tens, one for each end. The Navigator records the wind leaves and the water rill, and each Ten lays its voice's pattern along a ten-mark strip. The player slides the strips until both patterns start on the first stone, keeps the trail, and rejoins Twenty to walk it.

![Twenty from the front, three-quarter and close](twenty-studio.jpg)

Twenty is drawn as two Tens side by side: four columns of five white cells, each with an apricot frame for the Twenties. The face sits on the two middle columns of the top row, and the numeral reads 20. The left two columns and the right two columns each leave as one Ten, using Ten's own cells, red frames and face. This is a first approximation made for the game, not official art. [Authoring](../../../unreal/LoreCoast/SourceArt/Characters/build_twenty.py) · [Model](../../../unreal/LoreCoast/SourceArt/Characters/SM_CoastTwenty_Garden01.glb) · [Import](../../../unreal/LoreCoast/Content/Python/coast_grid_cast.py)

## In the Mac game

![Twenty on the garden path, the two Tens at the ends, both voices recorded, the meeting marker moving as the strips slide, the kept trail and Twenty walking it](twenty-garden-frames.jpg)

[Watch the mission with the game's sound](twenty-garden.mp4).

- **The patterns:** the wind rustles on every second stone, five times along its strip. The rill splashes, drips, rests, drips and rests, twice along its strip. Leaf tokens and water drops show each pattern, and they slide one stone when a strip is slid.
- **The meeting:** a rustle every 2 stones and a splash every 5 fall together on exactly one stone in ten. A gold marker hangs over that stone, and the panel names it. Sliding the wind strip moves the meeting five stones. Sliding the rill strip moves it too.
- **The sound:** the leaves hiss, the rill splashes and drips, and a small bell rings where the two strong beats land together. Listening steps a lantern along the stones.
- **The walk:** rejoined, Twenty walks the kept trail out along the ten stones and back, twenty beats, and the overlook gate swings open.

The rules are an engine-free header with its own tests ([rules](../../../unreal/LoreCoast/Source/LoreCoast/CoastTwentyPuzzle.h), [tests](../../../unreal/LoreCoast/Tests/CoastTwentyPuzzleTests.cpp)):

- Each voice is recorded only with a Ten at its own end, and either end can go first.
- Every pair of slides gives exactly one meeting stone, and all ten stones occur.
- A trail can be kept only when both patterns start on the first stone and it has been heard.
- Rejoining restores the kept trail, and only Twenty walks it.

The tests walk all 374 reachable save states.

The public review (`… -LoreCoastEighteenReview -LoreCoastTwentyReview`) continues from Eighteen's lock in a fresh save:

1. It splits Twenty and checks that neither voice can be recorded without its Ten at that end.
2. It records both voices and listens: the strong beats meet on the fourth stone, and the trail cannot be kept.
3. It slides the wind strip (the meeting jumps to the ninth stone) and the rill strip twice (the fifth stone, then the first).
4. It checks that the aligned trail cannot be kept unheard, listens and keeps it.
5. It rejoins Twenty, walks the trail there and back and reopens the garden from its save with the gate open.

Before every step it checks that all twenty cells are in distinct places, that each strip shows its five rustles or six water marks, and that the gold marker hangs over the stone the rules give. All thirteen beats and the reopen passed in three fresh-save runs on desktop Metal while the camera was tuned, the last on this build, from the dock through every chapter. A fourth run on this build passed on the Mac mobile renderer (`--mobile`, feature level ES3_1). The very first run was refused by the film recorder, which stopped at 270 seconds. That limit is now 480 seconds.

![The mobile renderer: Twenty on the path, the two voices meeting on the ninth stone, and Twenty walking the kept trail](mobile-twenty-frames.jpg)

**Departures from the roster, for cloud and the owner:**

- There is no sibling switch. The record buttons are labelled for the Navigator.
- Both strips run the same way along the path, so the two voices play together stone by stone.
- The overlook route to Twenty-One is shown as the gate opening. It is not yet a walkable route.

**Open for review:**

- Twenty's colours (white cells with apricot frames).
- The leaf, drop and bell sounds.
- Whether the patterns should be longer or player-authored.

Touch, frame times and thermals on a physical iPad have not been measured for this mission.
