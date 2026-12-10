# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Generate the runtime parameterized sphere material using Unreal Editor Python."""
from pathlib import Path
import sys
import unreal

sys.path.insert(0, str(Path(__file__).resolve().parent))
from boing_scene import make_scalar, make_vector, connect_or_fail

ASSET = "/Game/Boing/Materials/Ball/M_BoingBallCustom"

# The UV mesh splits the longitude seam for interpolation, while frac and modulo
# join the first and last panels in the shader. Derivatives use unwrapped UVs.
PATTERN_CODE = """
float u = frac(UV.x);
float v = saturate(UV.y);
if (Pattern < 0.5) return Primary;
if (Pattern < 1.5)
{
    float2 cell = float2(u * Longitude, min(v * Latitude, Latitude - 0.00001));
    float2 f = frac(cell);
    float2 aa = clamp(fwidth(UV) * float2(Longitude, Latitude) * 0.5, 0.0001, 0.5);
    float2 edge = min(f, 1 - f);
    float2 wave = (1 - 2 * fmod(floor(cell), 2)) * smoothstep(0, aa, edge);
    return lerp(Primary, Secondary, 0.5 - 0.5 * wave.x * wave.y);
}
float3 colors[12] = {Panel0, Panel1, Panel2, Panel3, Panel4, Panel5,
    Panel6, Panel7, Panel8, Panel9, Panel10, Panel11};
int n = clamp((int)PanelCount, 2, 12);
float p = u * n;
int i = min((int)floor(p), n - 1);
float f = frac(p);
float halfWidth = clamp(0.5 * fwidth(UV.x) * n, 0.0001, 0.5);
float3 neighbor = colors[(i + (f < 0.5 ? n - 1 : 1)) % n];
float3 panel = lerp(neighbor, colors[i], 0.5 + 0.5 * smoothstep(0, halfWidth, min(f, 1 - f)));
float pole = min(v, 1 - v);
float aa = max(0.5 * fwidth(UV.y), 0.0001);
float3 capColor = v < 0.5 ? North : South;
if (CapFraction > 0) return lerp(capColor, panel, smoothstep(CapFraction - aa, CapFraction + aa, pole));
// The longitude is geometrically undefined at a pole. Without caps, blend
// toward the panel mean across the final UV footprint of the pole.
float3 mean = 0;
for (int j = 0; j < n; ++j) mean += colors[j];
return lerp(mean / n, panel, smoothstep(0, aa, pole));
"""


def generate():
    """Build a single opaque clear-coat PBR graph with shader-driven patterns."""
    lib = unreal.MaterialEditingLibrary
    if unreal.EditorAssetLibrary.does_asset_exist(ASSET):
        material = unreal.load_asset(ASSET)
        lib.delete_all_material_expressions(material)
    else:
        folder, name = ASSET.rsplit("/", 1)
        material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            name, folder, unreal.Material, unreal.MaterialFactoryNew()
        )
    if not material:
        raise RuntimeError(f"Could not create {ASSET}")
    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_CLEAR_COAT)

    uv = lib.create_material_expression(material, unreal.MaterialExpressionTextureCoordinate, -900, 0)
    pattern = lib.create_material_expression(material, unreal.MaterialExpressionCustom, -140, 0)
    pattern.set_editor_property("description", "Object-relative spherical panels and checkerboard")
    pattern.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    pattern.set_editor_property("code", PATTERN_CODE)
    inputs = {"UV": uv}
    for idx, (key, value) in enumerate(
        (("Pattern", 0), ("Longitude", 12), ("Latitude", 6), ("PanelCount", 6), ("CapFraction", 0.067))
    ):
        inputs[key] = make_scalar(lib, material, key, value, -900, 110 + 120 * idx)
    for idx, key in enumerate(("Primary", "Secondary", "North", "South", *(f"Panel{i}" for i in range(12)))):
        inputs[key] = make_vector(lib, material, key, unreal.LinearColor.WHITE, -620, 200 * idx)
    pins = []
    for key in inputs:
        pin = unreal.CustomInput()
        pin.set_editor_property("input_name", key)
        pins.append(pin)
    pattern.set_editor_property("inputs", pins)
    for key, node in inputs.items():
        connect_or_fail(lib, node, "", pattern, key)

    def connect(node, prop):
        """Fail loudly when Unreal rejects a material property connection."""
        if not lib.connect_material_property(node, "", prop):
            raise RuntimeError(f"Could not connect {prop}")

    attrs = lib.create_material_expression(material, unreal.MaterialExpressionMakeMaterialAttributes, 650, 0)
    material.set_editor_property("use_material_attributes", True)
    connect_or_fail(lib, pattern, "", attrs, "BaseColor")
    for idx, (key, value, prop) in enumerate((
        ("Metallic", 0, "Metallic"),
        ("Roughness", 0.5, "Roughness"),
        ("Specular", 0.5, "Specular"),
        ("Coat", 0, "ClearCoat"),
        ("CoatRoughness", 0.15, "ClearCoatRoughness"),
    )):
        connect_or_fail(lib, make_scalar(lib, material, key, value, -100, 400 + idx * 120), "", attrs, prop)
    emissive = make_scalar(lib, material, "Emissive", 0, -620, -260)
    multiply = lib.create_material_expression(material, unreal.MaterialExpressionMultiply, 320, 200)
    connect_or_fail(lib, pattern, "", multiply, "A")
    connect_or_fail(lib, emissive, "", multiply, "B")
    connect_or_fail(lib, multiply, "", attrs, "EmissiveColor")
    connect(attrs, unreal.MaterialProperty.MP_MATERIAL_ATTRIBUTES)
    lib.recompile_material(material)
    if not unreal.EditorAssetLibrary.save_loaded_asset(material):
        raise RuntimeError(f"Could not save {ASSET}")
    unreal.log("BOING_CUSTOM_MATERIAL_SAVED")


if __name__ == "__main__":
    generate()

