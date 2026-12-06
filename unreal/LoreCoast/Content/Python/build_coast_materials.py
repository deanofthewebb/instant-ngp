"""Generate the terminal materials in the Unreal Editor before preview or cook.

Run in the editor or with -run=pythonscript -AllowCommandletRendering.
The /Game/Coast/Materials/M_Coast* assets are generated from this source.
"""
from pathlib import Path

import unreal

from coast_character import import_one
from coast_group_character import import_group_studies
from coast_dock_cast import import_dock_cast
from coast_audio import import_ferry_answer
from coast_crew_portraits import import_crew_portraits
from coast_ferry import import_ferry
from coast_scans import connect_surface, import_source_asset, keep_authored_geometry, prepare_surface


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


def scanned(material, kind, textures):
    pos = terminal_position(material, -1120, -310)
    tile_cm = {"Terrazzo": 145., "Sandstone": 190., "Timber": 200.}[kind]
    # Choose the dominant geometric projection in the pixel shader. Sampling the
    # normal map itself to choose the axis would introduce a material dependency cycle.
    uv = expression(material, "Metered surface coordinates", OUTPUT.CMOT_FLOAT2, """
float3 N = abs(cross(ddx(WorldCm), ddy(WorldCm)));
float2 meters = N.z >= max(N.x, N.y) ? WorldCm.xy :
                (N.x >= N.y ? float2(WorldCm.y, -WorldCm.z) : float2(WorldCm.x, -WorldCm.z));
return meters / TileCm;
""", [("WorldCm", pos, ""), ("TileCm", scalar(material, "TileSizeCm", tile_cm, -590), "")], -750, -300)
    samples = connect_surface(material, textures, uv)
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


def prepare_harbor_sky():
    project = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
    texture = import_source_asset(project / "SourceArt/Sky/HarborClouds.jpg",
                                  DIRECTORY + "/Sky", unreal.Texture2D,
                                  "969857f1c925966118f5a398ec546c5a01987b3eb25982c5380c826332c75557")
    settings = {"srgb": True, "address_y": unreal.TextureAddress.TA_CLAMP,
                "virtual_texture_streaming": False}
    for key, value in settings.items():
        if texture.get_editor_property(key) != value:
            texture.set_editor_property(key, value)
    if not unreal.EditorAssetLibrary.save_loaded_asset(texture, only_if_is_dirty=False):
        raise RuntimeError("Could not save the harbor cloud map")
    probe = import_source_asset(project / "SourceArt/Sky/HarborDusk.hdr",
                                DIRECTORY + "/Sky", unreal.TextureCube,
                                "e7163b63ca41ab52f6af9614df238ecf845b21b2a7865e0182b38540f158359a")
    if not unreal.EditorAssetLibrary.save_loaded_asset(probe, only_if_is_dirty=False):
        raise RuntimeError("Could not save the harbor environment cubemap")
    return texture


def harbor_clouds(material, direction, texture):
    source = node(material, unreal.MaterialExpressionTextureObject, -600, 270,
                  texture=texture, sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    return expression(material, "Photographed harbor cloud layers", OUTPUT.CMOT_FLOAT3, """
float3 R = normalize(Ray);
// The warm slot is on the seaward side of the approach, with the denser cloud
// bank overhead. North on the terminal plan (+Y) samples panorama longitude .62.
float2 uv = float2(.37 + atan2(R.y, R.x) * .159154943,
                   acos(saturate(R.z)) * .636619772);
float2 dx = ddx(uv), dy = ddy(uv);
dx.x -= round(dx.x);
dy.x -= round(dy.x);
return 2. * Texture2DSampleGrad(Clouds, CloudsSampler, uv, dx, dy).rgb;
""", [("Ray", direction, ""), ("Clouds", source, "")], 130, -150)


def water(material, clouds):
    material.set_editor_property("tangent_space_normal", False)
    pos = terminal_position(material, -860, -180)
    time = node(material, unreal.MaterialExpressionTime, -860, 70)
    # Two crossing capillary trains vary the reflection. Use opaque lit shading
    # and ordinary specular highlights to avoid a second underwater scene pass.
    normal = expression(material, "Crossing harbor ripples", OUTPUT.CMOT_FLOAT3, """
float2 uv = clamp(WorldCm.xy, -32000., 32000.);
float footprint = max(length(ddx(uv)), length(ddy(uv)));
// Filter the longer trains as their crests collapse into the same pixels.
// The close ferry retains the original normals and photograph reflections.
float harbor = 1. - smoothstep(24000., 32000., max(abs(uv.x), abs(uv.y)));
float longWaves = harbor * (1. - smoothstep(24., 155., footprint));
float swell = sin(dot(uv, float2(.0035,.012)) + T*.63);
float across = cos(dot(uv,float2(-.015,.007)) - T*.83);
float bend = 1.1*sin(uv.x*.007 + uv.y*.002 + T*.18) + .48*across;
float a = cos(dot(uv,float2(.038,.086)) + bend + T*1.15);
float b = sin(dot(uv,float2(-.089,.037)) - bend*.64 - T*.91);
float small = harbor * saturate(1. - footprint * .049);
return normalize(float3((.035*swell + .041*across)*longWaves + (.018*a - .028*b)*small,
                        (.054*swell - .018*across)*longWaves + (.037*a + .015*b)*small, 1.));
""", [("WorldCm", pos, ""), ("T", time, "")], -310, -100)
    publish(normal, PROP.MP_NORMAL)
    finish(material)
    # A single panorama sample follows the world-space ripples. It supplies
    # grazing reflections on the mobile forward path without a planar capture.
    eye = node(material, unreal.MaterialExpressionCameraVectorWS, -690, 370)
    ray = expression(material, "Water reflection toward the sky", OUTPUT.CMOT_FLOAT3,
                     "return reflect(-V, N);", [("V", eye, ""), ("N", normal, "")], -180, 250)
    reflected = harbor_clouds(material, ray, clouds)
    glint = expression(material, "Sky radiance reflected by water", OUTPUT.CMOT_FLOAT3, """
float grazing = 1. - saturate(dot(N, V));
float g2 = grazing * grazing;
return SkyRGB * (.0204 + .9796 * g2 * g2 * grazing);
""", [("SkyRGB", reflected, ""), ("V", eye, ""), ("N", normal, "")], 370, -20)
    publish(glint, PROP.MP_EMISSIVE_COLOR)


def sky(material, clouds):
    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    material.set_editor_property("two_sided", True)
    material.set_editor_property("is_sky", True)
    camera = node(material, unreal.MaterialExpressionCameraVectorWS, -700, -180)
    direction = expression(material, "View into the harbor sky", OUTPUT.CMOT_FLOAT3,
                           "return -ToCamera;", [("ToCamera", camera, "")], -460, -180)
    publish(harbor_clouds(material, direction, clouds), PROP.MP_EMISSIVE_COLOR)



def palm(material):
    material.set_editor_property("two_sided", True)
    vertex = node(material, unreal.MaterialExpressionVertexColor, -400, -120)
    publish(vertex, PROP.MP_BASE_COLOR)
    publish(scalar(material, "Roughness", .66, 100), PROP.MP_ROUGHNESS)


def import_cab():
    project = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
    destination = "/Game/Coast/Materials/Props/Cab"
    mesh = import_source_asset(project / "SourceArt/Cab/SM_CoastCab.glb", destination, unreal.StaticMesh)
    keep_authored_geometry(mesh)
    bounds = mesh.get_bounding_box()
    length = max(bounds.max.x - bounds.min.x, bounds.max.y - bounds.min.y)
    if not 320 < length < 350 or abs(bounds.min.z) > 3:
        raise RuntimeError("CAB import changed the road pivot or real dimensions.")
    for slot in mesh.get_editor_property("static_materials"):
        if not slot.material_interface or not slot.material_interface.get_path_name().startswith(destination + "/"):
            raise RuntimeError("CAB imported without its authored finish.")
    if not unreal.EditorAssetLibrary.save_loaded_asset(mesh, only_if_is_dirty=False):
        raise RuntimeError("Could not save the CAB mesh.")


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
    # Texture edits can invalidate materials that refer to them. Perform those
    # edits while their previous saved graphs are still complete.
    surfaces = {kind: prepare_surface(kind) for kind in ("Terrazzo", "Sandstone", "Timber")}
    clouds = prepare_harbor_sky()
    builders = (
        ("M_CoastFinish", finish),
        ("M_CoastTerrazzo", lambda mat: scanned(mat, "Terrazzo", surfaces["Terrazzo"])),
        ("M_CoastSandstone", lambda mat: scanned(mat, "Sandstone", surfaces["Sandstone"])),
        ("M_CoastTimber", lambda mat: scanned(mat, "Timber", surfaces["Timber"])),
        ("M_CoastWater", lambda mat: water(mat, clouds)),
        ("M_CoastSky", lambda mat: sky(mat, clouds)),
        ("M_CoastPalm", palm),
    )
    for name, builder in builders:
        path = f"{DIRECTORY}/{name}"
        previous_nodes = []
        if unreal.EditorAssetLibrary.does_asset_exist(path):
            material = unreal.EditorAssetLibrary.load_asset(path)
            if not isinstance(material, unreal.Material):
                raise TypeError(f"Expected generated material at {path}")
            # Editor property changes can cause an immediate preview compile.
            # Keep the saved outputs usable until the new graph is fully wired.
            if name.removeprefix("M_Coast") in surfaces or name in ("M_CoastSky", "M_CoastWater"):
                previous_nodes = list(GRAPH.get_material_expressions(material))
            else:
                GRAPH.delete_all_material_expressions(material)
        else:
            material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
                name, DIRECTORY, unreal.Material, unreal.MaterialFactoryNew())
            if material is None:
                raise RuntimeError(f"Could not create {path}")
        builder(material)
        for previous in reversed(previous_nodes):
            GRAPH.delete_material_expression(material, previous)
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
    import_cab()
    import_one()
    import_group_studies()
    import_dock_cast()
    import_ferry_answer()
    import_crew_portraits()
    if "-lorecoastexplorer" in unreal.SystemLibrary.get_command_line().lower().split():
        from coast_explorer import prepare_roles
        prepare_roles()
    unreal.log("Lore Coast terminal assets ready")


if __name__ == "__main__":
    build()
