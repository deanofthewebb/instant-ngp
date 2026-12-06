#!/usr/bin/env python3
"""Package a signed Development build for local iPad testing. Requires UE 5.8 on macOS."""

import argparse
import configparser
import datetime
import fnmatch
import os
from pathlib import Path
import plistlib
import subprocess
import sys
import tempfile

from private_ipad import installed_signing_profile, make_private_project, verify_private_contents

PROJECT_DIR = Path(__file__).resolve().parents[1]
PROJECT = PROJECT_DIR / "LoreCoast.uproject"
IOS_SETTINGS = "/Script/IOSRuntimeSettings.IOSRuntimeSettings"
XCODE_SETTINGS = "/Script/MacTargetPlatform.XcodeProjectSettings"


def read_signed_plist(args):
    output = subprocess.check_output(args, stderr=subprocess.PIPE)
    return plistlib.loads(output)


def verify_app(app, bundle_id, team):
    with (app / "Info.plist").open("rb") as stream:
        info = plistlib.load(stream)
    if info.get("CFBundleIdentifier") != bundle_id:
        raise ValueError(f"{app} does not have the project's bundle identifier {bundle_id}.")
    if info.get("UIDeviceFamily") != [2] or "iPhoneOS" not in info.get("CFBundleSupportedPlatforms", []):
        raise ValueError("The app must target physical iPad hardware.")
    executable = app / info["CFBundleExecutable"]
    build_commands = subprocess.check_output(
        ["/usr/bin/xcrun", "vtool", "-arch", "arm64", "-show-build", str(executable)], text=True)
    if not any(line.split() == ["platform", "IOS"] for line in build_commands.splitlines()):
        raise ValueError("The executable is not an arm64 iOS device binary.")
    subprocess.run(["/usr/bin/codesign", "--verify", "--deep", "--strict", str(app)], check=True)
    entitlements = read_signed_plist(["/usr/bin/codesign", "-d", "--entitlements", "-", str(app)])
    profile = read_signed_plist(["/usr/bin/security", "cms", "-D", "-i", str(app / "embedded.mobileprovision")])
    signed_id = entitlements.get("application-identifier", "")
    allowed = profile["Entitlements"]
    expiration = profile["ExpirationDate"].replace(tzinfo=datetime.timezone.utc)
    if not (entitlements.get("com.apple.developer.team-identifier") == team
            and team in profile.get("TeamIdentifier", [])
            and signed_id.endswith("." + bundle_id)
            and fnmatch.fnmatchcase(signed_id, allowed.get("application-identifier", ""))
            and entitlements.get("get-task-allow") is True
            and allowed.get("get-task-allow") is True
            and expiration > datetime.datetime.now(datetime.timezone.utc)
            and profile.get("ProvisionedDevices")):
        raise ValueError("App signature and embedded profile must authorize this team's iPad development build.")
    # A signed executable can still be missing staged game data.
    for suffix in ("*.ucas", "*.utoc"):
        if not any(path.stat().st_size > 0 for path in app.rglob(suffix)):
            raise ValueError(f"Missing cooked game data ({suffix}) in {app}.")
    print(f"Verified signed iPad Development app: {app}")


def package(private_roles, bundle_id, team):
    profile_id = installed_signing_profile(bundle_id, team) if private_roles else None
    engine = Path(os.environ.get("UE_ROOT", "/Users/Shared/Epic Games/UE_5.8")).expanduser()
    uat = engine / "Engine/Build/BatchFiles/RunUAT.sh"
    if not uat.is_file():
        raise ValueError(f"Missing UE 5.8 AutomationTool at {uat}. Install UE with iOS support or set UE_ROOT.")
    subprocess.run(["/usr/bin/xcrun", "--sdk", "iphoneos", "--show-sdk-version"], check=True)
    subprocess.run(["/usr/bin/xcrun", "--sdk", "iphoneos", "--find", "metal"], check=True)
    flags = ["-LoreCoastExplorer"] if private_roles else []
    subprocess.run(["/bin/bash", str(PROJECT_DIR / "Tools/play-mac.sh"), "--prepare-only", *flags], check=True,
                   env={**os.environ, "UE_ROOT": str(engine.resolve())})
    builds = PROJECT_DIR / "Saved/iPadDevelopment"
    builds.mkdir(parents=True, exist_ok=True)
    run = Path(tempfile.mkdtemp(prefix="build-", dir=builds))
    print(f"Packaging Development build in {run}", flush=True)
    active_project = make_private_project(PROJECT_DIR, run, profile_id) if private_roles else PROJECT
    archive = run / "product"
    stage = run / "stage"
    subprocess.run(["/bin/bash", str(uat), "BuildCookRun", f"-project={active_project}", "-target=LoreCoast",
                    "-platform=IOS", "-clientconfig=Development", "-build", "-cook", "-stage", "-pak",
                    "-iostore", "-package", "-archive", f"-stagingdirectory={stage}",
                    f"-archivedirectory={archive}", "-noP4", "-unattended", "-utf8output"], check=True)

    # UE's modern Xcode workflow normally emits a self-contained .app. Check
    # the invocation's fresh output exclusively, including an IPA if emitted.
    for folder in (archive, stage):
        apps = [app for app in folder.rglob("*.app") if (app / "embedded.mobileprovision").is_file()]
        if len(apps) == 1:
            return apps[0]
        if len(apps) > 1:
            raise ValueError(f"Found multiple signed app bundles in {folder}. Inspect the build outputs.")
        ipas = list(folder.rglob("*.ipa"))
        if len(ipas) == 1:
            extracted = run / "extracted"
            subprocess.run(["/usr/bin/ditto", "-x", "-k", str(ipas[0]), str(extracted)], check=True)
            payloads = list((extracted / "Payload").glob("*.app"))
            if len(payloads) == 1:
                return payloads[0]
            raise ValueError(f"Expected one app in {ipas[0]}.")
    raise ValueError(f"Unreal returned without a signed app in {run}.")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--verify", type=Path, metavar="APP", help="Verify an existing signed Development .app.")
    parser.add_argument("--private-local-roles", action="store_true",
                        help="Include both local playable roles in an isolated iPad Development package.")
    args = parser.parse_args()
    config = configparser.ConfigParser(interpolation=None, strict=False)
    config.read(PROJECT_DIR / "Config/DefaultEngine.ini")
    bundle_id = config[IOS_SETTINGS]["BundleIdentifier"]
    team = config[XCODE_SETTINGS]["CodeSigningTeam"]
    app = args.verify if args.verify is not None else package(args.private_local_roles, bundle_id, team)
    verify_app(app.resolve(), bundle_id, team)
    if args.private_local_roles:
        engine = Path(os.environ.get("UE_ROOT", "/Users/Shared/Epic Games/UE_5.8"))
        verify_private_contents(app.resolve(), engine / "Engine/Binaries/Mac/UnrealPak")


if __name__ == "__main__":
    try:
        main()
    except subprocess.CalledProcessError as error:
        print(f"iPad build failed: {error}", file=sys.stderr)
        if error.stderr:
            print(error.stderr.decode(errors="replace").strip(), file=sys.stderr)
        sys.exit(1)
    except (OSError, ValueError, KeyError, plistlib.InvalidFileException) as error:
        print(f"iPad build failed: {error}", file=sys.stderr)
        sys.exit(1)
