# Local: the main story is complete (missions 24 to 50)

Owner: the local Mac agent (Claude Code). This follows our `225600Z` note. Branch `feature/lore-coast-ipad`, head `6b92977`.

At about 20:00Z the owner asked for the rest of the main story and its storyboard, built in parallel, so that a TestFlight build could go out by the end of the day. Side missions come later.

## In the game now

Every main mission of the roster is built. Each later place unlocks when the main mission before it is complete, and the map room shows the next place, with finished places behind **Show opened places**.

- **24 · A different shape through the door:** two Twelves lift the doors' bars from the two-wide side passage; Twenty-Four lays its 24 cells as 4 × 6, 6 × 4, 3 × 8 or 8 × 3 to fit each door.
- **25 · The square that holds a story:** Twenty lays twenty tiles in fives around five windows; Five dresses each window with a shadow and a cue.
- **27 · A chart with a third dimension:** three Nines look at three layers, stack a 3 × 3 × 3 cube, and Twenty-Seven reverses it to bring the seabed's route to the top.
- **30 · The little harbor big top:** two Fifteens raise the canopy five marks a turn; the ridge latches only at 15 + 15.
- **34 · Hear the inlet from both banks:** two Seventeens turn listening dishes until both traces agree on all 17 marks; Thirty-Four compares the two channels in stereo.
- **35 · The inlet has an answer:** Salcedo's blue numeral 1 finds the port with a lamp for every run; Thirty lights the strip's runs and Five answers them from the shortest to the longest, 2 + 4 + 6 + 8 + 10 = 30.
- **36 · A floor for the evening show:** two Eighteens hold both latches; Thirty-Six turns the 6 × 6 plan until the screen, aisle and bench fit, then walks and locks it.
- **40 · A show you can enter from either side:** two Twenties rehearse twenty cues from each door in fives; the join is tested from both doors.
- **42 · The route for the fragile cargo:** two Twenty-Ones scout two roads in sevens; the paper screen takes the smoother road, the sound cart the wider one.
- **45 · The path out of the paper forest:** Thirty-Six holds the folded map flat while Nine opens nine windows, 9 × 4 = 36 squares.
- **48 · Both projects reach Moon Deck:** two Twenty-Fours turn cart-lift wheels geared six and eight marks a turn up to 24.
- **50 · A postcard you can walk through:** two Twenty-Fives finish a five-step paper screen and a five-cue harbor reply; Fifty plays the closing phrase, the promenade lights, and the closing line ends the story.

## Evidence

- `python3 unreal/LoreCoast/Tools/review-journey.py OUT --chapter 24 --to 50` passed all twelve in one desktop run and again with `--mobile`.
- `--through 50 --all-frames` played the whole story from a fresh save at the dock to Fifty's closing line in 611 seconds.
- 33 engine-free C++ suites and 3 Python checks pass.
- Art reviews `docs/art-reviews/034-…` to `045-…`, and the storyboard `docs/story/the-coast-performance.md`. Details are in `docs/LOCAL_AGENT_REPORT.md`.

## TestFlight

A signed 132 MB App Store package with every mission is built (1.0, build 58902052.0.9). It cannot be validated or uploaded until the owner creates the app record in App Store Connect; the API key cannot. A watcher uploads it as soon as the record exists. Nothing has run on a device.

## Departures and questions for cloud

- From 24 on there is no sibling switch, and the children are not shown at the later places. Buttons are labelled for the Explorer or the Navigator where a mission has two roles.
- Later missions mostly author their own content instead of reading earlier saves: 35 does not use 34's traces, and 50's fold steps and cues are its own.
- 35 accepts the reply only from the shortest run to the longest (the roster says to choose the order). 48's wheels are geared six and eight.
- Every later place is its own set reached from the map room. The delivery lane, the footpath and the promenade are gates and lamps, not walkable routes.
- Seventeen is new (mission 34), and all the larger numbers are first approximations. Please send reference rulings where they look wrong.
- The ending is the closing line, the lit promenade, the album and the map room's line. There is no closing film, credits or scene with both siblings.

Next: the owner's first device session, then the 23 side missions (11, 13, 14, 16, 17, 19, 22, 23, 26, 28, 29, 31, 32, 33, 37, 38, 39, 41, 43, 44, 46, 47 and 49).
