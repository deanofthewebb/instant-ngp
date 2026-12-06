#!/bin/bash
# Build the project and its materials before opening the playable Metal window.
set -euo pipefail
project_dir="$(cd "$(dirname "$0")/.." && pwd)"
project="$project_dir/LoreCoast.uproject"
engine_root="${UE_ROOT:-/Users/Shared/Epic Games/UE_5.8}"
build="$engine_root/Engine/Build/BatchFiles/Mac/Build.sh"
editor="$engine_root/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor"
if [[ ! -x "$build" || ! -x "$editor" ]]; then
    printf 'Unreal 5.8 Mac editor and build tools are required at %s. Set UE_ROOT to the engine installation.\n' "$engine_root" >&2
    exit 1
fi

"$build" LoreCoastEditor Mac Development "-Project=$project"
mkdir -p "$project_dir/Saved/Logs"
prepare_dir="$(mktemp -d "$project_dir/Saved/Logs/materials.XXXXXX")"
prepare_log="$prepare_dir/prepare.log"
prepare_args=(-AllowCommandletRendering -unattended -nop4 "-abslog=$prepare_log")
for option in "$@"; do
    if [[ "$option" == "-LoreCoastExplorer" ]]; then prepare_args+=("$option"); fi
done
"$editor" "$project" -run=pythonscript "-script=$project_dir/Content/Python/build_coast_materials.py" \
    "${prepare_args[@]}"
if ! grep -Fq 'Lore Coast terminal assets ready' "$prepare_log"; then
    printf 'Unreal did not confirm material preparation. See %s\n' "$prepare_log" >&2
    exit 1
fi
if [[ "${1:-}" == "--prepare-only" ]]; then
    exit 0
fi
exec "$editor" "$project" -game -windowed -ResX=1280 -ResY=960 -log "$@"
