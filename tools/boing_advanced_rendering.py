# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Author Boing's advanced-rendering layer without changing gameplay geometry.

Run in the saved Boing editor level with PIE stopped. The existing wall and
checkerboard material graphs and the native simulation are left untouched.
"""
from pathlib import Path
import runpy

import unreal


FLOOR_INSTANCE = "/Game/Boing/Materials/MI_BoingFloor"
SURROUND_MATERIAL = "/Game/Boing/Materials/M_BoingSurround"
EXPOSURE_EV100 = 6.25


def find_or_create_asset(path, asset_class, factory):
    """Reuse an owned asset or create it in the Boing material directory."""
    asset = unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else None
    if asset is None:
        directory, name = path.rsplit("/", 1)
        asset = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, directory, asset_class, factory)
    if not isinstance(asset, asset_class):
        raise RuntimeError(f"Expected {asset_class.__name__} at {path}")
    return asset


def configure_floor(floor, base, helpers):
    """Keep the world-space grid and give only the floor adjustable reflectance."""
    parameters = unreal.MaterialEditingLibrary
    instance = find_or_create_asset(FLOOR_INSTANCE, unreal.MaterialInstanceConstant,
                                    unreal.MaterialInstanceConstantFactoryNew())
    parameters.set_material_instance_parent(instance, base)
    for name, value in (("Roughness", 0.24), ("Specular", 0.40)):
        if name not in [str(parameter) for parameter in parameters.get_scalar_parameter_names(base)]:
            raise RuntimeError(f"Floor material is missing {name}")
        # UE 5.8's editor setter returns false even when it applies the override.
        parameters.set_material_instance_scalar_parameter_value(instance, name, value)
        actual = parameters.get_material_instance_scalar_parameter_value(instance, name)
        if abs(actual - value) > 1e-6:
            raise RuntimeError(f"Floor {name} readback was {actual}, expected {value}")
    parameters.update_material_instance(instance)
    helpers["require_component"](floor, unreal.StaticMeshComponent, "Floor").set_material(0, instance)
    helpers["save_or_fail"](FLOOR_INSTANCE)


def configure_surround(actors, helpers):
    """Place a matte visible background behind the room, outside the simulation."""
    material = find_or_create_asset(SURROUND_MATERIAL, unreal.Material, unreal.MaterialFactoryNew())
    library = unreal.MaterialEditingLibrary
    if not library.get_vector_parameter_names(material):
        material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
        material.set_editor_property("two_sided", True)
        color = helpers["make_vector"](library, material, "SurroundColor",
                                       unreal.LinearColor(0.85, 0.97, 1.08, 1), -240, 0)
        if not library.connect_material_property(color, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR):
            raise RuntimeError("Surround color connection failed")
        library.recompile_material(material)
    subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    surround = actors.get("BoingSurround")
    if surround is None:
        surround = subsystem.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(0, 740, 609.6))
        if surround is None:
            raise RuntimeError("Could not create the Boing surround")
        surround.set_actor_label("BoingSurround")
    mesh = helpers["require_component"](surround, unreal.StaticMeshComponent, "BoingSurround")
    surround.set_actor_location(unreal.Vector(0, 740, 609.6), False, True)
    surround.set_actor_rotation(unreal.Rotator(pitch=90, yaw=90, roll=0), True)
    surround.set_actor_scale3d(unreal.Vector(46, 100, 1))
    surround.set_actor_enable_collision(False)
    mesh.set_static_mesh(helpers["require_asset"]("/Engine/BasicShapes/Plane"))
    mesh.set_material(0, material)
    mesh.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    for name in ("cast_shadow", "affect_dynamic_indirect_lighting", "affect_distance_field_lighting",
                 "visible_in_ray_tracing"):
        mesh.set_editor_property(name, False)
    helpers["save_or_fail"](SURROUND_MATERIAL)


def configure_light_balance(actors, helpers):
    """Strengthen the key's floor shadow while retaining an area-light penumbra."""
    key = helpers["require_component"](actors["KeyAreaLight"], unreal.RectLightComponent, "KeyAreaLight")
    for name, value in (
        ("intensity", 7000.0), ("source_width", 430.0), ("source_height", 350.0),
        ("contact_shadow_length_in_ws", True), ("contact_shadow_length", 28.0),
        ("contact_shadow_casting_intensity", 0.72),
    ):
        key.set_editor_property(name, value)
    fill = helpers["require_component"](actors["FillAreaLight"], unreal.RectLightComponent, "FillAreaLight")
    fill.set_editor_property("intensity", 2100.0)
    sky = helpers["require_component"](actors["SkyLight"], unreal.SkyLightComponent, "SkyLight")
    sky.set_editor_property("intensity", 0.72)


def configure_view_and_lights(actors, helpers):
    """Center the camera and tune local VSM shadow and Lumen reconstruction inputs."""
    view = actors["BoingCamera"]
    view.set_actor_location(unreal.Vector(0, -1300, 609.6), False, True)
    view.set_actor_rotation(unreal.Rotator(pitch=0, yaw=90, roll=0), True)

    key_actor = actors["KeyAreaLight"]
    key_actor.set_actor_location(unreal.Vector(0, -290, 1060), False, True)
    key_actor.set_actor_rotation(unreal.Rotator(pitch=-42, yaw=90, roll=0), True)

    fill_actor = actors["FillAreaLight"]
    fill_actor.set_actor_location(unreal.Vector(0, -540, 750), False, True)
    fill_actor.set_actor_rotation(unreal.Rotator(pitch=-7, yaw=90, roll=0), True)
    configure_light_balance(actors, helpers)

    volume = actors["BoingPostProcess"]
    post = volume.get_editor_property("settings")
    for name, value in (
        ("auto_exposure_min_brightness", EXPOSURE_EV100),
        ("auto_exposure_max_brightness", EXPOSURE_EV100),
        ("lumen_final_gather_quality", 4.0),
        ("lumen_reflection_quality", 2.0),
        ("motion_blur_amount", 0.12),
    ):
        post.set_editor_property("override_" + name, True)
        post.set_editor_property(name, value)
    volume.set_editor_property("settings", post)


def main():
    """Apply only scene-local rendering changes and save the selected level."""
    editor = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
    world = editor.get_editor_world()
    assert editor.get_game_world() is None, "Stop PIE before authoring the level"
    assert world.get_path_name().split(".")[0] == "/Game/Boing/Maps/L_Boing", world.get_path_name()
    project = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
    helpers = runpy.run_path(str(project / "tools" / "boing_scene.py"), init_globals={"unreal": unreal})
    actors = helpers["actors_by_label"]()
    floor_shader = runpy.run_path(str(project / "tools" / "boing_floor_reflection.py"))
    floor_parent = floor_shader["author_floor_parent"](
        helpers["require_asset"](helpers["GRID_MATERIAL_PATH"]),
        helpers["require_asset"](helpers["BALL_MATERIAL_PATH"]),
        helpers,
    )
    configure_floor(actors["Floor"], floor_parent, helpers)
    configure_surround(actors, helpers)
    configure_view_and_lights(actors, helpers)
    if not unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level():
        raise RuntimeError("Could not save the Boing level")
    print("Saved the map-scoped Boing rendering layer")


if __name__ == "__main__":
    main()

