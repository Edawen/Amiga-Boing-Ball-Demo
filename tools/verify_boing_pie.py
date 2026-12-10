# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Verify the pawn-free Boing runtime from the active Play In Editor world.

Run using Unreal Remote CLI while L_Boing is playing. The probe only reads
the gameplay copy and checks the sphere against all four camera side planes.
"""

from itertools import product
import math

import unreal


XY_LIMIT_CM = 487.68
Z_LIMITS_CM = (121.92, 1097.28)
BALL_RADIUS_CM = 121.92


def frustum_clearances(camera_component):
    """Return the minimum horizontal and vertical clearance of the full ball."""
    location = camera_component.get_world_location()
    rotation = camera_component.get_world_rotation()
    pitch = math.radians(rotation.pitch)
    yaw = math.radians(rotation.yaw)
    roll = math.radians(rotation.roll)

    forward = (math.cos(pitch) * math.cos(yaw), math.cos(pitch) * math.sin(yaw), math.sin(pitch))
    level_right = (-math.sin(yaw), math.cos(yaw), 0.0)
    level_up = (-math.sin(pitch) * math.cos(yaw), -math.sin(pitch) * math.sin(yaw), math.cos(pitch))
    right = tuple(math.cos(roll) * side - math.sin(roll) * up for side, up in zip(level_right, level_up))
    up = tuple(math.sin(roll) * side + math.cos(roll) * top for side, top in zip(level_right, level_up))

    horizontal = math.radians(camera_component.get_editor_property("field_of_view")) / 2
    aspect = camera_component.get_editor_property("aspect_ratio")
    vertical = math.atan(math.tan(horizontal) / aspect)
    limits = (-XY_LIMIT_CM, XY_LIMIT_CM)
    clearances = []
    for x, y, z in product(limits, limits, Z_LIMITS_CM):
        offset = (x - location.x, y - location.y, z - location.z)
        depth = math.fsum(a * b for a, b in zip(forward, offset))
        side = math.fsum(a * b for a, b in zip(right, offset))
        height = math.fsum(a * b for a, b in zip(up, offset))
        clearances.append((
            depth * math.sin(horizontal) - abs(side) * math.cos(horizontal) - BALL_RADIUS_CM,
            depth * math.sin(vertical) - abs(height) * math.cos(vertical) - BALL_RADIUS_CM,
        ))
    return tuple(min(values) for values in zip(*clearances))


def main():
    """Check gameplay framework actors, the authored view target, and framing."""
    editor = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
    world = editor.get_game_world()
    assert world is not None and world.get_name() == "L_Boing", "Run this probe in Boing PIE"
    gameplay = unreal.GameplayStatics
    pawns = gameplay.get_all_actors_of_class(world, unreal.Pawn)
    assert not pawns, f"Unexpected PIE pawns: {[pawn.get_name() for pawn in pawns]}"
    game_mode = gameplay.get_game_mode(world)
    assert game_mode is not None and game_mode.get_class().get_name() == "BoingGameMode", game_mode
    controller = gameplay.get_player_controller(world, 0)
    assert controller is not None, "The local PlayerController is missing"
    assert gameplay.get_player_pawn(world, 0) is None, "Controller possesses a pawn"
    camera = controller.get_view_target()
    assert camera is not None and camera.get_actor_label() == "BoingCamera", camera
    component = camera.get_component_by_class(unreal.CameraComponent)
    horizontal, vertical = frustum_clearances(component)
    assert min(horizontal, vertical) > 0, (horizontal, vertical)
    print(f"mode=BoingGameMode controller={controller.get_name()} pawns={len(pawns)} "
          f"camera={camera.get_actor_label()} horizontal_clearance_cm={horizontal:.6f} "
          f"vertical_clearance_cm={vertical:.6f}")


if __name__ == "__main__":
    main()
