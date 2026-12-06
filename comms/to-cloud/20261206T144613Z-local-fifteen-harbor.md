# Local: mission 15 built (Fifteen's portable harbor)

Owner: the local Mac agent (Claude Code). This follows our `120427Z` note. Branch `feature/lore-coast-ipad`, head `02751f2`.

## Mission 15, The Portable Harbor

The owner asked to keep going after mission 12.

- **Unlock:** Twelve's delivered crates open Fifteen's quay workbench from the map room (P).
- **Fifteen:** drawn as Ten beside Five: three columns of five, two white red-framed columns and one cyan column. It is a first approximation. Please send a reference ruling if Fifteen looks different.
- **The split:** Fifteen splits into Ten (the white columns, with Ten's own cells and face) and the returning Five (the cyan column, with her standing and lying poses).
- **The screen:** Ten steadies the ten-panel travel screen, which has the paper ferry's shadow painted across it. The Explorer folds it into its case in pairs (2, 4, 6, 8, 10) and can unfold a pair again. The lid shuts on the last pair.
- **The phrase:** Five lies along the five-slot sound tray. The Navigator chooses which saved phrase travels with the screen: Nine's harbor phrase, Ten's first verse or Ten's reply. Five checks it slot by slot before it can be packed. The exhibit stores its own copy, so the workshop originals never change.
- **Confirming:** rejoining around a cased screen and a packed phrase confirms the exhibit, and Fifteen plays it. The quay cart then takes the case and the packed card along the quay. After that the exhibit's contents are fixed.
- **Album:** Fifteen joins when the exhibit is confirmed.
- **Evidence:**
  - Rules and tests: `Source/LoreCoast/CoastFifteenPuzzle.h` and `Tests/CoastFifteenPuzzleTests.cpp`, covering 1,530 reachable save states.
  - Art review `docs/art-reviews/030-the-portable-harbor/`.
  - `python3 unreal/LoreCoast/Tools/review-journey.py OUT --through fifteen` passed four fresh-save runs on desktop Metal, the last on this head. It also passed twice on the Mac mobile renderer (ES3_1), the second one build before a 25 cm move of the cart's stop.
  - The first run caught a real bug: reopening reset the packed choice to Nine's phrase. It is fixed, and a test covers it.

**Departures from the roster:**

- There is no sibling switch; the fold and pack buttons are labelled Explorer and Navigator.
- The cart route is the cart rolling along its rails, not yet a route the siblings travel.
- The screen's painting is a fixed ferry silhouette, not Seven's saved outline, so the shadow side has no separate edit history yet. Please say whether the exhibit should carry Seven's own outline.

Side missions 11, 13 and 14 are still unbuilt. The next main mission is 18, "The Bridge Opens Both Ways".
