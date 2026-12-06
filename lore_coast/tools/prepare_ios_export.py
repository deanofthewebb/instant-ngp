#!/usr/bin/env python3
"""Stage an iOS export without writing account settings into the source tree."""

from __future__ import annotations

import argparse
import os
from pathlib import Path
import re
import shutil


def fail(message: str) -> None:
    raise SystemExit(f"iOS export: {message}")


def validate_settings() -> dict[str, str]:
    team = os.environ.get("IOS_TEAM_ID", "")
    bundle = os.environ.get("IOS_BUNDLE_ID", "")
    version = os.environ.get("IOS_VERSION", "0.1.0")
    build = os.environ.get("IOS_BUILD_NUMBER", "1")
    if not re.fullmatch(r"[A-Z0-9]{10}", team):
        fail("set IOS_TEAM_ID to your real 10-character Apple Developer Team ID.")
    if not re.fullmatch(r"[A-Za-z][A-Za-z0-9-]*(?:\.[A-Za-z0-9-]+){2,}", bundle):
        fail("set IOS_BUNDLE_ID to the registered reverse-DNS identifier for this app.")
    if bundle in {"com.lorecoast.playground", "com.example.game"}:
        fail("the checked-in bundle identifier is a placeholder; supply your registered app identifier.")
    if not re.fullmatch(r"\d+\.\d+\.\d+", version):
        fail("IOS_VERSION must have three numeric components, for example 0.1.0.")
    if not re.fullmatch(r"[1-9]\d*", build):
        fail("IOS_BUILD_NUMBER must be a positive integer, increased for each upload.")
    return {"application/app_store_team_id": team,
            "application/bundle_identifier": bundle,
            "application/short_version": version,
            "application/version": build}


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--stage", type=Path, help="New, empty output directory for the staged project")
    parser.add_argument("--check", action="store_true", help="Validate export settings only")
    args = parser.parse_args()
    settings = validate_settings()
    root = Path(__file__).resolve().parents[1]
    if not (root / "project.godot").is_file():
        fail("project.godot is missing.")
    template = os.environ.get("GODOT_IOS_TEMPLATE", "")
    if template:
        template_path = Path(template).expanduser().resolve()
        if not template_path.is_file() or template_path.suffix != ".zip":
            fail("GODOT_IOS_TEMPLATE must point to the matching Godot ios.zip export template.")
        if any(char in str(template_path) for char in ('"', '\n', '\r')):
            fail("the template path contains unsupported characters.")
        settings["custom_template/debug"] = str(template_path)
        settings["custom_template/release"] = str(template_path)
    if args.check:
        print("iOS settings are valid. No Apple account access or signing was attempted.")
        return
    if args.stage is None:
        parser.error("--stage or --check is required")
    stage = args.stage.resolve()
    if stage == root or stage in root.parents or root in stage.parents:
        fail("staging must be outside the source tree and must not replace its parent.")
    if stage.exists() and any(stage.iterdir()):
        fail("staging directory must be empty.")
    shutil.copytree(root, stage, dirs_exist_ok=True,
                    ignore=shutil.ignore_patterns(".godot", ".git", "build", ".export-staging", "__pycache__"))
    preset_path = stage / "export_presets.cfg"
    preset = preset_path.read_text()
    before, options = preset.split("[preset.0.options]", 1)
    boundary = options.find("\n[preset.")
    suffix = options[boundary:] if boundary >= 0 else ""
    options = options[:boundary] if boundary >= 0 else options
    for key, value in settings.items():
        pattern = rf'^{re.escape(key)}="[^"\n]*"$'
        options, count = re.subn(pattern, lambda _: f'{key}="{value}"', options, flags=re.MULTILINE)
        if count != 1:
            fail(f"expected one preset setting for {key}, found {count}.")
    preset_path.write_text(before + "[preset.0.options]" + options + suffix)
    print(f"Staged project at {stage}; source preset remains unchanged.")


if __name__ == "__main__":
    main()
