# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Author the floor's rough reflected-ray pass on a copy of the accepted grid."""

import unreal


FLOOR_PARENT = "/Game/Boing/Materials/M_BoingFloor"
SHADER = """
// Intersect the reflected view ray with the rendered Boing sphere.
if (Radius <= 0.0)
    return float3(0.0, 0.0, 0.0);
float3 view = normalize(ToCamera);
float3 ray = reflect(-view, float3(0.0, 0.0, 1.0));
float3 centerOffset = BallCenter - Position;
float along = dot(centerOffset, ray);
if (along <= 0.0)
    return float3(0.0, 0.0, 0.0);
float radial = length(centerOffset - along * ray);
float width = clamp(2.0 + along * Roughness * 0.15, 5.0, 55.0);
float coverage = 1.0 - smoothstep(Radius - width, Radius + width, radial);
if (coverage <= 0.0)
    return float3(0.0, 0.0, 0.0);

// Reconstruct the hit normal in ball-local coordinates. Near misses at the
// rough silhouette use the nearest sphere normal for a continuous fade.
float discriminant = max(1.0, Radius * Radius - radial * radial);
float3 normal = normalize(ray * (along - sqrt(discriminant)) - centerOffset);
float3 local = float3(dot(normal, AxisX), dot(normal, AxisY), dot(normal, AxisZ));
float longitude = frac(atan2(local.y, local.x) / 6.28318530718);
float latitude = acos(clamp(local.z, -1.0, 1.0)) / 3.14159265359;
float2 bands = floor(float2(longitude * 12.0, latitude * 6.0));
float parity = frac(0.5 * (bands.x + bands.y)) * 2.0;
float3 mean = (RedColor + WhiteColor) * 0.5;
float3 tint = lerp(lerp(RedColor, WhiteColor, parity), mean, saturate(0.3 + Roughness));
float f0 = 0.08 * saturate(Specular);
float fresnel = f0 + (1.0 - f0) * pow(1.0 - saturate(view.z), 5.0);
float distanceWeight = 1.0 / (1.0 + along * along / (600.0 * 600.0));
return tint * (coverage * fresnel * distanceWeight * ReflectionRadiance);
"""


def author_floor_parent(base, checkerboard, helpers):
    """Reuse the grid graph and add a local-only reflected sphere contribution."""
    assets = unreal.EditorAssetLibrary
    if assets.does_asset_exist(FLOOR_PARENT):
        return helpers["require_asset"](FLOOR_PARENT)
    material = assets.duplicate_asset(base.get_path_name().split(".")[0], FLOOR_PARENT)
    if not isinstance(material, unreal.Material):
        raise RuntimeError("Could not duplicate the grid into the dedicated floor parent")
    library = unreal.MaterialEditingLibrary
    node = library.create_material_expression(material, unreal.MaterialExpressionCustom, 60, 180)
    node.set_editor_property("description", "Rough sphere reflection from the presented local pose")
    node.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    node.set_editor_property("code", SHADER)
    world = library.create_material_expression(material, unreal.MaterialExpressionWorldPosition, -600, 900)
    view = library.create_material_expression(material, unreal.MaterialExpressionCameraVectorWS, -600, 1000)
    supports = {"Position": world, "ToCamera": view}
    for name, value, y in (("Radius", 0.0, 1100), ("ReflectionRadiance", 38.0, 1200)):
        supports[name] = helpers["make_scalar"](library, material, name, value, -600, y)
    for property_name, pin in (("MP_ROUGHNESS", "Roughness"), ("MP_SPECULAR", "Specular")):
        supports[pin] = library.get_material_property_input_node(material, getattr(unreal.MaterialProperty, property_name))
    inputs = [
        ("BallCenter", "ReflectionBallCenter", (0, 0, 0)),
        ("AxisX", "ReflectionAxisX", (1, 0, 0)),
        ("AxisY", "ReflectionAxisY", (0, 1, 0)),
        ("AxisZ", "ReflectionAxisZ", (0, 0, 1)),
    ]
    for index, (pin, name, vector) in enumerate(inputs):
        supports[pin] = helpers["make_vector"](library, material, name,
                                               unreal.LinearColor(*vector, 1), -900, 900 + index * 100)
    for index, color in enumerate(("RedColor", "WhiteColor")):
        actual = library.get_material_default_vector_parameter_value(checkerboard, color)
        supports[color] = helpers["make_vector"](library, material, color, actual, -1150, 900 + index * 100)
    descriptions = []
    for name in supports:
        description = unreal.CustomInput()
        description.set_editor_property("input_name", name)
        descriptions.append(description)
    node.set_editor_property("inputs", descriptions)
    for name, expression in supports.items():
        if expression is None:
            raise RuntimeError(f"Missing floor material expression for {name}")
        helpers["connect_or_fail"](library, expression, "", node, name)
    if not library.connect_material_property(node, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR):
        raise RuntimeError("Could not connect the reflected radiance to the floor")
    library.recompile_material(material)
    helpers["save_or_fail"](FLOOR_PARENT)
    return material

