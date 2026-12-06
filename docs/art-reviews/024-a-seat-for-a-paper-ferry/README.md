# A seat for a paper ferry

Six's mission joins the dock to the map room. Five and One become Six, lift the padded case lid and split again. Five steadies the five pads while One clips the catch. The player then drives A's cab along either road to the map room, where the shadow ferry opens the chart.

![Five and One, Six lifting the lid, Five on the five pads, One at the catch](case-frames.jpg)

[Packing the paper ferry](packing-the-paper-ferry.mp4) shows the six-cell case puzzle from the Mac game: inviting C, A and B, joining Five and One into Six, the reversible lid, the split, and the case restored from disk after its actor unloads.

[Two roads to the map room](two-roads-to-the-map-room.mp4) drives the harbor causeway with the lookout stop, then Market Street, to the map room's brass doors.

![The ferry socket, the shutter catches, the scanner close-up and both harbor lights](shadow-ferry-frames.jpg)

[Steering the shadow ferry](steering-the-shadow-ferry.mp4) reads the ferry socket, splits Three into Two and One for the paired and single catches, lifts the fold into the beam and steers its shadow to both harbor lights.

## What changed after the first playthrough

These captures are from the local Codex runs on December 6. Watching them exposed three problems. The fixes are in the Unreal project. The matched retake is in [Seven at the shadow rail](../025-seven-at-the-shadow-rail/README.md#after-the-framing-fixes).

- **Five's glove left the frame.** At the case table the standing Five's numeral and raised glove touched the top right edge. The table camera now sits 15 cm further back and 6 cm higher with a 51° field of view.
- **The market shops repeated.** Twelve shops shared one flat roof and repeated four wall finishes in a four-shop cycle. Each shop now takes one of five rooflines (a stepped gable, a pitched tile roof, a corner clock tower, a balcony and cornice, or dentils with a rooftop tank) and one of seven wall finishes.
- **The projector washed out the blue scanner.** The scanner and its glass sat in the projector lamp's light. They now use their own lighting channel and take only the room's fill. The beam still prints the ferry on the linen.

The published `steering-the-shadow-ferry` frames show "Preparing Shaders (2)" in the first map-room view. That text is from the first visit of a fresh run and disappears after shader compilation. Physical iPad touch, frame times and audio sync still need a device run.
