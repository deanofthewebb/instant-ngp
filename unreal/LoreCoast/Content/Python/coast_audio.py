"""Import the original ferry signal for spatial playback from the wheelhouse."""
import hashlib
from pathlib import Path


def import_ferry_answer():
    import unreal

    project = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
    source = project / "SourceArt" / "Audio" / "S_FerryAnswer.wav"
    digest = hashlib.sha256(source.read_bytes()).hexdigest()
    folder = "/Game/Coast/Audio"
    package = folder + "/" + source.stem
    library = unreal.EditorAssetLibrary
    asset = library.load_asset(package) if library.does_asset_exist(package) else None
    if asset and library.get_metadata_tag(asset, "CoastSourceSHA256") == digest:
        return
    task = unreal.AssetImportTask()
    task.filename = str(source)
    task.destination_path = folder
    task.automated = True
    task.replace_existing = bool(asset)
    task.save = True
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    sound = library.load_asset(package)
    if not isinstance(sound, unreal.SoundWave) or abs(sound.duration - 1.38) > .05:
        raise RuntimeError("Failed to import the 1.38 second ferry answer")
    library.set_metadata_tag(sound, "CoastSourceSHA256", digest)
    if not library.save_loaded_asset(sound, only_if_is_dirty=False):
        raise RuntimeError("Could not save the ferry answer")
