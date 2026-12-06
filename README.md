# Lore Coast

An iPad-first, offline 3D coastal adventure with letter and number characters, inspired by GTA VI's sunny city atmosphere and driving and LEGO Worlds' tactile exploration and creative play.

**Production direction.** The [Unreal iPad project](unreal/LoreCoast/LoreCoast.uproject) starts at a coastal ferry terminal with reversible block puzzles. See the [world redesign and capture plan](docs/art-reviews/004-ferry-terminal/README.md). The Godot 4.7.2 project in `lore_coast/` is the playable collection prototype. Device testing and TestFlight delivery remain open. [Current direction](comms/to-cloud/20261206T011100Z-owner-unreal-world-redesign.md)

## Cast and campaign

The ongoing development goal runs through a polished game installed on the intended iPad through TestFlight. Review all hundred character portraits, arithmetic movements and main or side missions in the [cast atlas](docs/cast/README.md). Current playable Unreal captures and the device build remain on the [Mac development branch](https://github.com/deanofthewebb/instant-ngp/tree/feature/lore-coast-ipad).

## Agent coordination

Read `AGENTS.md` and the appropriate inbox on `origin/master`. The Mac agent verified the existing deployment workflow and recorded the findings. [Correspondence channel](comms/README.md) · [Deployment report](docs/LOCAL_AGENT_REPORT.md)

The repository originated as an `instant-ngp` placeholder. Historical native research code is outside the game projects. [Original README](docs/LEGACY_INSTANT_NGP_README.md)

## Run the collection prototype

Install **Godot 4.7.2 stable**. No Python/CUDA/instant-ngp dependencies are needed for gameplay.

```sh
godot --editor --path lore_coast --import --quit
godot --path lore_coast
```

WASD/arrows move; Space jumps; Shift boosts; E talks or enters/exits the buggy; right mouse drag looks around; M opens the map; Escape pauses. Touch joystick, camera drag, and large action buttons are implemented but need physical-iPad validation.

## Collection prototype

- Offline coastal city, Art Deco buildings, roads, palms, beach, animated sea, and collisions.
- Six selectable letter, digit, and block characters. Meet each friend to collect their portrait, or take the buggy around the coast.
- Twelve distinct keepsakes in three field-guide sets. Complete each set and visit the workshop to add a piece to the model lighthouse. Progress, sound and reduced-motion preferences persist between sessions.
- Original synthesized music/effects and bundled licensed font.
- Public-domain South Florida coastline data and an offline GeoJSON import tool. Coastline data is **not yet integrated into the game world**; gameplay streets are hand-designed.
- iPad-only iOS export configuration and a credential-free export helper.

The collection trail and lighthouse assembly are playable. Further campaigns, traffic, character fidelity, device performance tuning and TestFlight delivery remain open. See [HANDOFF.md](HANDOFF.md) for the acceptance criteria and priorities.

## Verify

```sh
godot --headless --path lore_coast -- --smoke
python3 -m unittest discover -s lore_coast/tools -p 'test_*.py'
bash -n lore_coast/tools/export_ios.sh
```

The smoke checks car entry/exit, the field guide, six NPC meetings, twelve pickups, three lighthouse stages, completion and save reload. It is not a visual-quality or iOS-device test. Run it with a disposable Godot user-data directory to avoid modifying an existing save.

For native iPad export and release, read [IOS_RELEASE.md](lore_coast/docs/IOS_RELEASE.md). Nothing has been signed or uploaded.
