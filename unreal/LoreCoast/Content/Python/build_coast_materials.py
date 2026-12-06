"""Generate the terminal materials in the Unreal Editor before preview or cook.

Run in the editor or with -run=pythonscript -AllowCommandletRendering.
The /Game/Coast/Materials/M_Coast* assets are generated from this source.
"""
from pathlib import Path

import unreal

from coast_character import import_one
from coast_group_character import import_group_studies
from coast_audio import import_ferry_answer
from coast_crew_portraits import import_crew_portraits
from coast_ferry import import_ferry
from coast_scans import import_source_asset, import_surface, keep_authored_geometry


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


def terminal_position(material, x, y):
    # The stage is within 100 m of the origin. Keep its absolute centimeter
    # coordinates stable as the camera moves, and feed float3 to the custom HLSL.
    world = node(material, unreal.MaterialExpressionWorldPosition, x - 200, y)
    position = node(material, unreal.MaterialExpressionTruncateLWC, x, y)
    connect(world, "", position, "")
    return position


def finish(material):
    color = node(material, unreal.MaterialExpressionVectorParameter, -680, -240,
                 parameter_name="Color", default_value=unreal.LinearColor(.6, .55, .45, 1))
    publish(color, PROP.MP_BASE_COLOR)
    publish(scalar(material, "Roughness", .53, 0), PROP.MP_ROUGHNESS)
    publish(scalar(material, "Metallic", 0., 220), PROP.MP_METALLIC)
    emission = node(material, unreal.MaterialExpressionMultiply, -240, 410)
    connect(color, "", emission, "A")
    connect(scalar(material, "Glow", 0., 410), "", emission, "B")
    publish(emission, PROP.MP_EMISSIVE_COLOR)


def scanned(material, kind):
    pos = terminal_position(material, -1120, -310)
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
    if kind != "Terrazzo":
        return
    # Rain collects beside the mapped bronze drain and the exposed seawall.
    # The encounter, arcade and path under the canopy stay dry.
    wetness = expression(material, "Rain collecting in shallow depressions", OUTPUT.CMOT_FLOAT1, """
float2 drain = float2(292., clamp(WorldCm.y, -155., 485.));
float runoff = 1. - smoothstep(8., 46., distance(WorldCm.xy, drain));
float harborEdge = smoothstep(465., 520., WorldCm.x);
float top = 1. - smoothstep(.5, 3., abs(WorldCm.z));
float2 q = (WorldCm.xy - float2(292., 0.)) * float2(.018, .023);
float low = sin(q.x + .72*sin(q.y)) + .69*cos(q.y * .87 - q.x * .61);
return top * max(runoff, harborEdge) * smoothstep(-.65, .30, low);
""", [("WorldCm", pos, "")], -375, -540)
    damp = expression(material, "Darken the wet aggregate", OUTPUT.CMOT_FLOAT3,
                      "return BaseTint * lerp(1., .80, Wet);",
                      [("BaseTint", samples["BaseColor"], "RGB"), ("Wet", wetness, "")], 0, -150)
    gloss = expression(material, "Remaining water film", OUTPUT.CMOT_FLOAT1,
                       "return lerp(DryGloss, clamp(DryGloss*.32, .18, .35), Wet);",
                       [("DryGloss", samples["ORM"], "G"), ("Wet", wetness, "")], 0, 180)
    publish(damp, PROP.MP_BASE_COLOR)
    publish(gloss, PROP.MP_ROUGHNESS)


def water(material):
    pos = terminal_position(material, -860, -180)
    time = node(material, unreal.MaterialExpressionTime, -860, 70)
    # Two crossing capillary trains vary the reflection. Use opaque lit shading
    # and ordinary specular highlights to avoid a second underwater scene pass.
    normal = expression(material, "Crossing harbor ripples", OUTPUT.CMOT_FLOAT3, """
float2 uv = WorldCm.xy;
float swell = sin(dot(uv, float2(.0035,.012)) + T*.63);
float across = cos(dot(uv,float2(-.015,.007)) - T*.83);
float bend = 1.1*sin(uv.x*.007 + uv.y*.002 + T*.18) + .48*across;
float a = cos(dot(uv,float2(.038,.086)) + bend + T*1.15);
float b = sin(dot(uv,float2(-.089,.037)) - bend*.64 - T*.91);
float small = saturate(1. - max(length(ddx(uv)), length(ddy(uv))) * .049);
return normalize(float3(.035*swell + .041*across + (.018*a - .028*b)*small,
                        .054*swell - .018*across + (.037*a + .015*b)*small, 1.));
""", [("WorldCm", pos, ""), ("T", time, "")], -310, -100)
    publish(normal, PROP.MP_NORMAL)
    finish(material)


def sky(material):
    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    material.set_editor_property("two_sided", True)
    material.set_editor_property("is_sky", True)
    project = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
    texture = import_source_asset(project / "SourceArt/Sky/HarborDusk.hdr",
                                  DIRECTORY + "/Sky", unreal.TextureCube,
                                  "e7163b63ca41ab52f6af9614df238ecf845b21b2a7865e0182b38540f158359a")
    if not unreal.EditorAssetLibrary.save_loaded_asset(texture, only_if_is_dirty=False):
        raise RuntimeError("Could not save the harbor environment cubemap")
    camera = node(material, unreal.MaterialExpressionCameraVectorWS, -700, -180)
    direction = expression(material, "View into the harbor sky", OUTPUT.CMOT_FLOAT3,
                           "return -ToCamera;", [("ToCamera", camera, "")], -460, -180)
    sky_map = node(material, unreal.MaterialExpressionTextureSample, -210, -160,
                   texture=texture, sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    connect(direction, "", sky_map, "UVs")
    # Preserve the photographed horizon at the fixed player-camera exposure.
    exposed = expression(material, "Dusk background exposure", OUTPUT.CMOT_FLOAT3,
                         "return SkyLight * .14;", [("SkyLight", sky_map, "RGB")], 80, -160)
    publish(exposed, PROP.MP_EMISSIVE_COLOR)



def palm(material):
    material.set_editor_property("two_sided", True)
    vertex = node(material, unreal.MaterialExpressionVertexColor, -400, -120)
    publish(vertex, PROP.MP_BASE_COLOR)
    publish(scalar(material, "Roughness", .66, 100), PROP.MP_ROUGHNESS)


def import_palm():
    destination = f"{DIRECTORY}/Props"
    name = "SM_CoastPalm"
    asset_path = f"{destination}/{name}"
    project = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
    mesh = import_source_asset(project / "SourceArt" / "Terminal" / (name + ".glb"),
                               destination, unreal.StaticMesh)
    keep_authored_geometry(mesh)
    # Commandlets do not instantiate the UI subsystem. This read-only query
    # uses only the supplied mesh, so it can also run on the class default.
    mesh_editor = unreal.get_default_object(unreal.StaticMeshEditorSubsystem)
    if not mesh_editor.has_vertex_colors(mesh):
        raise RuntimeError(f"Palm import lost its trunk and frond vertex colors: {asset_path}")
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
        usage = unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES
        GRAPH.set_base_material_usage(material, usage)
        errors = GRAPH.recompile_material(material)
        if errors:
            raise RuntimeError(f"Failed to compile {path}:\n" + "\n".join(errors))
        if not GRAPH.has_material_usage(material, usage):
            raise RuntimeError(f"Instanced static mesh usage missing from {path}")
        if not unreal.EditorAssetLibrary.save_loaded_asset(material, only_if_is_dirty=False):
            raise RuntimeError(f"Could not save {path}")
        unreal.log(f"Lore Coast material prepared: {path}")
    import_palm()
    import_ferry()
    import_one()
    import_group_studies()
    import_ferry_answer()
    import_crew_portraits()
    if "-lorecoastexplorer" in unreal.SystemLibrary.get_command_line().lower().split():
        from coast_explorer import prepare_roles
        prepare_roles()
    unreal.log("Lore Coast terminal assets ready")


if __name__ == "__main__":
    build()
