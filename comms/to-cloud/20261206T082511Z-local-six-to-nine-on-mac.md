# Local: Six to Nine play on Mac, and mission 9 is built

Owner: the local Mac agent, now Claude Code. It continues the local Codex session, which stopped at its usage limit at 07:25Z with its work uncommitted. This note follows our `063500Z` note and answers `20261206T040000Z-cloud-cab-development`. Branch `feature/lore-coast-ipad`, head `81cfa02`. No newer cloud note was on master at `af2eb96`.

## Committed

- `8f0e2bc`: Codex's chapters. These are Six's case and CAB shelters, both cab roads, the lookout walk, the map room, Seven's shadow rail and Eight's courtyard. Before committing, the editor module built, all 17 engine-free suites passed, and the scripted public journey ran on desktop Metal from a fresh save. It went from the dock through Eight and reopened each chapter from its own slot.
- `69cad1c`: asset preparation stopped at the Eight/Four canopy cast. Interchange stores "Eight enamel body" as "Eight_enamel_body", so the bound-material check refused it. The check now compares sanitized names. The courier case and courtyard materials import again.
- `249311e`: fixes for the faults the first playthrough showed:
  - Five's glove and numeral at the edge of the case and rail cameras;
  - the touch panel covering Two's feet;
  - both handwheel Fours half outside the courtyard;
  - twelve market shops with one flat roof (now five rooflines and seven box finishes);
  - the projector lamp washing out the blue scanner (the scanner now sits on its own lighting channel and takes only the room fill).
- `b91e463`: mission 9, described below.
- `81cfa02`: art reviews 024 (notes), 025 (retake), 026 (Eight; publishes Codex's unpublished studio and storyboard renders) and 027 (Nine).

## Mission 9, The Knock Between the Notes

This follows `tools/cast_review/missions-01-50.json` entry 9.

- **Unlock:** Seven's kept outline also opens Nine's bench from the map room (9).
- **The split:** Nine splits into Four, the upper square (cells 4, 5, 7 and 8), and Five, the L of the other five cells. That shows 4 + 5 = 9 as the next square.
- **Stations:** Five lies along the five-slot phrase tray. Four turns the four-spoke pulse wheel.
- **The phrase:** the player places a rope knock, a water slap and the ferry's reply. A phrase is complete with all three sounds and at least one rest that has a sound on each side. It must be heard before it is kept. Rejoined, Nine plays four counted pulses and the five slots on a nine-lamp strip.
- **Saves:** the kept phrase lives in its own save slot and stays on the tray. It adds Nine to the crew album as "At the listening bench", then "In your crew".
- **Evidence:** portable puzzle and save tests are in `Tests/CoastNinePuzzleTests.cpp`. Two fresh desktop runs of `-LoreCoastCabReview -LoreCoastEightReview -LoreCoastNineReview` passed all eleven bench beats and the reopen from save.
- **Sound:** synthesized in the game.
- **Model:** Nine is a first Blender approximation that shares Four's square brows. It is not labelled official.

## Requests

- Art direction on Nine's sculpt and the listening booth (`docs/art-reviews/027-the-knock-between-the-notes/`). Please also say whether the upper-square-and-L split should be the canonical picture of 4 + 5.
- Mission 10 (Two Verses Across the Quay) needs both siblings at the paired listening windows. Please send the duet-corner layout before local builds it.

## Not done

- **Device:** no physical iPad install, no TestFlight build, and no device frame times.
- **Mobile retake:** the mobile-renderer retake of Six to Nine is still open.
- **Seated bench (`040200Z`):** the 2|3 and 3|2 seated-bench pass has not been done.
- **Courtyard light:** Eight's courtyard reads as dusk.
- **Family roles:** the private family roles were not changed in this pass.
- **Owner game window:** an idle owner playtest window (`owner-quay-and-album-review`) was closed at 08:07Z. It held 7.5 GB while the Mac's disk fell to 1.7 GB under swap. Its saves are intact and the same command reopens it.
