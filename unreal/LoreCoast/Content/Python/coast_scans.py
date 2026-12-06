"""Import the terminal's source art into generated Unreal packages."""
import hashlib
import json
from pathlib import Path

import unreal


def import_source_asset(filename, destination, asset_class, expected_digest=None):
    digest = hashlib.sha256(filename.read_bytes()).hexdigest()
    if expected_digest is not None and digest != expected_digest:
        raise ValueError(f"Source checksum mismatch: {filename}")

    assets = unreal.EditorAssetLibrary
    asset_path = f"{destination}/{filename.stem}"
    if assets.does_asset_exist(asset_path):
        existing = assets.load_asset(asset_path)
        if not isinstance(existing, asset_class):
            raise TypeError(f"Expected {asset_class.__name__} at {asset_path}")
        if assets.get_metadata_tag(existing, "CoastSourceSHA256") == digest:
            return existing

    task = unreal.AssetImportTask()
    task.filename = str(filename)
    task.destination_path = destination
    task.automated = True
    task.replace_existing = True
    task.save = True
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    matches = [asset for asset in task.get_objects() if isinstance(asset, asset_class)]
    if len(matches) != 1:
        raise RuntimeError(f"Expected one {asset_class.__name__} from {filename}, got {len(matches)}")
    asset = matches[0]
    if asset.get_path_name().split(".")[0] != asset_path:
        if not assets.rename_loaded_asset(asset, asset_path):
            raise RuntimeError(f"Could not name the imported asset {asset_path}")
    # The caller saves after checking the mesh or applying texture settings.
    assets.set_metadata_tag(asset, "CoastSourceSHA256", digest)
    return asset


def keep_authored_geometry(mesh):
    # These mobile meshes were simplified by the artists. Keep the full face,
    # palm silhouette and vessel rails on both conventional and desktop renderers.
    editor = unreal.get_default_object(unreal.StaticMeshEditorSubsystem)
    settings = editor.get_nanite_settings(mesh)
    if settings.enabled:
        settings.enabled = False
        editor.set_nanite_settings(mesh, settings, True)


def import_surface(material, surface_name, uv=None):
    library = unreal.MaterialEditingLibrary
    props = unreal.MaterialProperty
    samp = unreal.MaterialSamplerType
    comp = unreal.TextureCompressionSettings
    maps = (
        ("BaseColor", True, comp.TC_DEFAULT, samp.SAMPLERTYPE_COLOR, (("RGB", props.MP_BASE_COLOR),)),
        ("Normal", False, comp.TC_NORMALMAP, samp.SAMPLERTYPE_NORMAL, (("RGB", props.MP_NORMAL),)),
        ("ORM", False, comp.TC_MASKS, samp.SAMPLERTYPE_MASKS,
         (("R", props.MP_AMBIENT_OCCLUSION), ("G", props.MP_ROUGHNESS), ("B", props.MP_METALLIC))),
    )
    source = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())) / "SourceArt" / "Surfaces" / surface_name
    manifest = json.loads((source.parent / "sources.json").read_text(encoding="utf-8"))
    destination = f"/Game/Coast/Materials/Scans/{surface_name}"
    samples = {}
    for row, (name, srgb, compression, sampler, outputs) in enumerate(maps):
        filename = source / f"{name}.jpg"
        asset_path = f"{destination}/{name}"
        texture = import_source_asset(filename, destination, unreal.Texture2D,
                                      manifest[surface_name]["maps"][name]["sha256"])
        texture.set_editor_property("compression_settings", compression)
        texture.set_editor_property("srgb", srgb)
        if name == "Normal":
            # The source normals already use Unreal's DirectX convention.
            texture.set_editor_property("flip_green_channel", False)
        if not unreal.EditorAssetLibrary.save_loaded_asset(texture, only_if_is_dirty=False):
            raise RuntimeError(f"Could not save {asset_path}")
        sample = library.create_material_expression(material, unreal.MaterialExpressionTextureSample, -380, row * 240)
        sample.set_editor_property("texture", texture)
        sample.set_editor_property("sampler_type", sampler)
        if uv is not None and not library.connect_material_expressions(uv, "", sample, "UVs"):
            raise RuntimeError(f"Could not connect UVs for {asset_path}")
        samples[name] = sample
        for channel, prop in outputs:
            if not library.connect_material_property(sample, channel, prop):
                raise RuntimeError(f"Could not connect {asset_path}.{channel} to {prop}")
    return samples
