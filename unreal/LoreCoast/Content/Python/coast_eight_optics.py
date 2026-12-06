"""Woven awning and sun-washed projection materials for the open-air courtyard."""
import unreal


def build():
    from build_coast_materials import GRAPH, OUTPUT, PROP, expression, publish, scalar, terminal_position
    folder = "/Game/Coast/Materials/Props/Courtyard"
    for name, canvas in (("M_CoastCourtyardLinen", False), ("M_CoastRollerCanvas", True)):
        path = folder + "/" + name
        if unreal.EditorAssetLibrary.does_asset_exist(path):
            material = unreal.EditorAssetLibrary.load_asset(path)
        else:
            material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
                name, folder, unreal.Material, unreal.MaterialFactoryNew()
            )
        old = list(GRAPH.get_material_expressions(material))
        world = terminal_position(material, -1100, -110)
        if canvas:
            material.set_editor_property("two_sided", True)
            pins = [("P", world, ""), ("Side", scalar(material, "Side", 0., 140), "")]
            code = """
float band = abs(frac((P.x + 1.8*Side)/12.)-.5)*2.;
float edge = max(fwidth(band),.008);
float border = 1.-smoothstep(.18-edge,.18+edge,band);
float stitch = 1.-smoothstep(.038,.08,abs(band-.31));
float3 clay = lerp(float3(.42,.14,.086),float3(.09,.28,.25),Side);
return lerp(lerp(clay,float3(.78,.63,.39),border),float3(.83,.73,.51),stitch*.62);
"""
        else:
            pins = [("P", world, ""), ("Ink", scalar(material, "Ink", 0., 145), ""),
                    ("Zedge", scalar(material, "ShadeBoundaryZ", 130., 280), "")]
            code = """
// The sun reaches the bottom of the screen first as the hem retracts.
float covered = smoothstep(Zedge-2.3,Zedge+2.3,P.z);
float3 sunPaper=float3(.83,.72,.52), sunInk=float3(.60,.52,.40);
float3 shadePaper=float3(.64,.62,.50), shadeInk=float3(.075,.11,.115);
float3 paper=lerp(lerp(sunPaper,sunInk,Ink),lerp(shadePaper,shadeInk,Ink),covered);
float2 phase=P.xz*4.;
float2 footprint=fwidth(phase);
float2 weaving=sin(phase*6.2831853)*saturate(1.-footprint*2.);
return paper*(1.+.013*(weaving.x+weaving.y));
"""
        body = expression(material, "Roller shade over the harbor linen", OUTPUT.CMOT_FLOAT3, code, pins, -260, -40)
        publish(body, PROP.MP_BASE_COLOR)
        publish(scalar(material, "Roughness", .91, 520), PROP.MP_ROUGHNESS)
        if not canvas:
            from build_coast_materials import node, connect
            luminous = node(material, unreal.MaterialExpressionMultiply, 50, 90)
            connect(body, "", luminous, "A")
            connect(scalar(material, "DaylightFill", .33, 680), "", luminous, "B")
            publish(luminous, PROP.MP_EMISSIVE_COLOR)
        for previous in reversed(old):
            GRAPH.delete_material_expression(material, previous)
        if GRAPH.recompile_material(material) or not unreal.EditorAssetLibrary.save_loaded_asset(material, only_if_is_dirty=False):
            raise RuntimeError("Could not prepare " + path)
