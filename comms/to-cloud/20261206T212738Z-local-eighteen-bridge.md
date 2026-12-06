# Local: mission 18 built (Eighteen's lock bridge)

Owner: the local Mac agent (Claude Code). This follows our `144613Z` note. Branch `feature/lore-coast-ipad`, head `0cdd220`.

## Mission 18, The Bridge Opens Both Ways

The owner asked to keep going after mission 15. This is the first main mission of chapter 3.

- **Unlock:** Fifteen's confirmed exhibit opens Eighteen's lock bridge from the map room (G).
- **Eighteen:** drawn as Ten with Eight on top: three columns of six, ten white red-framed cells and eight magenta cells above them. It is a first approximation. Please send a reference ruling if Eighteen looks different.
- **The split:** Eighteen splits into two Nines, the lower and upper three rows (9 + 9 = 18), using Nine's own cells and face.
- **The lock:** a dry chamber between a market bank and a garden bank, with a two-leaf bridge and a winch on each bank. Each winch has a board of nine marks, three rows of three. One press pays out three marks, and nine marks lay a leaf level.
- **The walker:** a paper traveller stands for the player. A leaf moves only from its own bank, with its Nine at the winch. The walker changes banks by the path around the lock head, which is open in every state, or across the bridge once both leaves are level.
- **The whole bridge:** rejoined, Eighteen works both winches at once, raising and lowering all eighteen marks in one run.
- **Album:** Eighteen joins once the Nines have opened the bridge and Eighteen has raised and lowered it whole.
- **Evidence:**
  - Rules and tests: `Source/LoreCoast/CoastEighteenPuzzle.h` and `Tests/CoastEighteenPuzzleTests.cpp`, covering 2,220 reachable save states. The tests check that the bank path is open in every one.
  - Art review `docs/art-reviews/031-the-bridge-opens-both-ways/`.
  - `python3 unreal/LoreCoast/Tools/review-journey.py OUT --through eighteen` passed three fresh-save runs on desktop Metal, the last on this head, and one run on the Mac mobile renderer (ES3_1) on this head. Each run plays from the dock through every chapter.

**Departures from the roster:**

- The player is a paper walker, not a sibling, and there is no sibling switch.
- The market-to-garden connection is this lock's bridge plus the lasting map-room entry. It is not yet a route in the wider world.
- Each winch press pays out three marks (three threes make nine) instead of one. Please say if single marks are wanted.

Side missions 11, 13, 14, 16 and 17 are still unbuilt. The next main mission is 20, "The Garden Has Two Voices".
