"""Assemble a private, isolated Development project with content-only role packages."""
import csv
import datetime
import fnmatch
import hashlib
import json
import math
import re
import plistlib
import uuid
import shutil
import subprocess
import tempfile
from pathlib import Path

ROLES = ("Explorer", "Sibling")
PACKAGE_EXTENSIONS = {".uasset", ".umap", ".ubulk", ".uexp", ".uptnl"}
DATA_FOLDER = "PrivateRoleData"


def installed_signing_profile(bundle_id, team):
    library = Path.home() / "Library"
    locations = (library / "Developer/Xcode/UserData/Provisioning Profiles",
                 library / "MobileDevice/Provisioning Profiles", Path("/Library/MobileDevice/Provisioning Profiles"))
    available = subprocess.check_output(["/usr/bin/security", "find-identity", "-v", "-p", "codesigning"],
                                        text=True, stderr=subprocess.DEVNULL).upper()
    now = datetime.datetime.now(datetime.timezone.utc)
    matches = []
    for directory in locations:
        for path in directory.glob("*.mobileprovision"):
            command = subprocess.run(["/usr/bin/security", "cms", "-D", "-i", str(path)],
                                     stdout=subprocess.PIPE, stderr=subprocess.DEVNULL)
            if command.returncode:
                continue
            try:
                profile = plistlib.loads(command.stdout)
                expiry = profile["ExpirationDate"].replace(tzinfo=datetime.timezone.utc)
                entitlements = profile["Entitlements"]
                pattern = entitlements["application-identifier"].partition(".")[2]
                profile_id = str(uuid.UUID(profile["UUID"])).upper()
                fingerprints = [hashlib.sha1(cert).hexdigest().upper()
                                for cert in profile.get("DeveloperCertificates", [])]
            except (KeyError, TypeError, ValueError, plistlib.InvalidFileException):
                continue
            if (expiry > now and team in profile.get("TeamIdentifier", []) and "iOS" in profile.get("Platform", [])
                    and profile.get("ProvisionedDevices") and entitlements.get("get-task-allow") is True
                    and fnmatch.fnmatchcase(bundle_id, pattern) and any(fp in available for fp in fingerprints)):
                matches.append((pattern == bundle_id, expiry, profile_id))
    if not matches:
        raise ValueError("The private iPad build needs an installed matching iOS Development profile "
                         "and a signing identity in this Mac’s keychain.")
    return max(matches)[2]


def role_mapping(source, role):
    manifest = source / f"{role}.txt"
    lines = manifest.read_text(encoding="utf-8-sig").splitlines()
    if len(lines) != 3:
        raise ValueError(f"Invalid {role} mapping; prepare the local roles first")
    packages = []
    revision = None
    for object_path in lines[:2]:
        match = re.fullmatch(r"/LocalExplorer/(\w+)/(R_[0-9a-f]{16})/((?:[\w-]+/)*[\w-]+)\.(\w+)", object_path)
        if not match or match[1] != role or match[3].split("/")[-1] != match[4]:
            raise ValueError(f"Invalid local {role} object path")
        if revision is not None and match[2] != revision:
            raise ValueError(f"Mesh and walk point to different {role} revisions")
        revision = match[2]
        package = Path(role, revision, match[3] + ".uasset")
        if not (source / "Content" / package).is_file():
            raise ValueError(f"Missing {role} mesh or animation package")
        packages.append(package)
    stride = float(lines[2])
    if not math.isfinite(stride) or not 5 <= stride <= 300:
        raise ValueError(f"Invalid stride in {role} mapping")
    return revision, packages


def copy_packages(source, dest):
    if not source.is_dir() or source.is_symlink():
        raise ValueError(f"Invalid package source: {source.name}")
    for item in sorted(source.rglob("*")):
        if item.is_symlink():
            raise ValueError(f"Unexpected symbolic link in package tree: {item.name}")
        if item.is_file() and item.suffix.lower() in PACKAGE_EXTENSIONS:
            to = dest / item.relative_to(source)
            to.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(item, to)


def assemble_private_content_project(project_dir, work_dir):
    """Snapshot the active local role packages and mappings for an isolated cook."""
    desc = json.loads((project_dir / "LoreCoast.uproject").read_text())
    if any(p["Name"] == "LocalExplorer" for p in desc.get("Plugins", [])):
        raise ValueError("The base project must stay independent of the local role plugin")
    local = project_dir / "Saved" / "PrivateExplorer"
    maps = {role: role_mapping(local, role) for role in ROLES}
    root = work_dir / "LoreCoast"
    root.mkdir(mode=0o700, exist_ok=False)
    for name in ("Config", "Source"):
        shutil.copytree(project_dir / name, root / name)
    copy_packages(project_dir / "Content/Coast", root / "Content/Coast")
    plugin = root / "Plugins" / "LocalExplorer"
    plugin.mkdir(parents=True)
    (plugin / "LocalExplorer.uplugin").write_text(json.dumps({
        "FileVersion": 3, "Version": 1, "VersionName": "1",
        "FriendlyName": "Local Explorer", "CanContainContent": True,
        "EnabledByDefault": False,
    }, indent=2) + "\n")
    desc.setdefault("Plugins", []).append({"Name": "LocalExplorer", "Enabled": True})
    project = root / "LoreCoast.uproject"
    project.write_text(json.dumps(desc, indent=2) + "\n")
    roles_dir = root / "Content" / DATA_FOLDER
    roles_dir.mkdir()
    for role, (revision, _) in maps.items():
        folder = Path(role, revision)
        copy_packages(local / "Content" / folder, plugin / "Content" / folder)
        shutil.copy2(local / f"{role}.txt", roles_dir / f"{role}.txt")
        display = local / f"{role}.display"
        if display.is_file():
            label = display.read_text(encoding="utf-8-sig").strip()
            if not label or len(label) > 48 or not label.isprintable() or len(label.encode()) > 256:
                raise ValueError(f"Invalid {role} display label")
            (roles_dir / f"{role}.display").write_text(label, encoding="utf-8")
    (roles_dir / "roles-v1.txt").write_text("1\n")
    with (root / "Config/DefaultGame.ini").open("a", encoding="utf-8") as config:
        config.write('\n[/Script/UnrealEd.ProjectPackagingSettings]\n')
        for role, (revision, _) in maps.items():
            config.write(f'+DirectoriesToAlwaysCook=(Path="/LocalExplorer/{role}/{revision}")\n')
        config.write(f'+DirectoriesToAlwaysStageAsUFS=(Path="{DATA_FOLDER}")\n')
    return project


def make_private_project(project_dir, work_dir, profile_id):
    """Assemble the project intended for signed Development packaging."""
    profile_id = str(uuid.UUID(profile_id)).upper()
    project = assemble_private_content_project(project_dir, work_dir)
    # UE adds -allowProvisioningUpdates to xcodebuild for automatic signing.
    # Pin the installed profile only in this copy for an offline Development signature.
    with (project.parent / "Config/DefaultEngine.ini").open("a", encoding="utf-8") as config:
        config.write("\n[/Script/MacTargetPlatform.XcodeProjectSettings]\n")
        config.write("bUseAutomaticCodeSigning=False\nIOSSigningIdentity=Apple Development\n")
        config.write(f"IOSProvisioningProfile_LoreCoast={profile_id}\n")
    return project


def _paths_in_containers(app, unrealpak, tmp):
    paths = set()
    for i, container in enumerate(sorted(app.rglob("*.utoc"))):
        if container.stem.lower() == "global":
            continue
        report = tmp / f"list-{i}.csv"
        subprocess.run([str(unrealpak), f"-ListContainer={container}", f"-Csv={report}"],
                       check=True, stdout=subprocess.DEVNULL)
        if not report.is_file():
            raise ValueError(f"UnrealPak did not enumerate {container.name}")
        with report.open(encoding="utf-8-sig", newline="") as handle:
            reader = csv.DictReader(handle)
            key = next((key for key in (reader.fieldnames or []) if key.strip().lower() == "filename"), None)
            if key is None:
                raise ValueError("Unrecognized IoStore listing")
            paths.update(row[key].replace("\\", "/").lower() for row in reader)
    return paths


def verify_private_contents(app, unrealpak):
    """Read the package itself to confirm each runtime mapping has cooked data."""
    with tempfile.TemporaryDirectory(prefix="lore-role-audit-") as folder:
        tmp = Path(folder)
        cooked = _paths_in_containers(app, unrealpak, tmp)
        if not cooked:
            raise ValueError("No cooked IoStore packages to verify")
        for i, pak in enumerate(app.rglob("*.pak")):
            # UnrealPak matches from each pak's common mount, which may itself
            # be the metadata folder. Filtering by basename works in both cases.
            target = tmp / f"ufs-{i}"
            for filename in ("roles-v1.txt", "explorer.txt", "sibling.txt"):
                subprocess.run([str(unrealpak), str(pak), "-Extract", str(target),
                                f"-Filter=*{filename}"], check=True, stdout=subprocess.DEVNULL)
        candidates = [path.parent for path in tmp.rglob("roles-v1.txt")]
        candidates += [path.parent for path in app.rglob("roles-v1.txt")
                       if path.parent.name.lower() == DATA_FOLDER.lower()]
        if len(candidates) != 1:
            raise ValueError("Missing or ambiguous packaged local-role marker")
        metadata = candidates[0]
        if (metadata / "roles-v1.txt").read_text().strip() != "1":
            raise ValueError("Unrecognized private role-mapping version")
        files = {source.name.lower(): source for source in metadata.iterdir()}
        for role in ROLES:
            path = files.get(f"{role.lower()}.txt")
            if not path:
                raise ValueError(f"Missing packaged {role} mapping")
            lines = path.read_text(encoding="utf-8-sig").splitlines()
            if len(lines) != 3:
                raise ValueError(f"Unreadable packaged {role} mapping")
            for object_path in lines[:2]:
                prefix = f"/LocalExplorer/{role}/"
                if not object_path.startswith(prefix):
                    raise ValueError(f"Unexpected packaged {role} mount")
                package = object_path.split(".")[0][len("/LocalExplorer/"):]
                suffix = ("/plugins/localexplorer/content/" + package + ".uasset").lower()
                if not any(item.endswith(suffix) for item in cooked):
                    raise ValueError(f"Missing cooked {role} mesh or animation")
    print("Verified both locally supplied role meshes, clips and UFS mappings in the signed app.")
