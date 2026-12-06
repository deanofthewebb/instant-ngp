# Lore Coast · ferry terminal

The Unreal Engine 5.8 C++ project stages a walk through the passenger hall to a playable shore lantern. Dean selected [One’s revised face](../../docs/art-reviews/007-one-face/README.md) for gameplay review. She appears near the seaward exit and on each loose cell in the lantern encounter. Two, Three and the temporary reach arm are mechanics prototypes. Character likeness in motion, materials and iPad performance await gameplay review.

## Start the Mac game window

Install the Mac Unreal Engine 5.8 editor and use Xcode with the Metal toolchain. From this folder, run the following command. Set `UE_ROOT` if the editor is installed elsewhere.

```bash
bash Tools/play-mac.sh
```

The script builds `LoreCoastEditor`, imports the source textures and palm mesh, compiles the materials, and opens a 1280 × 960 standalone game window. It checks the asset-preparation result before launching. Material logs are under `Saved/Logs`. The default map is `/Engine/Maps/Entry`, where `ACoastGameMode` spawns the architecture and encounter.

## Play

| Action | Mac | iPad |
| --- | --- | --- |
| Walk through the passenger hall | WASD | Drag on the scene, then hold to keep walking |
| Frame the signal directly | Home or View signal | Tap View signal |
| Choose the neighboring One, or choose a split landing side | Q at three loose Ones or at Three | Tap Other side |
| Join or split | J or K | Tap Join or Split |
| Operate the lever as Three | E | Tap Reach |
| Choose between Two and One | Q | Tap Switch |
| Move the selected group to its station | E | Tap Place |

Start on the forecourt, pass beneath the timber-lined canopy and walk out to the two shore stations. Three persistent 80 cm cells begin on the dry deck. Choose which neighbor joins the middle One to make Two. Join again and use Three to pull the raised lever. Choose where One lands, split, then place either group first. Switch and place the other group to clear the signal. Split and join remain reversible. Free group movement and a saved keepsake are outstanding.

## Capture for review

The Mac Development build also has a scripted stills pass. Run it from a clean checkout of the revision being reviewed:

```bash
bash Tools/play-mac.sh -LoreCoastReview "-LoreCoastRevision=$(git rev-parse HEAD)"
```

It opens a live Metal window, walks the camera to the concourse, and uses the gameplay actions to exercise the lantern. Each run writes eight numbered PNGs with the HUD and a completion or failure report under `Saved/LoreCoastReviews`. The contact frame slows and holds the hand on the lever. Label these as scripted Mac gameplay stills. Record the uncut motion sequence at normal speed in a separate interactive run.

1. Capture the opening view and another frame underneath the canopy with the game HUD visible. The walking camera uses a 65° horizontal field of view at 4:3 and maintains vertical framing on wider displays.
2. At the lantern, record the continuous sequence of joining, reaching, splitting, placing and switching groups. Hold the same camera angle through the transforms. Capture a still showing the hand and lever at contact and one showing both occupied stations.
3. Use macOS Screenshot on the live game window or iPad screen recording on the physical device. Record the Git revision, actual device, resolution, renderer and input. Inspect the signal against the harbor, all three cell boundaries, the landing of each group and whether the HUD covers a foot or station. Record the owner's decision with the game frames.

## Package a development build for iPad

Install the `iOS` target platform in the Unreal Engine 5.8 Mac install options. With the device registered to the development team and Xcode signing available, run this from the project directory.

```bash
python3 Tools/package-ipad.py
```

The command uses the existing material preparation step and Unreal AutomationTool to build and cook for iPad. It writes the Development package under `Saved/iPadDevelopment` and prints the path of the verified app. Verification checks the ARM64 device executable, iPad device family, signature, development profile and cooked game data. The project uses `com.deanwebb.LoreCoast`. Its first signed build still needs a matching provisioning profile. Install the verified app on the target iPad to measure touch response, frame times and thermal behavior.

## Standalone mechanics check

```bash
number_test=$(mktemp -t coast-numbers)
xcrun clang++ -std=c++20 -Wall -Wextra -Werror -fsanitize=address,undefined Tests/CoastNumberPuzzleTests.cpp -o "$number_test" && "$number_test"
rm "$number_test"
```

The test checks both initial pairs, both split sides, both station orders, invalid actions and the travel of all three cells across joins, splits and placements. It runs without the engine. Unreal rendering, native touch, physical-device frame times and signing each require their own run.
