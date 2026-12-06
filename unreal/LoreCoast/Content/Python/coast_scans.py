"""Import the terminal's source art into generated Unreal packages."""
import hashlib
import json
from pathlib import Path

import unreal


def import_source_asset(filename, destination, asset_class, expected_digest=None, options=None):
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
    if options is not None:
        task.options = options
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


def prepare_surface(surface_name):
    comp = unreal.TextureCompressionSettings
    maps = (
        ("BaseColor", True, comp.TC_DEFAULT),
        ("Normal", False, comp.TC_NORMALMAP),
        ("ORM", False, comp.TC_MASKS),
    )
    source = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())) / "SourceArt" / "Surfaces" / surface_name
    manifest = json.loads((source.parent / "sources.json").read_text(encoding="utf-8"))
    destination = f"/Game/Coast/Materials/Scans/{surface_name}"
    textures = {}
    for name, srgb, compression in maps:
        filename = source / f"{name}.jpg"
        asset_path = f"{destination}/{name}"
        texture = import_source_asset(filename, destination, unreal.Texture2D,
                                      manifest[surface_name]["maps"][name]["sha256"])
        settings = {"compression_settings": compression, "srgb": srgb}
        if name == "Normal":  # Source normals already use Unreal's DirectX convention.
            settings["flip_green_channel"] = False
        for key, value in settings.items():
            if texture.get_editor_property(key) != value:
                texture.set_editor_property(key, value)
        if not unreal.EditorAssetLibrary.save_loaded_asset(texture, only_if_is_dirty=False):
            raise RuntimeError(f"Could not save {asset_path}")
        textures[name] = texture
    return textures


def connect_surface(material, textures, uv):
    library = unreal.MaterialEditingLibrary
    props = unreal.MaterialProperty
    samp = unreal.MaterialSamplerType
    outputs_by_map = (
        ("BaseColor", samp.SAMPLERTYPE_COLOR, (("RGB", props.MP_BASE_COLOR),)),
        ("Normal", samp.SAMPLERTYPE_NORMAL, (("RGB", props.MP_NORMAL),)),
        ("ORM", samp.SAMPLERTYPE_MASKS,
         (("R", props.MP_AMBIENT_OCCLUSION), ("G", props.MP_ROUGHNESS), ("B", props.MP_METALLIC))),
    )
    samples = {}
    for row, (name, sampler, outputs) in enumerate(outputs_by_map):
        texture = textures[name]
        asset_path = texture.get_path_name()
        sample = library.create_material_expression(material, unreal.MaterialExpressionTextureSample, -380, row * 240)
        sample.set_editor_property("texture", texture)
        sample.set_editor_property("sampler_type", sampler)
        if not library.connect_material_expressions(uv, "", sample, "UVs"):
            raise RuntimeError(f"Could not connect UVs for {asset_path}")
        samples[name] = sample
        for channel, prop in outputs:
            if not library.connect_material_property(sample, channel, prop):
                raise RuntimeError(f"Could not connect {asset_path}.{channel} to {prop}")
    return samples
