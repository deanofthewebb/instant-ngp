"""Import the passenger catamaran with its authored, opaque PBR material slots."""

from pathlib import Path

import unreal

from coast_scans import import_source_asset, keep_authored_geometry


def import_ferry():
    project = Path(
        unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
    )
    source = project / "SourceArt/Terminal/SM_CoastFerry.glb"
    # The project's existing Materials cook root includes these dynamic assets.
    destination = "/Game/Coast/Materials/Props/Ferry"
    mesh = import_source_asset(source, destination, unreal.StaticMesh)
    keep_authored_geometry(mesh)
    slots = mesh.get_editor_property("static_materials")
    if len(slots) != 6:
        raise RuntimeError(f"Expected six ferry finishes; imported {len(slots)}.")
    for slot in slots:
        finish = slot.get_editor_property("material_interface")
        if not finish or not finish.get_path_name().startswith(destination + "/"):
            raise RuntimeError(
                f"Missing imported ferry finish on {slot.material_slot_name}."
            )

    bounds = mesh.get_bounding_box()
    length, beam = sorted(
        (bounds.max.x - bounds.min.x, bounds.max.y - bounds.min.y), reverse=True
    )
    if abs(length - 1490) > 2 or abs(beam - 550.9) > 2 or abs(bounds.min.z + 79) > 2:
        raise RuntimeError("Ferry import changed the vessel's size or waterline pivot.")
    if not unreal.EditorAssetLibrary.save_loaded_asset(mesh, only_if_is_dirty=False):
        raise RuntimeError("Could not save the ferry mesh.")
    unreal.log(
        f"Lore Coast ferry ready: {length:.0f} cm long, {beam:.0f} cm over fenders."
    )
