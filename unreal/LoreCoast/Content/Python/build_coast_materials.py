"""Generate the terminal materials in the Unreal Editor before preview or cook.

Run from the project's editor Python console or with -ExecutePythonScript.
The /Game/Coast/Materials/M_Coast* assets are generated from this source.
"""
from pathlib import Path

import unreal

from coast_scans import import_surface


DIRECTORY = "/Game/Coast/Materials"
GRAPH = unreal.MaterialEditingLibrary
PROP = unreal.MaterialProperty
OUTPUT = unreal.CustomMaterialOutputType


def node(material, kind, x, y, **properties):
    result = GRAPH.create_material_expression(material, kind, x, y)
    for key, value in properties.items():
        result.set_editor_property(key, value)
    return result


def connect(source, output, destination, pin):
    if not GRAPH.connect_material_expressions(source, output, destination, pin):
        raise RuntimeError(f"Could not connect {source.get_name()} to {destination.get_name()}.{pin}")


def publish(source, prop, output=""):
    if not GRAPH.connect_material_property(source, output, prop):
        raise RuntimeError(f"Could not connect {source.get_name()} to {prop}")


def expression(material, name, output_type, code, inputs, x, y):
    pins = []
    for label, _, _ in inputs:
        pin = unreal.CustomInput()
        pin.set_editor_property("input_name", label)
        pins.append(pin)
    result = node(material, unreal.MaterialExpressionCustom, x, y, description=name,
                  code=code, output_type=output_type, inputs=pins)
    for label, source, source_pin in inputs:
        connect(source, source_pin, result, label)
    return result


def scalar(material, name, default, y):
    return node(material, unreal.MaterialExpressionScalarParameter, -650, y,
                parameter_name=name, default_value=default)


def finish(material):
    color = node(material, unreal.MaterialExpressionVectorParameter, -680, -240,
                 parameter_name="Color", default_value=unreal.LinearColor(.6, .55, .45, 1))
    publish(color, PROP.MP_BASE_COLOR, "RGB")
    publish(scalar(material, "Roughness", .53, 0), PROP.MP_ROUGHNESS)
    publish(scalar(material, "Metallic", 0., 220), PROP.MP_METALLIC)
    emission = node(material, unreal.MaterialExpressionMultiply, -240, 410)
    connect(color, "RGB", emission, "A")
    connect(scalar(material, "Glow", 0., 410), "", emission, "B")
    publish(emission, PROP.MP_EMISSIVE_COLOR)


def scanned(material, kind):
    pos = node(material, unreal.MaterialExpressionWorldPosition, -1120, -310)
    # Choose the dominant geometric projection in the pixel shader. Sampling the
    # normal map itself to choose the axis would introduce a material dependency cycle.
    uv = expression(material, "Metered surface coordinates", OUTPUT.CMOT_FLOAT2, """
float3 N = abs(cross(ddx(WorldCm), ddy(WorldCm)));
float2 meters = N.z >= max(N.x, N.y) ? WorldCm.xy :
                (N.x >= N.y ? float2(WorldCm.y, -WorldCm.z) : float2(WorldCm.x, -WorldCm.z));
return meters / TileCm;
""", [("WorldCm", pos, ""), ("TileCm", scalar(material, "TileSizeCm",
           145. if kind == "Terrazzo" else 190., -590), "")], -750, -300)
    samples = import_surface(material, kind, uv=uv)
    if kind != "Terrazzo" or not samples:
        return
    # Smooth, wide irregular patches across the original scan. The aggregate and
    # physical relief remain continuous across the drier edge and wet center.
    wetness = expression(material, "Rain collecting in shallow depressions", OUTPUT.CMOT_FLOAT1, """
float2 q = WorldCm.xy * float2(.018, .023);
float low = sin(q.x + .72*sin(q.y)) + .69*cos(q.y * .87 - q.x * .61);
return smoothstep(.50, 1.16, low);
""", [("WorldCm", pos, "")], -375, -540)
    damp = expression(material, "Darken the wet aggregate", OUTPUT.CMOT_FLOAT3,
                      "return BaseTint * lerp(1., .67, Wet);",
                      [("BaseTint", samples["BaseColor"], "RGB"), ("Wet", wetness, "")], 0, -150)
    gloss = expression(material, "Remaining water film", OUTPUT.CMOT_FLOAT1,
                       "return lerp(DryGloss, max(.10, DryGloss*.24), Wet);",
                       [("DryGloss", samples["ORM"], "G"), ("Wet", wetness, "")], 0, 180)
    publish(damp, PROP.MP_BASE_COLOR)
    publish(gloss, PROP.MP_ROUGHNESS)


def water(material):
    pos = node(material, unreal.MaterialExpressionWorldPosition, -860, -180)
    time = node(material, unreal.MaterialExpressionTime, -860, 70)
    # Two crossing capillary trains vary the reflection. Use opaque lit shading
    # and ordinary specular highlights to avoid a second underwater scene pass.
    normal = expression(material, "Crossing harbor ripples", OUTPUT.CMOT_FLOAT3, """
float2 uv = WorldCm.xy;
float a = sin(dot(uv,float2(.029,.085)) + T*.93);
float b = cos(dot(uv,float2(-.072,.026)) - T*1.16);
float filterWeight = saturate(1.0 - max(length(ddx(uv)),length(ddy(uv))) * .033);
return normalize(float3((a*.077 + b*.041)*filterWeight,
                        (a*.119 - b*.064)*filterWeight, 1.));
""", [("WorldCm", pos, ""), ("T", time, "")], -310, -100)
    publish(normal, PROP.MP_NORMAL)
    finish(material)


def sky(material):
    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    pos = node(material, unreal.MaterialExpressionWorldPosition, -750, -140)
    sky_color = expression(material, "Coastal evening sky", OUTPUT.CMOT_FLOAT3, """
float up = saturate((WorldCm.z + 75.) / 3000.);
float west = 1. - smoothstep(0., 1., abs((WorldCm.x-1800.) / 5200.));
float3 horizon = lerp(float3(.35,.465,.535),float3(.82,.525,.385),west);
float3 zenith = float3(.055,.119,.217);
return lerp(horizon, zenith, smoothstep(0., .95, up));
""", [("WorldCm", pos, "")], -270, -140)
    publish(sky_color, PROP.MP_EMISSIVE_COLOR)


def palm(material):
    material.set_editor_property("two_sided", True)
    vertex = node(material, unreal.MaterialExpressionVertexColor, -400, -120)
    publish(vertex, PROP.MP_BASE_COLOR, "RGB")
    publish(scalar(material, "Roughness", .66, 100), PROP.MP_ROUGHNESS)


def import_palm():
    destination = f"{DIRECTORY}/Props"
    name = "SM_CoastPalm"
    asset_path = f"{destination}/{name}"
    if unreal.EditorAssetLibrary.does_asset_exist(asset_path):
        return
    project = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
    task = unreal.AssetImportTask()
    task.filename = str(project / "SourceArt" / "Terminal" / (name + ".glb"))
    task.destination_path = destination
    task.automated = True
    task.save = True
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    meshes = [obj for obj in task.get_objects() if isinstance(obj, unreal.StaticMesh)]
    if len(meshes) != 1:
        raise RuntimeError(f"Expected one terminal palm StaticMesh, got {len(meshes)}")
    mesh = meshes[0]
    if mesh.get_path_name().split(".")[0] != asset_path:
        if not unreal.EditorAssetLibrary.rename_loaded_asset(mesh, asset_path):
            raise RuntimeError(f"Could not name palm mesh {asset_path}")
    if not unreal.EditorAssetLibrary.save_loaded_asset(mesh, only_if_is_dirty=False):
        raise RuntimeError(f"Could not save {asset_path}")


def build():
    unreal.EditorAssetLibrary.make_directory(DIRECTORY)
    builders = (
        ("M_CoastFinish", finish),
        ("M_CoastTerrazzo", lambda mat: scanned(mat, "Terrazzo")),
        ("M_CoastSandstone", lambda mat: scanned(mat, "Sandstone")),
        ("M_CoastWater", water),
        ("M_CoastSky", sky),
        ("M_CoastPalm", palm),
    )
    for name, builder in builders:
        path = f"{DIRECTORY}/{name}"
        if unreal.EditorAssetLibrary.does_asset_exist(path):
            material = unreal.EditorAssetLibrary.load_asset(path)
            if not isinstance(material, unreal.Material):
                raise TypeError(f"Expected generated material at {path}")
            GRAPH.delete_all_material_expressions(material)
        else:
            material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
                name, DIRECTORY, unreal.Material, unreal.MaterialFactoryNew())
            if material is None:
                raise RuntimeError(f"Could not create {path}")
        builder(material)
        GRAPH.set_material_usage(material, unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
        GRAPH.recompile_material(material)
        if not unreal.EditorAssetLibrary.save_loaded_asset(material, only_if_is_dirty=False):
            raise RuntimeError(f"Could not save {path}")
        unreal.log(f"Lore Coast material prepared: {path}")
    import_palm()


if __name__ == "__main__":
    build()
