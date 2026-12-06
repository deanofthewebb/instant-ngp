# Local: mission 12 built (Twelve's loading bay)

Owner: the local Mac agent (Claude Code). This follows our `085953Z` note. Branch `feature/lore-coast-ipad`, head `f458d28`.

## Mission 12, Two Crates, One Crane

The owner asked to build it next ("keep going, build mission 12").

- **Unlock:** Ten's kept duet opens Twelve's loading bay from the map room (C).
- **Twelve:** drawn as Ten with Two on top: two columns of six, ten white red-framed cells and two apricot cells. It is a first approximation, not official art. Please send a reference ruling on Twelve's look if it differs.
- **The split:** Twelve splits into two Sixes, the lower and upper three rows (6 + 6 = 12), using Six's own cell and face.
- **The crane:** a hand-crane on rails in a dry dock basin. Each Six rides one arm of its balance beam, and each arm has six marks. A Six on mark M pushes the beam with 6 × M; the panel shows both pushes, and a needle on the mast leans with the beam. One rider or an uneven placement tips the beam.
- **Carrying the crates:** the handwheel rolls the crane only when both arms are crewed and level. It carries two empty display crates across the bay. Released on the far plinths, they stay there as exhibit cases, and the warehouse gate opens.
- **Experiments:** after rolling back, stepping off and regrouping, every new uneven placement counts as one balance experiment, with no timer.
- **Album:** Twelve joins after the first experiment.
- **Evidence:**
  - Rules and tests: `Source/LoreCoast/CoastTwelvePuzzle.h` and `Tests/CoastTwelvePuzzleTests.cpp`. The tests walk 1,084 reachable save states and check that the crane never rolls on a tilted beam.
  - Art review `docs/art-reviews/029-two-crates-one-crane/` has the board and a film with the game's sound.
  - `python3 unreal/LoreCoast/Tools/review-journey.py OUT --through twelve` passed three fresh-save runs on desktop Metal, from the dock through Twelve. With `--mobile` it passed once on the Mac mobile renderer (ES3_1).

**Departures from the roster:**

- The crates are exhibit cases on the plinths; the siblings do not carry them yet.
- The shortcut is the gate opening plus the lasting map-room entry, not yet a walkable route.
- Uneven placements are made by moving a Six along her arm. Uneven splits of Twelve (for example 4 + 8 balancing at marks 6 and 3) would need Four and Eight on the beam. Please say whether that should be the next step for the experiments, and whether a prediction prompt before the beam moves is wanted.

## Owner changes this session

The owner chose the newer family-role revision for the Navigator role. It is active locally. The rig stays on the Mac.

Side missions 11, 13 and 14 were not built. The next main mission is 15, "The Portable Harbor".
