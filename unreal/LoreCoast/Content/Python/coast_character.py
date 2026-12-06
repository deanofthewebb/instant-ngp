"""Import the grounded, single-cell One art study with its authored PBR materials."""
import hashlib
import json
import struct
from pathlib import Path


NAME = "SM_CoastOne_Face03"
DESTINATION = "/Game/Coast/Characters/One"
PACKAGE = f"{DESTINATION}/{NAME}"


def read_source(data):
    if len(data) < 20:
        raise ValueError("One's GLB is truncated")
    magic, version, size, json_size, chunk_type = struct.unpack_from("<4sIII4s", data)
    if (magic, version, size, chunk_type) != (b"glTF", 2, len(data), b"JSON"):
        raise ValueError("Expected a binary glTF 2.0 character")
    end = 20 + json_size
    if end + 8 > len(data):
        raise ValueError("One's GLB has no embedded mesh buffer")
    bin_size, bin_type = struct.unpack_from("<I4s", data, end)
    if bin_type != b"BIN\x00" or end + 8 + bin_size != len(data):
        raise ValueError("One's embedded mesh buffer is truncated")
    gltf = json.loads(data[20:end])
    for resource in gltf["buffers"] + gltf.get("images", []):
        if "uri" in resource and not resource["uri"].startswith("data:"):
            raise ValueError(f"One's GLB has an external dependency: {resource['uri']}")
    if len(gltf["meshes"]) != 1:
        raise ValueError("One must export as one joined StaticMesh with separate material slots")
    positions = {}
    for primitive in gltf["meshes"][0]["primitives"]:
        name = gltf["materials"][primitive["material"]]["name"]
        accessor = gltf["accessors"][primitive["attributes"]["POSITION"]]
        positions.setdefault(name, []).append(accessor)
    cells = positions.get("One_Body", [])
    if len(cells) != 1 or any(abs(high - low - .80) > .01 for low, high in zip(cells[0]["min"], cells[0]["max"])):
        raise ValueError("One_Body must represent a single 80 cm cell")
    if "One_Numberling" not in positions or "One_Sclera" not in positions:
        raise ValueError("One is missing the authored numeral or eye")
    floor_m = min(pos["min"][1] for group in positions.values() for pos in group)
    top_m = max(pos["max"][1] for group in positions.values() for pos in group)
    if abs(floor_m) > .01:
        raise ValueError("One's pivot must be on the ground between the feet")
    return set(positions), (top_m - floor_m) * 100.


def import_one():
    import unreal

    project = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
    source = project / "SourceArt" / "Characters" / (NAME + ".glb")
    data = source.read_bytes()
    materials, height_cm = read_source(data)
    digest = hashlib.sha256(data).hexdigest()
    assets = unreal.EditorAssetLibrary
    mesh = assets.load_asset(PACKAGE) if assets.does_asset_exist(PACKAGE) else None
    if mesh is not None and not isinstance(mesh, unreal.StaticMesh):
        raise TypeError(f"Expected a StaticMesh at {PACKAGE}")

    if mesh is None or assets.get_metadata_tag(mesh, "CoastSourceSHA256") != digest:
        pipeline = unreal.InterchangeGenericAssetsPipeline()
        pipeline.use_source_name_for_asset = True
        pipeline.scene_name_sub_folder = False
        # Honor any material edits made in this character directory on reimport.
        pipeline.material_pipeline.reuse_existing_materials = True
        pipeline.material_pipeline.search_location = unreal.InterchangeMaterialSearchLocation.LOCAL
        pipeline.material_pipeline.create_new_materials = True
        pipeline.material_pipeline.identify_duplicate_materials = False
        options = unreal.InterchangePipelineStackOverride()
        options.add_pipeline(pipeline)
        gltf_pipeline = unreal.InterchangeGLTFPipeline()
        options.add_pipeline(gltf_pipeline)
        task = unreal.AssetImportTask()
        task.filename = str(source)
        task.destination_path = DESTINATION
        task.automated = True
        task.replace_existing = mesh is not None
        task.save = True
        task.options = options
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        meshes = [obj for obj in task.get_objects() if isinstance(obj, unreal.StaticMesh)]
        if len(meshes) != 1 or meshes[0].get_path_name() != f"{PACKAGE}.{NAME}":
            raise RuntimeError(f"Expected one mesh at {PACKAGE}; got {[obj.get_path_name() for obj in meshes]}")
        mesh = meshes[0]

    # Check the imported result, including the imported bindings that supply the
    # face, pupil and numeral. Empty/default slots can look plausible at a glance.
    slots = mesh.get_editor_property("static_materials")
    if len(slots) != len(materials):
        raise RuntimeError(f"One imported with {len(slots)} material slots; expected {len(materials)}")
    for slot in slots:
        material = slot.get_editor_property("material_interface")
        if not material or not material.get_path_name().startswith(DESTINATION + "/"):
            raise RuntimeError(f"One is missing its authored material for {slot.material_slot_name}")
    bounds = mesh.get_bounding_box()
    if abs(bounds.min.z) > 1. or abs(bounds.max.z - bounds.min.z - height_cm) > 1.:
        raise RuntimeError(f"One has incorrect imported scale or pivot; expected a grounded {height_cm:.1f} cm mesh")
    assets.set_metadata_tag(mesh, "CoastSourceSHA256", digest)
    if not assets.save_loaded_asset(mesh, only_if_is_dirty=False):
        raise RuntimeError(f"Could not save {PACKAGE}")
    unreal.log(f"Lore Coast One mesh ready: {PACKAGE} ({height_cm:.1f} cm, {len(slots)} material slots)")
