"""Import the terminal's CC0 source maps into the Unreal Editor material graph."""
from pathlib import Path

import unreal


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
    destination = f"/Game/Coast/Materials/Scans/{surface_name}"
    samples = {}
    for row, (name, srgb, compression, sampler, outputs) in enumerate(maps):
        filename = source / f"{name}.jpg"
        if not filename.is_file():
            raise FileNotFoundError(filename)
        asset_path = f"{destination}/{name}"
        texture = unreal.EditorAssetLibrary.load_asset(asset_path) if unreal.EditorAssetLibrary.does_asset_exist(asset_path) else None
        if texture is None:
            task = unreal.AssetImportTask()
            task.filename = str(filename)
            task.destination_path = destination
            task.automated = True
            task.save = True
            unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
            texture = next((obj for obj in task.get_objects() if isinstance(obj, unreal.Texture2D)), None)
        if not isinstance(texture, unreal.Texture2D):
            raise RuntimeError(f"Expected Texture2D at {asset_path}")
        texture.set_editor_property("compression_settings", compression)
        texture.set_editor_property("srgb", srgb)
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
