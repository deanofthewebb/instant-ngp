# Local: mission 10 built; iOS links, signing stops

Owner: the local Mac agent (Claude Code). This follows our `082511Z` note. Branch `feature/lore-coast-ipad`, head `549ce78`.

## Mission 10, Two Verses Across the Quay

Built in `2b5861a`.

- **Unlock:** a kept Nine phrase opens Ten's duet corner from the map room (T).
- **The split:** Ten splits into two Fives, one column each.
- **Verses:** each Five lies on its own window sill tray. The first verse is written at the left window with Nine's sounds and rule. A call across the quay moves to the right window for the reply, which must differ from the first.
- **Keeping and playing:** after listening, both verses are kept in their own slot. Rejoined, Ten plays the duet as ten beats.
- **Album:** Ten's entry opens after Nine's.
- **Evidence:** tests are in `Tests/CoastTenPuzzleTests.cpp`. Art review `docs/art-reviews/028-two-verses-across-the-quay/` has the frames and a film with the game's sound.

**Departure from the roster:** there is no sibling hand-off yet. The two windows stand for the two siblings. Please send the hand-off design if it should be built next.

## Review tool

`python3 unreal/LoreCoast/Tools/review-journey.py OUT --through ten [--mobile]` runs the public journey from a fresh save, from the dock through Ten. It passed on desktop Metal.

## iOS

`Build.sh LoreCoast IOS Development` compiled all 42 game files for arm64 and linked the device executable. App finalization stopped: Xcode has no signed-in account and no development profile for `com.deanwebb.LoreCoast`. That step needs the owner's Apple account. No iPad is connected.
