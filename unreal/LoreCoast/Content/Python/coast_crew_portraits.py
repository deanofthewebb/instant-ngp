"""Import checked-in Crew Album atlases before preview/cook. No runtime decoder."""
import hashlib
import json
import re
from pathlib import Path
import struct


def import_crew_portraits():
    import unreal
    from coast_scans import import_source_asset

    project=Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
    folder=project/"SourceArt/UI/CrewAlbum"
    manifest_bytes=(folder/"atlas-manifest.json").read_bytes()
    manifest=json.loads(manifest_bytes)
    if (manifest.get("schema"),manifest.get("portrait_count"),manifest.get("atlas_size"),manifest.get("page_count"))!=(1,100,1024,7):
        raise RuntimeError("Crew Album atlas manifest has unexpected layout/version")
    if [row["number"] for row in manifest["portraits"]]!=list(range(1,101)):
        raise RuntimeError("Crew Album atlas must contain all100 portrait regions")
    if len(manifest["pages"])!=7:
        raise RuntimeError("Crew Album requires all seven atlas pages")
    if manifest["portraits"][4]["source_png_sha256"]!=manifest["final_five_source_png_sha256"]:
        raise RuntimeError("Crew Album final Five provenance does not match its region")
    for row in manifest["portraits"]:
        index=row["number"]-1;slot=index%16
        expected=[(slot%4)*256+4,(slot//4)*256+4,248,248]
        if row["page"]!=index//16 or row["rect"]!=expected:
            raise RuntimeError(f"Crew Album region mismatch for {row['number']}")
        x,y,w,h=expected
        if row["uv"]!=[x/1024,y/1024,(x+w)/1024,(y+h)/1024]:
            raise RuntimeError(f"Crew Album UV mismatch for {row['number']}")

    destination="/Game/Coast/UI/CrewAlbum"
    library=unreal.EditorAssetLibrary
    library.make_directory(destination)
    for index,row in enumerate(manifest["pages"]):
        if row["page"]!=index or row["file"]!=f"T_CrewPortraits_{index:02d}.png":
            raise RuntimeError("Crew Album page order/name mismatch")
        source=folder/row["file"]
        data=source.read_bytes()
        if data[:8]!=b"\x89PNG\r\n\x1a\n" or struct.unpack(">IIBB",data[16:26])!=(1024,1024,8,6):
            raise RuntimeError(f"Crew Album source must be1024px RGBA: {source}")
        texture=import_source_asset(source,destination,unreal.Texture2D,expected_digest=row["sha256"])
        settings={
            "srgb":True,
            "compression_settings":unreal.TextureCompressionSettings.TC_DEFAULT,
            "compression_no_alpha":False,
            "lod_group":unreal.TextureGroup.TEXTUREGROUP_UI,
            "mip_gen_settings":unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS,
            "never_stream":True,
            "virtual_texture_streaming":False,
            "max_texture_size":1024,
            "lod_bias":0,
            "filter":unreal.TextureFilter.TF_BILINEAR,
            "address_x":unreal.TextureAddress.TA_CLAMP,
            "address_y":unreal.TextureAddress.TA_CLAMP,
        }
        for name,value in settings.items():
            if texture.get_editor_property(name)!=value:
                texture.set_editor_property(name,value)
        # Texture2D's Dimensions asset tag is populated from the imported source.
        # Its render resource may still show the placeholder during async encoding.
        asset_data = unreal.AssetRegistryHelpers.create_asset_data(texture)
        dimensions = asset_data.get_tag_value("Dimensions")
        if not re.fullmatch(r"1024\s*[xX×]\s*1024", str(dimensions).strip()):
            raise RuntimeError(f"{source.stem}: expected imported dimensions 1024x1024, got {dimensions!r}")
        library.set_metadata_tag(texture,"CoastCrewAtlasManifestSHA256",hashlib.sha256(manifest_bytes).hexdigest())
        library.set_metadata_tag(texture,"CoastCrewPortraitCount",str(min(16,100-index*16)))
        if not library.save_loaded_asset(texture,only_if_is_dirty=False):
            raise RuntimeError(f"Could not save Crew Album atlas {source.stem}")
    unreal.log("Lore Coast Crew Album atlases ready:100 portraits across7 cooked texture pages")
