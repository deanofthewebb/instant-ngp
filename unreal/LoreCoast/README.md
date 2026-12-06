# Lore Coast · ferry signal

This Unreal Engine 5.8 C++ project stages a small playable encounter on the ferry pier. The terminal, camera, signal, and three persistent units are built at runtime. The colored unit meshes are gameplay prototypes. An owner-reviewed character model and in-engine rendering review are still outstanding.

## Run the Mac development build

Use Xcode and an installed Unreal Engine 5.8 with the Mac editor. From this directory, set `UE_ROOT` to the engine installation containing the `Engine` folder. Build the editor target, generate the scanned material assets, and launch the game window:

```bash
project="$PWD/LoreCoast.uproject"
editor="$UE_ROOT/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor"
"$UE_ROOT/Engine/Build/BatchFiles/Mac/Build.sh" LoreCoastEditor Mac Development -Project="$project"
"$editor" "$project" -run=pythonscript -script="$PWD/Content/Python/build_coast_materials.py" -unattended
"$editor" "$project" -game -windowed -ResX=1280 -ResY=960 -log
```

Wait for the material-generation process to finish and check its output for failures before launching. It imports source textures and saves material assets under `/Game/Coast/Materials`. Run it on a fresh checkout before preview or cook. For an interactive editor session, open the same project without `-game` and press Play. The default map, `/Engine/Maps/Entry`, is configured for both startup and cook. `ACoastGameMode` creates the terminal and encounter there.

## Play and capture

| Action | Mac | iPad |
| --- | --- | --- |
| Explore the pier camera positions | WASD | Drag on the scene |
| Join adjacent units | J or click Join | Tap Join |
| Separate the last unit | K or click Split | Tap Split |
| Return to the opening view | Home or click Reset view | Tap Reset view |

The pawn starts on the terrazzo promenade at (0, −415, 0) cm with a 132 cm eye height. It can move across a clear 4 m × 0.9 m viewing strip (X ±200, Y −440 to −350) facing the signal. The 92° horizontal field of view is composed for 4:3; wider windows retain the vertical framing. Reset view returns to the center of the approach.

Join twice. The red Ones form an orange Two and One, then a yellow Three whose height reaches the amber signal. Split once to place Two and One on the two contacts. The lamp turns green and the semaphore pivots to clear the ferry. Split again to return to three Ones, or recombine. The same three unit meshes travel throughout the sequence.

For review, capture the opening three Ones with the controls visible, a side view of Two and One, the lit high lantern, and the green semaphore after the return split. Record a short clip of each transformation at the same camera angle so individual blocks can be followed. On Mac, capture the running game window using macOS Screenshot; on iPad, use an actual device screen recording. Label each capture with commit, device, resolution, controls used, and any fallback materials or rendering defects. The Mac game window and iPad build each need a separate playthrough.

## Verification status

The standalone C++ mission test passed locally with Apple Clang. It exercises early split/rejoin, the height limit, lantern activation, contact completion, and reversing the formation again. To repeat it:

```bash
number_test=$(mktemp -t coast-numbers)
xcrun clang++ -std=c++20 -Wall -Wextra -Werror Tests/CoastNumberPuzzleTests.cpp -o "$number_test"
"$number_test"
rm "$number_test"
```

The full UE compiler, asset import, Metal rendering, touch input, iPad packaging/signing, and physical device performance await verification using the engine and target hardware.
