"""Prepare optional local role packages in the development-only mount under Saved."""
import hashlib
import json
import math
import struct
from pathlib import Path

import unreal


def source_digest(source):
    data = source.read_bytes()
    if len(data) < 20 or data[:4] != b"glTF" or data[16:20] != b"JSON":
        raise ValueError(f"{source.name} must be a self-contained glTF 2.0 binary")
    version, total, length = struct.unpack_from("<III", data, 4)
    if version != 2 or total != len(data) or 20 + length > total:
        raise ValueError(f"Invalid glTF binary: {source.name}")
    model = json.loads(data[20:20 + length])
    if not model.get("skins") or not model.get("meshes"):
        raise ValueError(f"Missing skinned geometry in {source.name}")
    walks = [clip for clip in model.get("animations", [])
             if "walk" in clip.get("name", "").lower() and clip.get("channels")]
    if len(walks) != 1:
        raise ValueError(f"{source.name} requires one named Walk clip")
    if any("uri" in resource and not resource["uri"].startswith("data:")
           for group in ("images", "buffers") for resource in model.get(group, [])):
        raise ValueError(f"External image or buffer in {source.name}")
    return hashlib.sha256(data).hexdigest(), len(model["animations"])


def find_role_assets(destination, single_clip):
    library = unreal.EditorAssetLibrary
    packages = library.list_assets(destination, recursive=True, include_folder=False)
    objects = [library.load_asset(path) for path in packages]
    meshes = [asset for asset in objects if isinstance(asset, unreal.SkeletalMesh)]
    if len(meshes) != 1:
        return None
    mesh = meshes[0]
    skeleton = mesh.get_editor_property("skeleton")
    clips = [asset for asset in objects if isinstance(asset, unreal.AnimSequence)
             and skeleton and asset.get_editor_property("skeleton") == skeleton
             and asset.get_play_length() > 0]
    # Interchange can assign the source filename to a lone animation.
    if not single_clip or len(clips) != 1:
        clips = [clip for clip in clips if "walk" in clip.get_name().lower()]
    return (mesh, clips[0]) if len(clips) == 1 else None


def prepare_roles():
    saved = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()))
    local = saved / "PrivateExplorer"
    for role in ("Explorer", "Sibling"):
        source = local / "Source" / f"{role}.glb"
        manifest = local / f"{role}.txt"
        if not source.is_file():
            manifest.unlink(missing_ok=True)
            if role == "Explorer":
                raise FileNotFoundError(f"Missing local role source: {source}")
            continue
        digest, clip_count = source_digest(source)
        destination = f"/LocalExplorer/{role}/R_{digest[:16]}"
        library = unreal.EditorAssetLibrary
        if not library.does_directory_exist(destination) and not library.make_directory(destination):
            raise RuntimeError("Local role mount is unavailable")
        found = find_role_assets(destination, clip_count == 1)
        if found is None:
            task = unreal.AssetImportTask()
            task.set_editor_property("filename", str(source))
            task.set_editor_property("destination_path", destination)
            task.set_editor_property("automated", True)
            task.set_editor_property("replace_existing", True)
            task.set_editor_property("save", True)
            unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
            found = find_role_assets(destination, clip_count == 1)
        if found is None:
            raise RuntimeError(f"Could not resolve one skeletal mesh and its Walk clip for {role}")
        mesh, walk = found
        if not library.save_directory(destination, only_if_is_dirty=True, recursive=True):
            raise RuntimeError(f"Could not save local {role} packages")
        cycle_file = source.with_suffix(".stride")
        stride = float(cycle_file.read_text().strip()) if cycle_file.is_file() else 39.0
        if not math.isfinite(stride) or not 5 <= stride <= 300:
            raise ValueError("Stride must be plant-to-plant cycle length in centimetres (5–300)")
        pending = manifest.with_suffix(".tmp")
        pending.write_text(f"{mesh.get_path_name()}\n{walk.get_path_name()}\n{stride}\n", encoding="utf-8")
        pending.replace(manifest)
        unreal.log(f"Local role prepared: {role}")
