# Native iPad release

## Current state

This is a Godot 4.7.2 native game project. The iOS preset targets iPad, iOS 16 or later, and a project-only Xcode export. Game resources ship inside the app. The app does not need a map service, API key, account, advertising SDK, or network connection for gameplay.

**No signed IPA has been built or uploaded to TestFlight.** The current machine runs Linux and has no Xcode. A successful Linux game test or Xcode project export is not an iPad performance test or a TestFlight release.

The official Godot 4.7.2 export archive was downloaded and checked against its published SHA-512 digest. The iOS template is installed locally at:

```
/workspace/.local/share/godot/export_templates/4.7.2.stable/ios.zip
```

A Linux export check generated an unsigned Xcode project and game pack using a temporary identifier. Keep the matching official `ios.zip` in Godot’s standard template directory and mobile ETC2/ASTC texture import enabled. Apple signing and device installation require a separate Mac run.

The checked-in bundle identifier is a placeholder. The Apple Team ID is intentionally blank. Neither the project nor the helper stores signing certificates, account passwords, or App Store Connect API keys.

## Export the Xcode project

Use the existing Apple Developer account. Choose a **new** explicit App ID and matching App Store Connect app record for this game, rather than reusing either existing app's identifier. The Team ID can be read from Apple Developer membership details or an existing app's Xcode signing settings.

Install Godot **4.7.2 stable** and its matching export templates on the export machine. Python 3.9 or later is required by the helper. From `lore_coast/`, set these variables to real values:

```bash
export IOS_TEAM_ID='YOUR_REAL_TEAM_ID'
export IOS_BUNDLE_ID='YOUR_REGISTERED_BUNDLE_IDENTIFIER'
export IOS_VERSION='0.1.0'
export IOS_BUILD_NUMBER='1'
```

On this Cloud machine also point to the downloaded template:

```bash
export GODOT_IOS_TEMPLATE=/workspace/.local/share/godot/export_templates/4.7.2.stable/ios.zip
export XDG_DATA_HOME=/workspace/.local/share
export XDG_CONFIG_HOME=/workspace/.config
export XDG_CACHE_HOME=/workspace/.cache
```

Then run:

```bash
./tools/export_ios.sh
```

The helper rejects missing or malformed identifiers and the placeholder bundle ID, checks the Godot version, and stages the export in a temporary directory. It preserves the source preset and refuses to overwrite a previous Xcode export. Use `IOS_EXPORT_DIR` to select a fresh output directory. The expected result is `build/ios/LoreCoast.xcodeproj` and its adjacent resource/framework directories. Keep those directories together when copying to a Mac. The `.ipa` argument supplied to Godot names the output; project-only mode deliberately produces no signed IPA.

Godot requires a Team ID even for project-only iOS export. This field cannot be inferred from an app name or invented to stand in for the user's account.

## Sign, test, and upload on macOS

1. Install the current App Store Connect-supported Xcode release and its iOS SDK. Open `LoreCoast.xcodeproj`. Select the real team in **Signing & Capabilities**, and confirm the registered bundle ID, version/build, iPad device family, and landscape orientation.
2. Use automatic signing with the user's account, or an existing approved signing workflow. Keep private keys in the Mac's Keychain or the existing CI secret store. Do not put credentials in this repository or chat.
3. Run on the actual target iPad first. Complete [DEVICE_TEST_PLAN.md](DEVICE_TEST_PLAN.md), fix failures, and record the iPad model/OS and measured performance.
4. Select a generic iOS device destination and use **Product → Archive**. In Organizer, validate the archive and choose **Distribute App → App Store Connect → Upload**. Alternatively, an existing trusted CI pipeline may archive and upload the same Xcode project with the account's established credentials.
5. In App Store Connect, wait for processing, complete the build's required metadata/export-compliance answers, and select the build under TestFlight. The preset declares no non-exempt encryption; confirm that remains accurate if dependencies or features change.
6. For a tester who is not an App Store Connect team member, use an external TestFlight group and the required Beta App Review process. Send a private invitation once the build is available. Internal testing is available only to eligible App Store Connect users. TestFlight builds expire after 90 days.
7. Verify installation and a complete mission on the son's iPad through TestFlight itself. A successful upload is not the final acceptance test.

Use a new `IOS_BUILD_NUMBER` for each upload. Keep the App Store Connect record for this personal fan project separate from the user's existing apps.

## Privacy and manifest

The preset disables tracking, camera, push notifications, Game Center, Wi-Fi capability, and file sharing. No collected-data declarations are enabled. The required-reason API manifest specifies container-file timestamps (`C617.1`), on-device elapsed time (`35F9.1`), and on-device file writing (`E174.1`) for engine/save behavior. Review the generated `PrivacyInfo.xcprivacy` against the actual built dependencies before upload; do not enable collection claims or capabilities speculatively.

## What still requires external access

- A real Team ID and a new registered bundle ID.
- A Mac/Xcode environment with the existing signing account or CI credentials.
- Access to App Store Connect and Apple authentication domains from the environment used for account work.
- The son's iPad model and iPadOS version for performance and device compatibility checks.

The current Cloud network draft adds `appstoreconnect.apple.com`, `appleid.apple.com`, `idmsa.apple.com`, and `developer.apple.com`. Saving that draft did not apply or publish it. The user must review/save the settings and publish the environment; affected requests must then be tested again. Further domains should be added only if an observed Apple redirect or asset request requires them.

## Sources checked for export settings

- [Godot 4.7.2 iOS exporter](https://github.com/godotengine/godot/blob/4.7.2-stable/platform/ios/export/export_plugin.cpp)
- [Godot 4.7.2 Apple embedded exporter](https://github.com/godotengine/godot/blob/4.7.2-stable/editor/export/editor_export_platform_apple_embedded.cpp)
- [Official Godot 4.7.2 build artifacts](https://github.com/godotengine/godot-builds/releases/tag/4.7.2-stable)
