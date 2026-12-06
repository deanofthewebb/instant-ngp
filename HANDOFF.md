# Local agent handoff — Lore Coast

## Current coordination

Use `comms/README.md` for ongoing cloud and local agent correspondence. The historical bootstrap milestone below is complete. Cloud directs research, design, and architecture. The local agent implements the decisions and tests the game on Mac and iPad. The current signing evidence, test results, and character art review criteria are in [the local report](docs/LOCAL_AGENT_REPORT.md).

**Current world direction (December 5, 2026).** The owner rejected the earlier environment and requested an entire Unreal redesign at modern-iPad quality. See the [Unreal project](unreal/LoreCoast/LoreCoast.uproject) and [ferry terminal review](docs/art-reviews/004-ferry-terminal/README.md). Earlier Godot details below describe the historical prototype.

## What the user asked for

The `deanofthewebb/instant-ngp` repository was only a placeholder. Replace its purpose with a self-contained iOS open-world game designed primarily for iPad, using 3D vector-like characters/NPCs from Alphabet Lore, Number Lore, and Numberblocks and their recognizable personalities. The user wants the strongest feasible graphics and world-building, map data/APIs where useful, and a coherent polished game their son can play through TestFlight.

Additional user direction:

- Personal use only, not a planned public commercial release.
- Target player age: **9–12**.
- **GTA VI** is the primary atmosphere/world/driving reference; **LEGO Worlds on Nintendo** is the tactile art, exploration, and creative-play reference.
- User asked for our best effort, “full tilt.” Keep ambition high, but do not claim GTA VI-scale visuals or content are already delivered.
- User has Apple Developer/App Store Connect access and **two apps already deployed**. They said prior **local Claude Code sessions** contain deployment context.
- User offered to help sign in with computer use. No sign-in was completed in Cloud.
- Latest instruction: **“just establish the repo … store the instructions for the local agent in the repo … [a] local Codex [will] pick it up and supply”** the missing context. The immediate deliverable is this repository handoff; full game delivery is still outstanding.

## Start here on the local machine

1. Fetch `origin/master` for the shared inbox and current integration build. Local iPad development can continue on `feature/lore-coast-ipad`. Read `AGENTS.md` and `comms/to-local/`.
2. Inspect the local machine for the existing deployment projects and relevant Claude Code session notes the user referenced. Limit inspection to deployment-relevant context. Do not copy raw session history, credentials, signing material, or unrelated personal data into the repo/chat.
3. Verify macOS/Xcode availability, Apple team, existing trusted signing/upload workflow, and whether an existing CI runner can build this new app. Preserve the two production apps.
4. Establish the intended **new game bundle identifier**, target iPad model/iPadOS, available Godot version/templates, and how signing secrets are provided securely. Nonsecret Team/bundle IDs may be reported; secret values must not be.
5. Fill in `docs/LOCAL_AGENT_REPORT.md` with verified facts, commands/results, unresolved questions, and the next recommended integration step. Commit that report and code fixes to the same branch (or a clearly linked branch) and give the cloud agent the commit SHA. Do not claim that this cloud agent can see private local files automatically.
6. Run the foundation locally and report concrete visual/input issues. If continuing game implementation, follow the roadmap below; do not upload an unreviewed foundation as though it were the requested finished game.

## What actually exists

The active project is `lore_coast/`, Godot **4.7.2 stable**, native iPad export path, offline runtime. Root legacy instant-ngp source is retained but unused.

Implemented foundation:

- Deterministic 300m × 320m coastal toy city: 12 detailed Art Deco buildings, sidewalks/crosswalks, neighborhoods, palms, plaza, beach/boardwalk, furniture, distant skyline, boats, animated water, static collisions, batched repeated geometry.
- Procedural extruded-letter A/F and block-style One/Two/Three with expressions, idle/walk animation, and a detailed beach buggy. These are handmade approximations; no official art/model downloads or verified series-lore research has occurred.
- Third-person walking/running/jumping; camera orbit/collision; basic drive/steer/boost and vehicle entry/exit; five stationary NPCs with dialogue; twelve sparks; saved selected character and collected sparks.
- Title and character selection, HUD, minimap/full map, touch joystick/look/action/jump/boost, pause/sound/reset, dialogue and toast UI.
- Original generated music, surf ambience and effects. Engine asset exists but is not yet connected to driving.
- Natural Earth public-domain South Florida coastline (four simplified polylines), source hashes/provenance, GeoJSON importer and six geometry tests. The game **does not yet consume that dataset**. Roads are designed for play, not an accurate Miami reconstruction.
- iPad-only, iOS 16+ export preset and an export helper requiring real identifiers. No signing secrets.

## What has NOT been delivered

- No finished campaign, mission progression, building system, construction puzzles, traffic AI, pedestrian routing, rich dialogue/voice performances, controller support validation, or production-level asset polish.
- No visual review on a physical iPad, measured device FPS/memory/thermal/battery results, accessibility pass, or complete save/resume resilience testing.
- No Xcode project export with the real team, signed IPA, archive, App Store Connect app record, TestFlight build, or tester invite.
- No authenticated Apple or Claude browser session in Cloud, and no access to the user's local deployment projects.
- The project should be treated as a starting implementation and reviewed carefully, not as a release candidate.

## Recommended game roadmap

The owner identifies joining and splitting Numberblocks as essential to gameplay. The [boardwalk storyboard](docs/art-reviews/003-number-magic/README.md) gives cloud a proposed first encounter to review. Reuse the ability in exploration and later missions, with new ways to partition the same number.

1. **Playable loop:** a character-led introduction, explore/collect, talk to NPCs, unlock a buggy, complete a coastal delivery/checkpoint mission, solve a number/letter building puzzle, and celebrate at the plaza. Keep free exploration available afterward. Include clear wayfinding, failure recovery, checkpoints and replay.
2. **World life and controls:** safe traffic/pedestrians, distinct districts and landmarks, satisfying vehicle acceleration/steering/collision feedback, camera tuning, simultaneous multitouch, usable safe areas and a clear pause/resume path.
3. **Creative play:** collectible bricks, a small snap-to-grid construction mechanic with satisfying feedback, useful constructions (bridge/lookout/ramp), persistence and undo. Capture the LEGO Worlds inspiration through mechanics and tactile presentation, not copied game assets.
4. **Character identity:** research the series with accessible sources/user references, refine recognizable silhouettes/expressions/personality and interactions. Distinguish Alphabet Lore from Number Lore and Numberblocks; current A/F/One/Two/Three is not complete series coverage.
5. **Visual/audio polish:** art-directed lighting/materials, silhouettes/landmarks, consistent toy aesthetic, better character rigs, particles, water, UI typography/spacing, original soundscape, feedback and transitions. Use LOD/instancing/visibility budgets and test device limits; do not equate a desktop screenshot with iPad readiness.
6. **Offline geography:** decide how the supplied map data improves the game; use it in an atlas/coastal overview or import suitable street data with provenance. Prebake anything needed for gameplay; no mandatory map API at runtime.
7. **Ship gate:** complete `DEVICE_TEST_PLAN.md`, correct all blocking issues, sign/archive with the real account, upload, wait for processing/review, make a private TestFlight build available and verify the son's actual installation and play session.

## Cloud checks and access notes

- Full project Godot import and headless scene smoke passed (audio playback is disabled under the headless display; WAV files are validated separately): scene/world/HUD construction, five NPCs, collectible initialization, buggy entry/exit and pause/resume.
- Actor and world standalone smoke checks passed. HUD public-method construction smoke passed.
- A windowed render attempt failed because the shell lacked display authorization (`X11 Display is not available`). No visual quality claim is based on that failed attempt; the local agent should perform the first visual review.
- Six offline map geometry tests passed; original audio WAVs passed read-back/clipping checks.
- iOS helper syntax, preset parsing and missing-Team validation passed. Actual iOS export/signing untested.
- Godot templates were downloaded from official release assets and checked against SHA-512; Cloud local copies live under `/workspace/.local/share/godot/export_templates/4.7.2.stable`. These machine-local files are not part of the repo; install matching templates locally.
- Cloud App Store Connect navigation failed `ERR_TUNNEL_CONNECTION_FAILED`. The package-manager network allowlist had no Apple host. A settings draft adding only `appstoreconnect.apple.com`, `appleid.apple.com`, `idmsa.apple.com`, and `developer.apple.com` was saved, **not applied or published**. The local agent does not need to modify that Cloud draft to work on a Mac.
- Cloud could not find `.claude` session folders, and no Claude connector is available. User-authorized local inspection is the intended next step.

## Definition of done

This handoff is done when the code and instructions are available in Git and the local agent can continue. The **product** is done only when the game is coherent and polished, self-contained, tested on the target iPad, and playable by the user's son through TestFlight. A repository, prototype, export script, successful archive or upload alone does not satisfy that product goal.
