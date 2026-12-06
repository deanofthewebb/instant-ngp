#!/usr/bin/env bash
# Export a native Xcode project. This never signs or uploads a build.
set -euo pipefail

project_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
godot_bin="${GODOT_BIN:-godot}"
python_bin="${PYTHON_BIN:-python3}"
"$python_bin" "$project_dir/tools/prepare_ios_export.py" --check
if ! command -v "$godot_bin" >/dev/null 2>&1; then
  echo "Godot is missing. Install Godot 4.7.2 or set GODOT_BIN." >&2
  exit 1
fi
godot_version="$("$godot_bin" --headless --version 2>/dev/null)"
if [[ "$godot_version" != 4.7.2.stable* ]]; then
  echo "Use Godot 4.7.2 stable with its matching iOS template. Found: $godot_version" >&2
  exit 1
fi
export_root="${IOS_EXPORT_DIR:-$project_dir/build/ios}"
mkdir -p "$export_root"
export_root="$(cd -- "$export_root" && pwd)"
if [[ -e "$export_root/LoreCoast.xcodeproj" || -e "$export_root/LoreCoast" ]]; then
  echo "An export exists at $export_root. Set IOS_EXPORT_DIR to a new directory to preserve it." >&2
  exit 1
fi
stage="$(mktemp -d "${TMPDIR:-/tmp}/lore-coast-ios.XXXXXXXX")"
trap 'rm -rf -- "$stage"' EXIT
"$python_bin" "$project_dir/tools/prepare_ios_export.py" --stage "$stage"
"$godot_bin" --headless --path "$stage" --editor --import
"$godot_bin" --headless --path "$stage" --export-release iOS "$export_root/LoreCoast.ipa"
if [[ ! -f "$export_root/LoreCoast.xcodeproj/project.pbxproj" ]]; then
  echo "Godot did not produce the expected Xcode project." >&2
  exit 1
fi
echo "Native Xcode project: $export_root/LoreCoast.xcodeproj"
echo "Project-only export: no signed IPA or TestFlight upload was produced. Continue with docs/IOS_RELEASE.md on macOS."
