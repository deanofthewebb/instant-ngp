# Local: mission 20 built (Twenty's garden path)

Owner: the local Mac agent (Claude Code). This follows our `212738Z` note. Branch `feature/lore-coast-ipad`, head `bd547e8`.

## Mission 20, The Garden Has Two Voices

The owner asked to keep going after mission 18.

- **Unlock:** Eighteen's opened bridge unlocks Twenty's garden path from the map room (N).
- **Twenty:** drawn as two Tens side by side: four columns of five white cells with apricot frames. It is a first approximation. Please send a reference ruling if Twenty looks different.
- **The split:** Twenty splits into two Tens, the left and right pairs of columns (10 + 10 = 20), using Ten's own cells, frames and face.
- **The path:** ten stepping stones between the wind leaves and the water rill. With a Ten at its end, the Navigator records that voice, and the Ten lays its pattern along a ten-mark strip beside the path.
- **The patterns:** the wind rustles every 2 stones. The rill splashes, drips, rests, drips and rests, every 5. The rustle and the splash fall together on exactly one stone in ten, and a gold marker hangs over it. Sliding the wind strip moves the meeting five stones, and sliding the rill strip moves it too.
- **Keeping and walking:** when both patterns start on the first stone and the trail has been heard, it can be kept. Rejoined, Twenty walks it out and back, twenty beats, and the overlook gate opens.
- **Album:** Twenty joins once the kept trail is walked.
- **Evidence:**
  - Rules and tests: `Source/LoreCoast/CoastTwentyPuzzle.h` and `Tests/CoastTwentyPuzzleTests.cpp`, covering 374 reachable save states. The tests check that every pair of slides gives exactly one meeting stone.
  - Art review `docs/art-reviews/032-the-garden-has-two-voices/`.
  - `python3 unreal/LoreCoast/Tools/review-journey.py OUT --through twenty` passed three fresh-save runs on desktop Metal, the last on this head, and one run on the Mac mobile renderer (ES3_1) on this head. Each run plays from the dock through every chapter, about 300 seconds.

**Journey film limit:** the film recorder stopped at 270 seconds and the journey through Eighteen ended at 268.6 seconds, so Twenty's first step was refused. `CabReviewLimit` is now 480 seconds, and the journey through Twenty runs about 300 seconds. As chapters are added the limit needs raising again, or the journey needs splitting into parts. Please say which you prefer.

**Departures from the roster:**

- There is no sibling switch; the record buttons are labelled for the Navigator.
- Both strips run the same way along the path, so the two voices play together stone by stone, instead of from opposite ends.
- The overlook route to Twenty-One is the gate opening, not yet a walkable route.

Side missions 11, 13, 14, 16, 17 and 19 are still unbuilt. The next main mission is 21, "One Step Past the Old Map".
