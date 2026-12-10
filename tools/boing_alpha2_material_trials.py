# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Construct auditable alpha.2 PIE inputs and inspect the real runtime component state."""

PIE_FACTORIES = {
    "original": ("factory:ball-material", 1, [0.38, 0.006, 0.008], 0, 0.58, 0.12, 0),
    "chrome": ("factory:chrome", 0, [0.83, 0.84, 0.85], 1, 0.03, 0.5, 0),
    "gold": ("factory:gold", 0, [1, 0.71, 0.29], 1, 0.10, 0.5, 0),
    "silver": ("factory:silver", 0, [0.95, 0.93, 0.89], 1, 0.18, 0.5, 0),
    "beach-ball": ("factory:beach-ball", 2, [0.38, 0.006, 0.008], 0, 0.22, 0.5, 0),
    "glossy-ornament": ("factory:glossy-ornament", 0, [0.48, 0.008, 0.028], 0.32, 0.2, 0.5, 0.78),
    "matte-solid": ("factory:matte-solid", 0, [0.05, 0.24, 0.63], 0, 0.82, 0.22, 0),
}


def library_for(name, settings, position, angles, diameter):
    """Construct a current library with a known test pose and material settings."""
    identity, pattern, color, metallic, roughness, specular, coat = PIE_FACTORIES[name]
    settings = dict(settings, initial_velocity=[0, 0, 0], angular_velocity=[0, 0, 0], gravity=0)
    material = {
        "pattern": pattern, "longitude": 12, "latitude": 6, "metallic": metallic, "roughness": roughness,
        "specular": specular, "emissive": 0, "coat": coat, "coat_roughness": 0.15, "cap_degrees": 12,
        "primary": color, "secondary": [0.92, 0.92, 0.88], "north": [1, 1, 1], "south": [1, 1, 1],
        "panels": [[1, 0, 0], [1, 1, 0], [0, 0.55, 1], [1, 1, 1], [0, 1, 0], [1, 0.15, 0]],
    }
    ball = {
        "diameter_cm": diameter, "mass_kg": 1, "use_density": False, "density_kg_m3": 1000,
        "position_cm": position, "velocity_cm_s": [0, 0, 0], "orientation_deg": angles,
        "angular_rad_s": [0, 0, 0], "material": identity,
    }
    return {"version": 2, "format": "library", "working": {"settings": settings, "wide": False,
            "ball": ball, "material": material}, "records": [], "defaults": {}}


def observe(position, angles, diameter, expected):
    """Measure live mesh bounds, orientation, original or custom material, and floor parameters in PIE."""
    import unreal

    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
    actors = unreal.GameplayStatics.get_all_actors_of_class(world, unreal.StaticMeshActor)
    mesh, = (actor.static_mesh_component for actor in actors if actor.static_mesh_component.static_mesh
             and actor.static_mesh_component.static_mesh.get_name() == "SM_BoingBall_UV128")
    floor, = (actor.static_mesh_component.get_material(0) for actor in actors
              if actor.static_mesh_component.get_material(0)
              and getattr(actor.static_mesh_component.get_material(0), "parent", None)
              and actor.static_mesh_component.get_material(0).parent.get_name() == "MI_BoingFloor")
    actual_location = mesh.get_world_location()
    assert max(abs(a - b) for a, b in zip((actual_location.x, actual_location.y, actual_location.z), position)) < 0.001
    actual_rotation = mesh.get_world_rotation()
    assert max(abs(a - b) for a, b in zip((actual_rotation.roll, actual_rotation.pitch, actual_rotation.yaw), angles)) < 0.01
    _, extent, _ = unreal.SystemLibrary.get_component_bounds(mesh)
    # At a rotated pose Unreal's AABB can be wider than its unrotated local mesh.
    local = mesh.static_mesh.get_bounds()
    radius = local.sphere_radius * abs(mesh.get_world_scale().x)
    assert abs(radius - diameter / 2) < 0.01, (radius, diameter, extent)
    material = mesh.get_material(0)
    radiance = floor.get_scalar_parameter_value("ReflectionRadiance")
    assert abs(floor.get_scalar_parameter_value("Radius") - diameter / 2) < 0.01
    if expected == "original":
        assert material.get_name() == "M_BoingBall_Checkerboard"
        assert radiance > 0
    else:
        assert material.parent.get_name() == "M_BoingBallCustom"
        assert radiance == 0
        assert abs(material.get_scalar_parameter_value("Metallic") - PIE_FACTORIES[expected][3]) < 0.001
        assert abs(material.get_scalar_parameter_value("Roughness") - PIE_FACTORIES[expected][4]) < 0.001
    return {"appearance": expected, "position": position, "angles": angles, "radius_cm": radius,
            "floor_approximation_radiance": radiance, "material": material.get_path_name()}
