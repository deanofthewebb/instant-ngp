# The portable harbor

Main mission 15 from the [mission roster](../../../tools/cast_review/missions-01-50.json). Once Twelve's crates are delivered, the map room opens Fifteen's quay workbench:

- a ten-panel travel screen with the paper ferry's shadow painted across it, and its case;
- the five-slot sound tray;
- a rack with the saved phrases on cards;
- a little quay cart on rails.

Fifteen splits into Ten and the returning Five. Ten steadies the screen while the Explorer folds it into its case two panels at a time. Five lies along the tray while the Navigator chooses which saved phrase travels with it. Rejoined, Fifteen confirms the complete exhibit, and the quay cart takes it along the quay.

![Fifteen from the front, three-quarter and close](fifteen-studio.jpg)

Fifteen is drawn as Ten beside Five: three columns of five, two white columns with red frames and one column of Five's cyan. The face spans the top row, and the numeral reads 15. The white columns leave as Ten, using Ten's own cells and face. The cyan column leaves as Five, using her own cells, her standing pose and the lying pose from the duet sills. This is a first approximation made for the game, not official art. [Authoring](../../../unreal/LoreCoast/SourceArt/Characters/build_fifteen.py) · [Model](../../../unreal/LoreCoast/SourceArt/Characters/SM_CoastFifteen_Harbor01.glb) · [Import](../../../unreal/LoreCoast/Content/Python/coast_grid_cast.py)

## In the Mac game

![Fifteen at the workbench, the split, Ten at the screen, the folds in pairs, Five on the tray checking the phrases, the packed reply, the confirmation and the quay cart](fifteen-harbor-frames.jpg)

[Watch the mission with the game's sound](fifteen-harbor.mp4).

- **The screen:** its panels fold in pairs from the case end. The panel says how many are in: 2, 4, 6, 8, 10. A pair can be unfolded again. The case lid shuts when the last pair goes in.
- **The phrases:** the cards show each saved phrase as five coloured pips. The card being checked glows, and the packed card keeps a gold frame.
- **The tray:** Five plays the phrase slot by slot on the tray and its pulse lamps, with the same knock, slap and ferry sounds as Nine's bench. Rejoined, Fifteen plays the packed phrase and closes it with Nine's chime.

The rules are an engine-free header with its own tests ([rules](../../../unreal/LoreCoast/Source/LoreCoast/CoastFifteenPuzzle.h), [tests](../../../unreal/LoreCoast/Tests/CoastFifteenPuzzleTests.cpp)):

- Folding needs Ten at the screen, and packing needs a phrase Five has checked.
- Rejoining confirms the exhibit only when all ten panels are cased and a phrase is packed.
- The exhibit keeps its own copy of the phrase, so Nine's and Ten's originals never change.
- A reopened workbench keeps the saved choice.
- The cart leaves once, and after that the exhibit's contents are fixed.

The tests walk all 1,530 reachable save states.

The public review (`… -LoreCoastTwelveReview -LoreCoastFifteenReview`) continues from Twelve's loading bay in a fresh save:

1. It splits Fifteen and checks that the screen will not fold without Ten.
2. It folds two pairs, unfolds one and folds back to all ten.
3. It lays Five on the tray and turns past Nine's phrase and Ten's first verse to Ten's reply.
4. It checks that the reply cannot be packed before Five has checked it, then checks it and packs it.
5. It rejoins Fifteen to confirm the exhibit and sends the quay cart.
6. It reopens the workbench from the save with the exhibit on the cart. It also confirms that the packed phrase still equals Ten's saved reply.

Before every step it checks that all fifteen cells are in distinct places and that every panel is where the count says. The journey passed four fresh-save runs on desktop Metal while the layout was tuned, the last on this build, from the dock through every chapter. The first run failed only at the reopen, which reset the saved choice to Nine's phrase. That is fixed, and a test covers it. The journey also passed twice on the Mac mobile renderer (`--mobile`, feature level ES3_1). The second of those ran one build earlier, before the cart's stop moved 25 cm inward.

![The mobile renderer: Five checking Ten's reply, and the exhibit on the quay cart](mobile-fifteen-frames.jpg)

**Departures from the roster, for cloud and the owner:**

- There is no sibling switch. The fold and pack buttons are labelled for the Explorer and the Navigator.
- The quay cart route is the cart rolling along its rails with the exhibit. It is not yet a route the siblings travel.
- The screen carries a painted ferry silhouette. It is not yet the shadow outline saved at Seven's theatre, and it keeps no separate edit history.

**Open for review:**

- Fifteen's colours and layout (Ten beside Five, three by five).
- The panel painting.
- Whether the exhibit should show Seven's own outline.
- Whether more saved phrases should be on offer.

Touch, frame times and thermals on a physical iPad have not been measured for this mission.
