# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Configure the static Amiga Boing v0.1.0 room in the open L_Boing level.

Edward Teach Computing — Copyright © 2026 Edward Teach Computing.
All rights reserved.

Run through the project-local Unreal Remote CLI after the native Unreal MCP
tools have created the room actors and the two Material assets. This script
owns material graph construction and component properties that need concise
batch configuration. It never creates animation or physics behavior.
"""

import unreal


LEVEL_PATH = "/Game/Boing/Maps/L_Boing"
GRID_MATERIAL_PATH = "/Game/Boing/Materials/M_RoomGrid"
BALL_MATERIAL_PATH = "/Game/Boing/Materials/M_TemporaryBall"
ROOM_LABELS = ("Floor", "Ceiling", "BackWall", "LeftWall", "RightWall")


def require_asset(path):
    """Load a project asset and fail before applying dependent changes."""
    asset = unreal.load_asset(path)
    if not asset:
        raise RuntimeError("Required asset is missing: " + path)
    return asset


def actors_by_label():
    """Return the open level's actors keyed by their authored display labels."""
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
    return {actor.get_actor_label(): actor for actor in actors}


def build_grid_material(material):
    """Build a UV grid with exactly 20 intervals across each 1219.2 cm face.

    Every face uses the built-in 100 cm cube's 0–1 UV range. The actor scale
    makes that range 1219.2 cm, so one twentieth is 60.96 cm. The HLSL node
    keeps the graph reusable and requires no imported texture.
    """
    library = unreal.MaterialEditingLibrary
    library.delete_all_material_expressions(material)
    uv = library.create_material_expression(
        material, unreal.MaterialExpressionTextureCoordinate, -450, 0
    )
    grid = library.create_material_expression(
        material, unreal.MaterialExpressionCustom, -150, 0
    )
    grid.set_editor_property("description", "60.96 cm grid on 1219.2 cm faces")
    grid.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    uv_input = unreal.CustomInput()
    uv_input.set_editor_property("input_name", "UV")
    grid.set_editor_property("inputs", [uv_input])
    grid.set_editor_property(
        "code",
        "float2 cell = frac(UV * 20.0);\n"
        "float edge = min(min(cell.x, 1.0-cell.x), min(cell.y, 1.0-cell.y));\n"
        "float line = 1.0 - smoothstep(0.004, 0.014, edge);\n"
        "return lerp(float3(0.94,0.94,0.94), float3(0.52,0.52,0.52), line);",
    )
    library.connect_material_expressions(uv, "", grid, "UV")
    library.connect_material_property(grid, "", unreal.MaterialProperty.MP_BASE_COLOR)
    library.recompile_material(material)
    unreal.EditorAssetLibrary.save_asset(GRID_MATERIAL_PATH)


def build_ball_material(material):
    """Give the temporary sphere a matte warm red for clear visual inspection."""
    library = unreal.MaterialEditingLibrary
    library.delete_all_material_expressions(material)
    color = library.create_material_expression(
        material, unreal.MaterialExpressionConstant3Vector, -200, 0
    )
    color.set_editor_property("constant", unreal.LinearColor(0.8, 0.08, 0.06, 1))
    library.connect_material_property(color, "", unreal.MaterialProperty.MP_BASE_COLOR)
    roughness = library.create_material_expression(
        material, unreal.MaterialExpressionConstant, -200, 160
    )
    roughness.set_editor_property("r", 0.72)
    library.connect_material_property(
        roughness, "", unreal.MaterialProperty.MP_ROUGHNESS
    )
    library.recompile_material(material)
    unreal.EditorAssetLibrary.save_asset(BALL_MATERIAL_PATH)


def configure_meshes(actors, grid_material, ball_material):
    """Assign authored materials and keep the sphere free of simulated physics."""
    for label in ROOM_LABELS:
        mesh = actors[label].get_component_by_class(unreal.StaticMeshComponent)
        mesh.set_material(0, grid_material)
    sphere = actors["TemporarySphere"]
    mesh = sphere.get_component_by_class(unreal.StaticMeshComponent)
    mesh.set_material(0, ball_material)
    mesh.set_simulate_physics(False)
    sphere.set_actor_enable_collision(False)


def configure_lighting(actors):
    """Use large neutral area sources for soft shadows inside the enclosed room."""
    for label, intensity, width, height in (
        ("KeyAreaLight", 9000.0, 500.0, 400.0),
        ("FillAreaLight", 4500.0, 350.0, 300.0),
    ):
        light = actors[label].get_component_by_class(unreal.RectLightComponent)
        light.set_editor_property("intensity", intensity)
        light.set_editor_property("attenuation_radius", 2600.0)
        light.set_editor_property("source_width", width)
        light.set_editor_property("source_height", height)
        light.set_editor_property("light_color", unreal.Color(255, 255, 255, 255))
        # The fill lifts dark surfaces without casting a second ball silhouette.
        if label == "FillAreaLight":
            light.set_editor_property("cast_shadows", False)
    sky = actors["SkyLight"].get_component_by_class(unreal.SkyLightComponent)
    sky.set_editor_property("intensity", 0.6)


def configure_camera(actors):
    """Fix the camera outside the open front, aimed into the room."""
    camera = actors["BoingCamera"]
    camera.set_editor_property("auto_activate_for_player", unreal.AutoReceiveInput.PLAYER0)
    component = camera.get_component_by_class(unreal.CineCameraComponent)
    component.set_editor_property("current_focal_length", 23.4)
    component.set_editor_property("constrain_aspect_ratio", True)
    component.set_editor_property("aspect_ratio", 16.0 / 9.0)
    post = actors["BoingPostProcess"]
    post.set_editor_property("unbound", True)


def main():
    """Validate scope, configure assets and actors, then leave map saving to CLI."""
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    if world.get_path_name().split(".")[0] != LEVEL_PATH:
        raise RuntimeError("Refusing to edit another level: " + world.get_path_name())
    actors = actors_by_label()
    required = set(ROOM_LABELS) | {
        "TemporarySphere", "KeyAreaLight", "FillAreaLight", "SkyLight",
        "BoingCamera", "BoingPostProcess",
    }
    missing = required - set(actors)
    if missing:
        raise RuntimeError("Missing scene actors: " + ", ".join(sorted(missing)))
    grid = require_asset(GRID_MATERIAL_PATH)
    ball = require_asset(BALL_MATERIAL_PATH)
    build_grid_material(grid)
    build_ball_material(ball)
    configure_meshes(actors, grid, ball)
    configure_lighting(actors)
    configure_camera(actors)
    print("Configured", LEVEL_PATH, "with", len(actors), "actors")


main()
