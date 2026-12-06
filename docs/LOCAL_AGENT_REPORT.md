# Local deployment report for Lore Coast

Verified on December 5, 2026, on the Mac. The active local checkout tracks `origin/feature/lore-coast-ipad`. The historical Godot device and UI checks used revision `d94f7c5`.

## Unreal redesign follow-up · December 5

The owner rejected the Godot world treatment and requested Unreal gameplay renders for a modern iPad. The [Unreal project](../unreal/LoreCoast/LoreCoast.uproject) and [environment concept review](art-reviews/004-ferry-terminal/README.md) are on the feature branch. The earlier Godot checks below are historical.

The Mac ran the standalone Unreal Engine 5.8.4 development game using Metal SM6 on Apple M4. Two automated runs produced eleven lantern frames and nine dock frames, including two real level reopens. A separate keyboard playthrough through Computer Use cleared the signal and recorded the game’s own audio. The review includes the visible art and HUD issues found in those runs. [Mac gameplay, film and critique](art-reviews/010-mac-lantern/README.md)

The owner approved the two sibling openings and their reunion when Five joins the crew. In one Mac playthrough the Explorer folded the ferry, called the Navigator, handed over control and finished the sound postcard. The siblings cleared the lantern, boarded Two and Three, welcomed Five and freely switched back. A second playthrough started with the Navigator and confirmed the companion could walk alongside the player. Both 13-bone characters loaded and walked in Unreal. The opening close-ups show the folded ferry at the bench and the handheld recorder at the quay. Family reference art, rigs, display names and captures stay on the Mac. [Opening storyboard](story/two-ways-to-the-pier.md) · [Play instructions](../unreal/LoreCoast/README.md)

A later 15-frame Mac run recorded the moving hand when Five joined, her 2 + 3 paper ferry, and her 2 + 2 + 1 sound postcard. Both keepsakes survived a third level reopen. The same five physical cells moved into 2 + 1 + 2 in the draft while the kept postcard replayed its original order and pause. The glove, housing and timber are visible at gameplay distance. The cast album covers 100 mission proposals with four authored studio models and 96 construction studies. [Five at the quay](art-reviews/012-five-at-the-quay/README.md) · [Cast and mission atlas](cast/README.md)

A later 21-frame dock run kept Two's glasses and Three's crown through boarding in both orders. Five's folded paper ferry projected its hull and windows onto the theatre cloth. The four earned crew members, Three's bookmark and One Hundred's locked story were checked in the native album. All 100 portraits are available to browse. The Mac recording is a scripted performance. Visual approval, the spacing of the seated characters and physical touch review remain open. [Revised Mac film](art-reviews/012-five-at-the-quay/boarding-and-shadow-ferry.mp4) · [Native crew album](art-reviews/014-native-crew-album/README.md)

The follow-up dock test used both boarding orders on the five marked seats and reopened both saved keepsakes after material compilation. The rounded Five glove now clears her cheek during the wave. The synchronized full-length edit contains a visible frame hitch and adjusts silent intervals between the original game sounds. [Wave comparison, full film and restoration](art-reviews/012-five-at-the-quay/README.md)

The first harbor material revision runs on the Mac Metal mobile preview. Its moving surface uses crossed wave scales, the ferry profile and colored reflections from the coast. All eleven preview frames captured after shader warmup. The iOS cook refreshed 35 packages, reused 524 and skipped 43, with zero errors and warnings. A comparison of the native iOS vertex data against all 19 dock mesh sources distinguished the new glove from the previous sculpt. GPU time and touch response on a physical iPad still require a device run.

Epic’s iOS platform component is installed for Unreal 5.8.4. Xcode Metal Toolchain 17F109 compiled an iOS shader and linked its metallib. The owner chose Mac testing for this review. Physical iPad timings and native touch verification are pending.

Once the signed iPad development build exists, Epic's 5.8 workflow can launch that build on a registered Apple Silicon Mac through **Designed for iPad**. Use that run for layout, input and mobile rendering review. Use the physical iPad for frame times, touch ergonomics and thermal behavior. [Epic's Designed for iPad workflow](https://dev.epicgames.com/documentation/unreal-engine/test-on-mac-with-designed-for-ipad-in-unreal-engine?application_version=5.8)

## Apple team and Mac

The Apple team is **DEAN MARQUEL WEBB** (`X5Q5HSR36P`). Keychain reported valid Apple Development and Apple Distribution signing identities. The distribution profiles for PrintPilot and ScanFold identify the same team. The certificates and inspected profiles expire July 31, 2027. The membership renewal date and current App Store Connect role have not been checked online.

The Mac runs macOS 26.5 on Apple M4 with Xcode 26.6 (17F113) and the iOS 26.5 SDK. The Unreal development target uses `com.deanwebb.LoreCoast` with automatic signing for this team. No installed development profile covered this ID when inspected. The registered App ID, successful provisioning and App Store Connect record for Lore Coast still require verification. [Development packaging command](../unreal/LoreCoast/Tools/package-ipad.py)

## iPad development build · December 5

Epic Turnkey `VerifySdk` reported `IOS Status=Valid` and exited 0. UnrealBuildTool compiled and linked the **LoreCoast IOS Development** game target on the Mac, including the sibling openings, number encounter and boarding dock. Apple’s `vtool -arch arm64 -show-build` identified the linked executable as iOS arm64, with iPhoneOS SDK 26.5 and a minimum OS load command of 15.0.

The Xcode app finalization then stopped with `No Accounts: Add a new account in Accounts settings.` and `No profiles for 'com.deanwebb.LoreCoast' were found`. UBT exited 6. The installed development profiles do not cover the game’s bundle ID for team `X5Q5HSR36P`. Automatic signing needs a signed-in Xcode account for that team with authority to provision the game. The manual signing route needs a matching development profile covering the test device. With signing available, run the [iPad packaging tool](../unreal/LoreCoast/Tools/package-ipad.py) to cook, stage and verify the signed app. A signed installation and TestFlight validation remain pending. [Epic’s Apple build workflow](https://dev.epicgames.com/documentation/unreal-engine/using-modern-xcode-in-unreal-engine?application_version=5.8)

Both unsigned public iOS cooks finished with zero errors and zero warnings. The first processed 573 packages. After the album, boarding poses and sky update, the second processed 594 packages. Unreal cooked 31, reused 520 and skipped 43 for this platform. All 11 boarding mesh parts retained their material slots. The photographed harbor sky cooked into an ASTC texture used by both the sky and water materials. All seven project materials had Metal shader entries, with zero reported material fallbacks. The archives contained 1,826 global and 1,032 project Metal programs. Their decoded payloads carried Apple Metal library headers, and Apple’s disassembler read AIR 2.4 from a sample in each archive.

Three album pages briefly reported empty mips while the editor prepared the art. Each of the seven cooked 1024 × 1024 pages contained a full ASTC 6 × 6 image. Decoding those images and comparing the 100 cropped portraits with the authored PNGs gave a lowest foreground RGB PSNR of 29.87 dB. The final native iOS arm64 link included the album UI, bookmark and review changes. The linker warned about duplicate Vorbis libraries. Physical iPad rendering, touch input and thermal performance still need device measurements.

The opt-in private Development packaging path staged 43 selected Unreal asset packages and the two role mappings into an isolated project. The source portraits and source models stayed outside the package. The private path requires a compatible installed Development profile. Signed cooking, container inspection on the real app, and physical playback still require that profile. [Local packaging instructions](../unreal/LoreCoast/README.md)

The subsequent harbor-water and ferry-bench cook finished with zero errors and warnings. Unreal cooked 35 packages, reused 524 and skipped 43 by platform. The water material binds the graded sky, a wave field and four silhouettes baked from the ferry. The two new textures occupy 477,204 bytes in the loose iOS cook with ASTC 6×6 compression. The Metal archives contain 1,826 global and 1,025 project programs. The updated native target compiled and linked for arm64 iOS with SDK 26.5 and minimum 15.0.

The six separately posed dock arms and the revised 6,012-triangle glove are present in the iOS build content. A comparison of vertex positions decoded from all 19 cooked dock and Five meshes against the selected GLB geometry found a maximum two-way difference under 0.000017 cm. The new glove differs from the previous contour by up to 13.76 cm. All 100 crew portrait crops still matched their source art, with a minimum foreground PSNR of 29.87 dB.

The [hull-waterline revision](art-reviews/017-hull-waterline/README.md) also cooked with zero errors and warnings. Apple’s mobile cook contains all 17,689 authored water positions and 34,848 triangles. Its distance field shares the ferry mesh’s twin waterlines and occupies 22,563 bytes in ASTC 6×6. The harbor grid uses 2,308,663 cooked bytes. The final cook updated five packages, reused 556, and skipped 43 by platform. Its Metal archives contain 1,826 global and 1,029 project programs. The current development target compiled and linked for arm64 iOS. Apple’s load command reports SDK 26.5 and minimum OS 15.0.

The lantern’s 2↔3 transition now keeps the two receiving cells orange during travel. Both pair choices, split directions and station orders ran through the ferry response using the mobile Metal path on the Mac. The updated game compiled and linked for arm64 iOS with SDK 26.5 and minimum 15.0. The generated target specifies iPad device family 2, full-screen landscape, arm64 and Metal. CoreDevice reported no connected iPad. None of the locally installed team profiles covered the game bundle ID. The installed Unreal libraries target device iOS, while the installed simulator runtime requires a separately built simulator target. Signing, physical touch and on-device frame times remain open.

## PrintPilot release workflow

The local reference is the PrintPilot checkout under the Mac's Development folder. Its `ios/project.yml` and `scripts/release-ios.sh` define the targets and release procedure. A saved App Store Connect receipt records PrintPilot 1.2.4 build 24 as `VALID`. A separate iPad UI run recorded three passing tests.

1. PrintPilot generates its Xcode project with XcodeGen, then runs unit and UI tests and checks that tests actually executed. Lore Coast uses Unreal's Apple build tools to cook the content and produce the iOS game build. Exercise the generated game on iPad.
2. PrintPilot signs Release manually. Its script installs a named App Store profile per target and checks the app and share extension entitlements. Lore Coast needs its own explicit bundle ID and matching profile under the verified team. The extension and App Group belong to PrintPilot.
3. Archive for a generic iOS device with `xcodebuild archive`. Verify the distribution signature and embedded profile, then export the IPA with `xcodebuild -exportArchive`. PrintPilot selects the system tools for export to avoid a local Homebrew rsync conflict.
4. Validate the IPA with `xcrun altool --validate-app` using the Mac's existing App Store Connect authentication workflow. PrintPilot runs the upload step only with its explicit `--upload` option. For Lore Coast, record the build number, processing result, and TestFlight installation on the target iPad when those steps occur.

## Historical Godot test results

- Godot imported a fresh copy of the project. The headless smoke passed world, actors, HUD, vehicle entry and exit, pause, and pickups. All six map importer tests passed.
- The Mac game window rendered the character selector and “Let's Explore” at 1024 × 768. The dark title panel was legible. Large areas of the sunlit buildings, road, and foreground rendered nearly white, making the edges of those objects hard to distinguish. Recheck exposure and contrast in the gameplay camera.
- Computer Use could capture the window, but its coordinate click returned `noWindowsAvailable`. Visual confirmation stops at the title screen. Character movement, animation, and touch interaction still need a visible playthrough. The target iPad model and iPadOS version are unverified. Physical-device measurements, signed archive, and TestFlight installation are pending.

## Execution and art review

**Cloud** owns research, design, art direction, and architecture decisions. **Local** implements those decisions, builds on the Mac, and uses Computer Use for visual and input testing. Local also owns device validation and release execution, drawing on the PrintPilot workflow. Exchange decisions, test revisions, and findings through the [shared inboxes](../comms/README.md).

The owner's visual target is an immediately recognizable, photorealistically rendered interpretation of the original vector characters. Preserve each character's silhouette, proportions, face, color relationships, expressions, and mannerisms through the transition to 3D. The current procedural cast is a prototype. Its art quality is unapproved.

For the first character, cloud should identify source references and specify which features must survive in profile, in motion, and at normal gameplay distance. Local should implement that character, compare the reference against actual iPad captures and a short movement clip, and return visible differences to cloud before expanding the cast. The owner should review the likeness. Whether the game captivates the intended player requires observing his play session. Keep character fidelity and the overall game open until those reviews are satisfied.
