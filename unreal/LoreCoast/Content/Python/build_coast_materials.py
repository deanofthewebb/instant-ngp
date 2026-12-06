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
    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    material.set_editor_property("float_precision_mode", unreal.MaterialFloatPrecisionMode.MFPM_FULL)
    project = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
    folder = project / "SourceArt/Water"
    masks = unreal.MaterialSamplerType.SAMPLERTYPE_MASKS
    color = unreal.MaterialSamplerType.SAMPLERTYPE_COLOR

    def texture_input(name, sampler, mask, y):
        tex = import_source_asset(folder / (name + ".png"), DIRECTORY + "/Water", unreal.Texture2D)
        tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_MASKS
                                if mask else unreal.TextureCompressionSettings.TC_DEFAULT)
        tex.set_editor_property("srgb", not mask)
        tex.set_editor_property("virtual_texture_streaming", False)
        if not unreal.EditorAssetLibrary.save_loaded_asset(tex, only_if_is_dirty=False):
            raise RuntimeError(f"Could not save {name}")
        return node(material, unreal.MaterialExpressionTextureObject, -1110, y, texture=tex, sampler_type=sampler)

    pipeline = unreal.InterchangeGenericAssetsPipeline()
    pipeline.use_source_name_for_asset = True
    pipeline.scene_name_sub_folder = False
    pipeline.mesh_pipeline.collision = False
    pipeline.material_pipeline.import_materials = False
    options = unreal.InterchangePipelineStackOverride()
    options.add_pipeline(pipeline)
    options.add_pipeline(unreal.InterchangeGLTFPipeline())
    sheet = import_source_asset(folder / "SM_HarborWater.glb", DIRECTORY + "/Water", unreal.StaticMesh,
                                options=options)
    editor = unreal.get_default_object(unreal.StaticMeshEditorSubsystem)
    if editor.get_simple_collision_count(sheet) or editor.get_convex_collision_count(sheet):
        editor.remove_collisions(sheet)
    keep_authored_geometry(sheet)
    triangles = sheet.get_num_triangles(0)
    if not 24000 <= triangles <= 40000:
        raise RuntimeError(f"Unexpected harbor water grid with {triangles} triangles")
    if not unreal.EditorAssetLibrary.save_loaded_asset(sheet, only_if_is_dirty=False):
        raise RuntimeError("Could not save the harbor water mesh")

    waves = texture_input("HarborWaveField", masks, True, -530)
    hull = texture_input("FerryHullWaterline", masks, True, -760)
    ferry = texture_input("FerryReflectionProfiles", color, False, 570)
    pos = terminal_position(material, -1090, -180)
    time = node(material, unreal.MaterialExpressionTime, -1090, 60)
    contact = expression(material, "Distance to the hull at the waterline", OUTPUT.CMOT_FLOAT3, """
float2 uv = (WorldCm.xy*.01 - float2(-19.60,15.32))/float2(21.,11.)+.5;
if (min(uv.x,uv.y)<0. || max(uv.x,uv.y)>1.) return float3(0.,0.,4.);
float3 edge=Texture2DSampleLevel(Hull,HullSampler,uv,0.).rgb;
return float3(edge.rg*2.-1.,(edge.b-.5)*4.);
""", [("WorldCm", pos, ""), ("Hull", hull, "")], -820, -650)
    rest = node(material, unreal.MaterialExpressionWorldPosition, -1150, -950,
                world_position_shader_offset=unreal.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
    absolute = node(material, unreal.MaterialExpressionTruncateLWC, -930, -950)
    connect(rest, "", absolute, "")
    displacement = expression(material, "Harbor swell in centimeters", OUTPUT.CMOT_FLOAT3, """
float2 p = Rest.xy*.01;
float2 uv = float2(dot(float2(.940,-.342),p),dot(float2(.342,.940),p))/28. + T*float2(.008,.003);
float2 uv2 = float2(dot(float2(.438,.899),p),dot(float2(-.899,.438),p))/7.3 + T*float2(-.020,.009);
float swell = Texture2DSampleLevel(Waves,WavesSampler,uv,3.).b-.5;
float chop = Texture2DSampleLevel(Waves,WavesSampler,uv2,4.).b-.5;
float local = 1.-smoothstep(68.,150.,length(p));
return float3(0.,0.,local*(16.*swell+5.5*chop));
""", [("Rest", absolute, ""), ("Waves", waves, ""), ("T", time, "")], -490, -930)
    publish(displacement, PROP.MP_WORLD_POSITION_OFFSET)
    slopes = expression(material, "Wind swell, cross-chop and piling wash", OUTPUT.CMOT_FLOAT4,
                        (folder / "HarborSlopes.ush").read_text(),
                        [("Waves", waves, ""), ("WorldCm", pos, ""), ("T", time, ""), ("HullEdge", contact, "")], -670, -380)
    eye = node(material, unreal.MaterialExpressionCameraVectorWS, -850, 290)
    ray = expression(material, "Sky direction between the crests", OUTPUT.CMOT_FLOAT3,
                     "float3 R=reflect(-V, Field.xyz); R.z=sqrt(R.z*R.z+.0004); return normalize(R);",
                     [("V", eye, ""), ("Field", slopes, "")], -440, -70)
    reflected = harbor_clouds(material, ray, clouds)
    optics = expression(material, "Water scattering, harbor reflections and contact foam", OUTPUT.CMOT_FLOAT3,
                        (folder / "HarborRadiance.ush").read_text(),
                        [("WorldCm", pos, ""), ("V", eye, ""), ("WavesFoam", slopes, ""), ("HullEdge", contact, ""),
                         ("SkyRGB", reflected, ""), ("Profiles", ferry, "")], 440, -40)
    publish(optics, PROP.MP_EMISSIVE_COLOR)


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
