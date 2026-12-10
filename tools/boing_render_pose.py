# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Set or inspect a diagnostic pose in the playing copy of L_Boing.

Put a JSON request in Saved/v040/pose-request.json when calling this tool.
The request can select an alternate pose or the baseline comparison camera.
No authored actors or assets are saved.
"""
import json
from pathlib import Path

import unreal


POSE = (110, -140, 285)
ROTATION = (19, 31, 17)


def xyz(vector):
    """Return a vector as three JSON numbers."""
    return [vector.x, vector.y, vector.z]


def angles(rotation):
    """Return Unreal Euler angles in pitch, yaw, roll order."""
    return [rotation.pitch, rotation.yaw, rotation.roll]


def apply_pose(world, controller, mesh, request):
    """Pause PIE and move the visible ball without changing solver parameters."""
    gameplay = unreal.GameplayStatics
    if not gameplay.is_game_paused(world) and not gameplay.set_game_paused(world, True):
        raise RuntimeError("Could not pause the gameplay copy")
    position = request.get("position_cm", POSE)
    pitch, yaw, roll = request.get("rotation_deg", ROTATION)
    mesh.set_world_location_and_rotation(unreal.Vector(*position),
                                         unreal.Rotator(pitch=pitch, yaw=yaw, roll=roll), False, True)
    manager = controller.get_editor_property("player_camera_manager")
    if hasattr(manager, "set_game_camera_cut_this_frame"):
        manager.set_game_camera_cut_this_frame()
    assert xyz(mesh.get_world_location()) == list(position)


def apply_camera(controller, request, evidence_directory):
    """Move the diagnostic camera while PIE is running so the view can update."""
    view = controller.get_view_target()
    assert view.get_actor_label() == "BoingCamera"
    camera_path = {
        "baseline": evidence_directory / "baseline-renderer.json",
        "final": evidence_directory / "camera-result.json",
    }.get(request.get("camera"))
    if camera_path:
        source = json.loads(camera_path.read_text(encoding="utf-8-sig"))["camera"]
        pitch, yaw, roll = source["rotation_deg"]
        view.set_actor_location_and_rotation(unreal.Vector(*source["location_cm"]),
                                            unreal.Rotator(pitch=pitch, yaw=yaw, roll=roll), False, True)


def main():
    """Validate the Boing runtime and capture the actual camera and material state."""
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
    assert world and world.get_name() == "L_Boing", "Expected Boing PIE"
    gameplay = unreal.GameplayStatics
    controller = gameplay.get_player_controller(world, 0)
    assert gameplay.get_game_mode(world).get_class().get_name() == "BoingGameMode"
    assert not gameplay.get_all_actors_of_class(world, unreal.Pawn)
    actors = {actor.get_actor_label(): actor
              for actor in gameplay.get_all_actors_of_class(world, unreal.StaticMeshActor)}
    mesh = actors["BoingBall"].get_component_by_class(unreal.StaticMeshComponent)
    floor = actors["Floor"].get_component_by_class(unreal.StaticMeshComponent)
    directory = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir())) / "v040"
    request_path = directory / "pose-request.json"
    request = json.loads(request_path.read_text(encoding="utf-8-sig")) if request_path.exists() else {}
    if request.get("camera"):
        if gameplay.is_game_paused(world):
            assert gameplay.set_game_paused(world, False)
        apply_camera(controller, request, directory)
    if not request.get("inspect_only") and not request.get("camera_only"):
        apply_pose(world, controller, mesh, request)
        material = floor.get_material(0)
        if isinstance(material, unreal.MaterialInstanceDynamic):
            rotation = mesh.get_world_rotation()
            values = {
                "ReflectionBallCenter": mesh.get_world_location(),
                "ReflectionAxisX": unreal.MathLibrary.get_forward_vector(rotation),
                "ReflectionAxisY": unreal.MathLibrary.get_right_vector(rotation),
                "ReflectionAxisZ": unreal.MathLibrary.get_up_vector(rotation),
            }
            for name, vector in values.items():
                material.set_vector_parameter_value(name, unreal.LinearColor(*xyz(vector), 1))
    view = controller.get_view_target()
    camera = view.get_component_by_class(unreal.CineCameraComponent)
    label = str(request.get("label", "comparison-pose"))
    assert label.replace("-", "").isalnum()
    data = {
        "label": label, "paused": gameplay.is_game_paused(world),
        "view_target": view.get_actor_label(), "pawns": 0,
        "floor_material": floor.get_material(0).get_path_name(),
        "sphere_mesh": mesh.get_editor_property("static_mesh").get_path_name(),
        "camera": {
            "location_cm": xyz(view.get_actor_location()), "rotation_deg": angles(view.get_actor_rotation()),
            "lens_mm": camera.get_editor_property("current_focal_length"),
            "horizontal_fov_deg": camera.get_editor_property("field_of_view"),
            "aspect": camera.get_editor_property("aspect_ratio"),
        },
        "location_cm": xyz(mesh.get_world_location()), "rotation_deg": angles(mesh.get_world_rotation()),
        "chaos": mesh.is_simulating_physics(), "collision": str(mesh.get_collision_enabled()),
    }
    material = floor.get_material(0)
    if isinstance(material, unreal.MaterialInstanceDynamic):
        radius = material.get_scalar_parameter_value("Radius")
        center = material.get_vector_parameter_value("ReflectionBallCenter")
        data["reflection"] = {"radius_cm": radius, "center_cm": [center.r, center.g, center.b]}
    (directory / f"{label}.json").write_text(json.dumps(data, indent=2) + "\n", encoding="utf-8")
    print(data)


if __name__ == "__main__":
    main()

