"""Build the runtime material from the same source used for GPU inspection."""
from pathlib import Path
import unreal as ue


editor = ue.EditorAssetLibrary
graph = ue.MaterialEditingLibrary
path = "/Game/Generated/M_Pelagic"
source = (Path(ue.Paths.project_dir()) / "Shaders" / "Water.ush").read_text(encoding="utf-8")
if editor.does_asset_exist(path):
    material = editor.load_asset(path)
    graph.delete_all_material_expressions(material)
else:
    tools = ue.AssetToolsHelpers.get_asset_tools()
    material = tools.create_asset("M_Pelagic", "/Game/Generated", ue.Material, ue.MaterialFactoryNew())
material.set_editor_property("two_sided", True)
material.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_UNLIT)


def node(cls, x, y, **options):
    item = graph.create_material_expression(material, cls, x, y)
    for key, value in options.items():
        item.set_editor_property(key, value)
    return item


def custom(inputs, body, y, output):
    pins = []
    for name in inputs:
        pin = ue.CustomInput()
        pin.set_editor_property("input_name", name)
        pins.append(pin)
    item = node(ue.MaterialExpressionCustom, -450, y, inputs=pins,
                output_type=ue.CustomMaterialOutputType.CMOT_FLOAT3,
                code=source + "\nPelagicWater water;\n" + body)
    for name, upstream in inputs.items():
        if not graph.connect_material_expressions(upstream, "", item, name):
            raise RuntimeError("Missing connection for " + name)
    if not graph.connect_material_property(item, "", output):
        raise RuntimeError("Cannot connect " + str(output))


state = node(ue.MaterialExpressionVectorParameter, -1050, 0, parameter_name="OceanState")
surface = node(ue.MaterialExpressionTextureCoordinate, -1050, 220, coordinate_index=0)
params = {name: node(ue.MaterialExpressionVectorParameter, -1050, 1300 + 240*i, parameter_name=name)
          for i, name in enumerate(("HullPoint", "Heading", "PulseOrigin", "Controls", "Optics", "Signal"))}
custom({
    "Starboard": node(ue.MaterialExpressionVectorParameter, -1450, -900, parameter_name="Starboard"),
    "ClockData": state, "Controls": params["Controls"], "Heading": params["Heading"], "Optics": params["Optics"],
    "SurfaceInfo": surface,
    "LocalXY": node(ue.MaterialExpressionTextureCoordinate, -1050, -300, coordinate_index=1),
    "LocalZ": node(ue.MaterialExpressionTextureCoordinate, -1050, -500, coordinate_index=2)
}, "return 100*water.Drift(float3(LocalXY, LocalZ.x), SurfaceInfo.y, ClockData.x, LocalZ.y, Controls.z, Heading.xyz, Starboard.xyz, Optics.z);",
       -600, ue.MaterialProperty.MP_WORLD_POSITION_OFFSET)
inputs = {
    "ClockData": state,
    "SurfaceInfo": surface,
    "Paint": node(ue.MaterialExpressionVertexColor, -1050, 450),
    "WorldP": node(ue.MaterialExpressionWorldPosition, -1050, 700),
    "EyeP": node(ue.MaterialExpressionCameraPositionWS, -1050, 900),
    "Facing": node(ue.MaterialExpressionPixelNormalWS, -1050, 1100)
}
inputs.update(params)
custom(inputs, """
return water.Shade(WorldP.xyz*.01, EyeP.xyz*.01, Facing.xyz, Paint.rgb, SurfaceInfo,
    float4(ClockData.xyz,0), float4(HullPoint.xyz,Controls.x), float4(Heading.xyz,0),
    float4(PulseOrigin.xyz,Controls.y), Optics.xyz, Signal.xyz);
""", 250, ue.MaterialProperty.MP_EMISSIVE_COLOR)
# The game compiles this graph with the target RHI when the scene loads.
if not editor.save_loaded_asset(material, False):
    raise RuntimeError("Could not save the generated material")
ue.log("PELAGIC_MATERIAL_SAVED")
