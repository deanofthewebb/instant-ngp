# iPad acceptance record

Status: **not yet run on an iPad**. Record results for the exact TestFlight build. Desktop and browser results do not establish touch behavior, Metal rendering, heat, memory use, or App Store delivery.

| Field | Value |
| --- | --- |
| App version / build | Pending |
| Git commit | Pending |
| iPad model / chip / memory | Pending |
| iPadOS version | Pending |
| Tester / date | Pending |
| Distribution | TestFlight required for final acceptance |

## Required playthrough

- Fresh install opens in landscape with no clipped title/buttons or permission prompts.
- Start, pause, resume, character selection, map, and reset controls work with a finger.
- Move and look simultaneously with two thumbs; jump/action/boost respond without stealing movement input.
- Releasing a finger, pausing, and returning from the Home screen do not leave movement/boost held down.
- Walk city sidewalks, beaches, and plazas. Buildings stop the player; the camera remains usable near walls and corners.
- Enter and leave a car repeatedly. Steering, braking, reversing, and stopping are predictable. Exiting does not trap the character inside a building or vehicle.
- Complete every mission from a clean save and verify its reward/progression exactly once.
- Collect items, close the app, relaunch, and confirm persistence. Reset requires an intentional action and restores a clean game state.
- Check each character model and NPC dialogue. Text remains readable, fits its container, and does not cover essential controls.
- Open the map while moving, return to play, and confirm markers/player position match the world.
- Run for at least 20 minutes, including the densest city intersection, the waterfront, driving, and repeated UI transitions.
- Turn on Airplane Mode after installation. A fresh launch and full mission remain playable offline.
- Switch between landscape directions and test both regular and enlarged display/text settings where supported. Controls stay inside safe areas.
- Test with muted audio and headphones. Gameplay remains understandable without sound.

## Measure on target hardware

Use Xcode's GPU/CPU and memory instruments, not visual estimates. Record median/low frame rates, frame-time spikes, peak resident memory, startup time, and thermal behavior. The initial target is steady **30 FPS minimum**, with **60 FPS preferred** when thermal conditions permit. These are acceptance targets, not current measured claims.

| Scenario | Median FPS | Low FPS / worst frame | Peak memory | Notes |
| --- | --- | --- | --- | --- |
| First city view | Pending | Pending | Pending | |
| Dense intersection / driving | Pending | Pending | Pending | |
| Waterfront | Pending | Pending | Pending | |
| After 20 minutes | Pending | Pending | Pending | |

Block release for crashes, repeated frame stalls, inaccessible touch controls, lost progress, mission dead ends, accidental resets, or geometry that traps the player. Reduce shadow/draw-distance/detail settings if the target device fails the performance target, then repeat affected tests.

## TestFlight completion

- Archive validates and upload processes successfully.
- Intended private tester can accept the invitation and install the correct build.
- Installation via TestFlight, cold launch, offline play, and a full mission succeed on the son's iPad.
- Any crash feedback is reviewed and resolved.

Only after those checks is the requested delivery complete.
