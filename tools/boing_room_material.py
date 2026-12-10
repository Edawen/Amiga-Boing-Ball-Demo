# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Generate the runtime room surface material with Unreal Editor Python."""

from pathlib import Path
import sys

import unreal

sys.path.insert(0, str(Path(__file__).resolve().parent))
from boing_scene import connect_or_fail, make_scalar, make_vector


ASSET = "/Game/Boing/Materials/Room/M_BoingRoomSurface"

PATTERN_CODE = """
// Project every face onto its two tangential world axes, in centimeters.
// Axis signs stay consistent on opposing faces and through room resizing.
float3 n = abs(Normal);
float2 plane = n.z >= max(n.x, n.y) ? Position.xy :
    (n.x >= n.y ? Position.yz : Position.xz);
float3 base = Primary;

if (Pattern >= 0.5 && Pattern < 1.5)
{
    float2 cell = plane / max(float2(CellWidth, CellDepth), 0.001);
    float2 footprint = max(fwidth(cell), 0.0002);
    float2 phase = 2.0 * frac(0.5 * cell);
    float2 left = phase - 0.5 * footprint;
    float2 right = phase + 0.5 * footprint;
    // Integrate a signed square wave using its periodic triangle primitive.
    // Multiplying the two filtered axes gives the checker coverage.
    float2 weight = (abs(2.0 * frac(0.5 * left) - 1.0) -
                     abs(2.0 * frac(0.5 * right) - 1.0)) / footprint;
    base = lerp(Primary, Secondary, saturate(0.5 - 0.5 * weight.x * weight.y));
}

if ((Pattern < 0.5 || GridOverlay >= 0.5) && GridWidth > 0.0)
{
    float spacing = max(GridSpacing, 0.001);
    float duty = saturate(GridWidth / spacing);
    float2 grid = plane / spacing;
    float2 footprint = max(fwidth(grid), 0.0002);
    float2 phase = frac(grid + 0.5 * duty);
    float2 left = phase - 0.5 * footprint;
    float2 right = phase + 0.5 * footprint;
    // Integrate the centered grid stroke over the same pixel footprint.
    float2 coverage = saturate(((floor(right) - floor(left)) * duty +
        min(frac(right), duty) - min(frac(left), duty)) / footprint);
    base = lerp(base, GridColor, 1.0 - (1.0 - coverage.x) * (1.0 - coverage.y));
}
return base;
"""


def generate():
    """Save the opaque PBR material with physical grid and checker coverage."""
    library = unreal.MaterialEditingLibrary
    if unreal.EditorAssetLibrary.does_asset_exist(ASSET):
        material = unreal.load_asset(ASSET)
        if not isinstance(material, unreal.Material):
            raise RuntimeError(f"Expected a material at {ASSET}")
        library.delete_all_material_expressions(material)
    else:
        folder, name = ASSET.rsplit("/", 1)
        material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            name, folder, unreal.Material, unreal.MaterialFactoryNew()
        )
    if not material:
        raise RuntimeError(f"Could not create {ASSET}")

    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_CLEAR_COAT)
    material.set_editor_property("use_material_attributes", True)
    inputs = {
        "Position": library.create_material_expression(
            material, unreal.MaterialExpressionWorldPosition, -900, -240
        ),
        "Normal": library.create_material_expression(
            material, unreal.MaterialExpressionPixelNormalWS, -900, -120
        ),
    }
    for index, (name, value) in enumerate((
        ("Pattern", 0.0),
        ("CellWidth", 60.96),
        ("CellDepth", 60.96),
        ("GridSpacing", 60.96),
        ("GridWidth", 4.63296),
        ("GridOverlay", 0.0),
    )):
        inputs[name] = make_scalar(library, material, name, value, -900, index * 110)
    for index, (name, rgb) in enumerate((
        ("Primary", (0.78, 0.78, 0.78)),
        ("Secondary", (0.52, 0.015, 0.012)),
        ("GridColor", (0.15, 0.15, 0.15)),
    )):
        inputs[name] = make_vector(
            library, material, name, unreal.LinearColor(*rgb, 1.0), -620, index * 190
        )

    pattern = library.create_material_expression(
        material, unreal.MaterialExpressionCustom, -300, 0
    )
    pattern.set_editor_property("description", "Physical room pattern with filtered coverage")
    pattern.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    pattern.set_editor_property("code", PATTERN_CODE)
    pins = []
    for name in inputs:
        pin = unreal.CustomInput()
        pin.set_editor_property("input_name", name)
        pins.append(pin)
    pattern.set_editor_property("inputs", pins)
    for name, expression in inputs.items():
        connect_or_fail(library, expression, "", pattern, name)

    attributes = library.create_material_expression(
        material, unreal.MaterialExpressionMakeMaterialAttributes, 80, 0
    )
    connect_or_fail(library, pattern, "", attributes, "BaseColor")
    for index, (name, value, pin) in enumerate((
        ("Metallic", 0.0, "Metallic"),
        ("Roughness", 0.95, "Roughness"),
        ("Specular", 0.08, "Specular"),
        ("Reflection", 0.0, "ClearCoat"),
    )):
        expression = make_scalar(library, material, name, value, -280, 480 + index * 110)
        connect_or_fail(library, expression, "", attributes, pin)
        if name == "Roughness":
            connect_or_fail(library, expression, "", attributes, "ClearCoatRoughness")

    if not library.connect_material_property(
        attributes, "", unreal.MaterialProperty.MP_MATERIAL_ATTRIBUTES
    ):
        raise RuntimeError("Could not connect the room surface material attributes")
    errors = library.recompile_material(material)
    if errors:
        raise RuntimeError(f"Could not compile {ASSET}: " + "; ".join(errors))
    if not unreal.EditorAssetLibrary.save_loaded_asset(material):
        raise RuntimeError(f"Could not save {ASSET}")
    unreal.log("BOING_ROOM_MATERIAL_SAVED")


if __name__ == "__main__":
    generate()
