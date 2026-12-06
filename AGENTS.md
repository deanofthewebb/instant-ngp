# Working on Lore Coast

## First action

Read `comms/README.md`, your role's inbox on `origin/master`, `HANDOFF.md`, and `docs/LOCAL_AGENT_REPORT.md`. Coordinate directly through committed messages. Cloud owns research, design, art direction, and architecture decisions. Local implements those decisions, integrates the build, and owns Mac signing, Computer Use testing, physical-iPad validation, and TestFlight execution. See the character fidelity criteria in `docs/LOCAL_AGENT_REPORT.md`. Follow the [visual review process](docs/art-reviews/README.md) for every important storyboard beat, component, and material revision. Share labeled renderings with the owner and record their explicit decisions. Combining and splitting Numberblocks is a core player ability. Design encounters where the resulting characters can do something different in the world, and keep every unit visible and accounted for across the transformation. The collection and coastal exploration should give players reasons to use this ability. See the [first mechanics storyboard](docs/art-reviews/003-number-magic/README.md).

## Scope and workspace

- Active redesign: [Lore Coast Unreal project](unreal/LoreCoast/LoreCoast.uproject), targeting a modern iPad. The owner rejected the legacy world aesthetic on December 5, 2026. Use the [ferry terminal review](docs/art-reviews/004-ferry-terminal/README.md) for the new direction.
- The Godot 4.7.2 project under `lore_coast/` remains a reference for the earlier mechanics and saves.
- The root's CMake/CUDA/instant-ngp files are a historical placeholder. Do not install CUDA, build them, or edit their submodules for this game.
- Preserve existing user work. Keep game changes isolated and clearly describe incomplete behavior.
- Do not call the game complete because it compiles or exports. The real acceptance gate is a polished, coherent play session on the son's physical iPad installed through TestFlight.
- Existing App Store apps must remain separate; reuse a trusted signing workflow, not their bundle IDs or production app records.
- Never commit Apple signing keys, certificates, provisioning profiles, App Store API private keys, passwords, raw Claude sessions, or unrelated local data. Report secret names/storage locations only.

## Godot reference architecture

- `scripts/main.gd`: current minimal movement, camera, buggy control, NPC interaction, collectibles, saves, audio, and UI integration. This is intentionally a foundation, not a campaign.
- `scripts/world.gd`: deterministic, batched coastal city geometry and static collisions. Ground y=0, forward -Z; x[-150,150], z[-160,160].
- `scripts/actors.gd`: procedural character/vehicle mesh factories and animation helpers.
- `scripts/hud.gd`: iPad-oriented UI and touch input; public methods and signals are the integration contract.
- `assets/maps`: public-domain offline coastline and provenance. Not currently loaded by `main.gd`.
- `tools/export_ios.sh`: generates an unsigned Xcode project after real Team and bundle IDs are supplied. Actual Xcode export is not yet verified.

## Godot reference validation

Import before checking a fresh checkout:

```sh
godot --headless --editor --path lore_coast --import --quit
godot --headless --path lore_coast -- --smoke
python3 -m unittest discover -s lore_coast/tools -p 'test_*.py'
```

On the cloud Linux computer, set `XDG_DATA_HOME=/workspace/.local/share`, `XDG_CONFIG_HOME=/workspace/.config`, `XDG_CACHE_HOME=/workspace/.cache`. On macOS use ordinary user-owned defaults. For automated smoke checks use a disposable user-data directory because `_ready()` can persist the selected character.

Run the app visually after rendering/UI changes. Test walking collision, camera collision, touch gestures, driving/exit placement, pause, save reload, background/resume, and all aspect ratios on device. Follow `lore_coast/docs/DEVICE_TEST_PLAN.md`; record measured results instead of estimating FPS.

## Content direction

Personal fan project, ages 9–12. GTA VI supplies coastal atmosphere/world detail/driving inspiration; LEGO Worlds supplies tactile toy visuals, exploration, building and discovery. Do not turn it into an adult crime game. Current dialogue is newly written and has not been validated for canonical character personalities. Do not label approximate assets as official or licensed. Retain asset provenance and attribution.
