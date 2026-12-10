# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Construct repeatable v3 Ball Set fixtures and observe physical presentations in PIE."""

from copy import deepcopy


def library_for(name, settings):
    """Build a deterministic test arrangement with sealed appearance and physical rows."""
    from tools.boing_alpha2_material_trials import library_for as single

    types = {
        "checkerboard": ("original", "original", "original"),
        "metallic": ("chrome", "gold", "silver", "original"),
        "beach": ("beach-ball", "beach-ball", "beach-ball"),
        "ornaments": ("glossy-ornament", "glossy-ornament", "glossy-ornament", "glossy-ornament"),
    }[name]
    centers = ((-260, 0, 480), (260, 0, 480), (160, 285, 670), (-190, -285, 730))
    velocities = ((550, 75, 1230), (-480, 75, 1230), (326, -370, 1120), (-375, 405, 985))
    palette = ((.72, .025, .055), (.04, .42, .08), (.96, .67, .06), (.88, .9, .92))
    result = deepcopy(single("original", settings, [0, 0, 400], [0, 0, 0], 243.84))
    result["version"] = 3
    working = result["working"]
    working["settings"] = deepcopy(settings)
    rows = []
    for index, material in enumerate(types):
        data = single(material, settings, list(centers[index]), [12 * index, -5 * index, 8 * index],
                      156 + 16 * index)["working"]
        ball, appearance = data["ball"], data["material"]
        ball.update(velocity_cm_s=list(velocities[index]), angular_rad_s=[.4 + index * .1, 1.4, .6],
                    mass_kg=1.5 + index * .8, material="")
        if name == "ornaments":
            appearance["primary"] = palette[index]
        if name == "beach":
            appearance["cap_degrees"] += index * 2
        rows.append({"id": str(index + 1), "name": f"{name} {index + 1}", "ball": ball, "material": appearance})
    working["ball_set"] = {"placement": "manual", "seed": 0, "last_id": str(len(rows)), "instances": rows}
    working["resolved_balls"] = deepcopy(rows)
    return result


def stress_library(count, settings):
    """Construct the same separated grid geometry as the native stress sweep."""
    value = library_for("checkerboard", settings)
    working = value["working"]
    template = deepcopy(working["resolved_balls"][0])
    rows = []
    for index in range(count):
        x, y, z = index % 4, index // 4 % 4, index // 16
        row = deepcopy(template)
        ball = row["ball"]
        row["id"] = str(index + 1)
        row["name"] = f"Stress ball {index+1}"
        ball.update(diameter_cm=72 + 2 * (index % 7), mass_kg=1 + index % 5,
                    position_cm=[-315 + 210 * x, -315 + 210 * y, 125 + 235 * z],
                    velocity_cm_s=[(1 if index % 2 else -1) * (105 + 2 * index),
                                   (1 if index % 3 else -1) * (85 + 3 * index), 200 + 2 * index])
        rows.append(row)
    working["settings"]["restitution"] = .96
    working["ball_set"].update(instances=rows, last_id=str(count))
    working["resolved_balls"] = deepcopy(rows)
    return value


def envelope_clearance(camera, radii):
    """Compute signed frustum clearance from each radius-inset room corner."""
    from itertools import product
    import math
    import unreal

    location = camera.get_world_location()
    horizontal = math.radians(camera.get_editor_property("field_of_view")) / 2
    vertical = math.atan(math.tan(horizontal) / camera.get_editor_property("aspect_ratio"))
    forward = camera.get_forward_vector()
    right = camera.get_right_vector()
    up = camera.get_up_vector()
    def dot(a, b):
        """Dot Unreal vectors in world coordinates."""
        return a.x*b.x + a.y*b.y + a.z*b.z

    distances = []
    for r in radii:
        side = (-609.6 + r, 609.6 - r)
        for x, y, z in product(side, side, (r, 1219.2 - r)):
            delta = unreal.Vector(x, y, z) - location
            depth = dot(forward, delta)
            distances.extend((depth * math.sin(horizontal) - abs(dot(right, delta)) * math.cos(horizontal) - r,
                              depth * math.sin(vertical) - abs(dot(up, delta)) * math.cos(vertical) - r))
    return min(distances)


def observe(path, count, stress=False):
    """Verify the live scene and check object-relative motion with real frame intervals."""
    from pathlib import Path
    from statistics import median
    import json
    import math
    import time
    import traceback
    import unreal

    folder = Path(path)
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
    bridge, = (obj for obj in unreal.ObjectIterator(unreal.BoingWorldSubsystem) if obj.get_outer() == world)
    player = unreal.GameplayStatics.get_player_controller(world, 0)
    assert not unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Pawn)
    assert bridge.get_active_ball_count() == count
    actors = tuple(a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.StaticMeshActor)
                   if a.actor_has_tag("BoingBallInstance"))
    assert len(actors) == count
    asset = [a.static_mesh_component.get_material(0) for a in actors]
    custom = [m.get_path_name() for m in asset if isinstance(m, unreal.MaterialInstanceDynamic)]
    assert len(custom) == len(set(custom)), custom
    radii = [a.static_mesh_component.static_mesh.get_bounds().sphere_radius * a.static_mesh_component.get_world_scale().x for a in actors]
    if stress:
        assert all(35 < r < 44 for r in radii), radii
    else:
        assert all(70 < r < 120 for r in radii) and len(set(radii)) == count, radii
    camera = player.get_view_target().get_component_by_class(unreal.CameraComponent)
    assert bridge.set_wide_view(True)
    wide_margin = envelope_clearance(camera, radii)
    wide_location = player.get_view_target().get_actor_location()
    assert bridge.set_wide_view(False)
    normal_location = player.get_view_target().get_actor_location()
    normal_margin = envelope_clearance(camera, radii)
    assert wide_margin > normal_margin > 0, (wide_margin, normal_margin)
    retreat = math.dist((wide_location.x, wide_location.y, wide_location.z),
                        (normal_location.x, normal_location.y, normal_location.z))
    assert 474.9 < retreat < 475.1
    first = [(a.get_actor_location(), a.get_actor_rotation()) for a in actors]
    original_time = bridge.get_simulation_seconds()
    start = last = time.perf_counter()
    samples = []

    def finish(_delta):
        """Measure ordinary PIE ticks and retain the first actionable error."""
        nonlocal last
        now = time.perf_counter()
        samples.append((now - last) * 1000)
        last = now
        if now - start < 2.5:
            return
        try:
            actual = [(a.get_actor_location(), a.get_actor_rotation()) for a in actors]
            assert all(math.dist((p.x, p.y, p.z), (q.x, q.y, q.z)) > 5
                       and (r.roll, r.pitch, r.yaw) != (s.roll, s.pitch, s.yaw)
                       for (p, r), (q, s) in zip(actual, first))
            assert all(abs(p.x) <= 609.6 - radius + .01 and abs(p.y) <= 609.6 - radius + .01
                       and radius - .01 <= p.z <= 1219.2 - radius + .01
                       for (p, _), radius in zip(actual, radii))
            assert bridge.get_simulation_seconds() - original_time > 1.5
            assert bridge.get_active_ball_count() == count
            result = {"count": count, "radii_cm": radii, "materials": [m.get_path_name() for m in asset],
                      "pawn_free": True, "wide_retreat_cm": retreat,
                      "normal_clearance_cm": normal_margin, "wide_clearance_cm": wide_margin,
                      "independent_spin_and_motion": True, "sample_count": len(samples),
                      "slate_tick_median_ms": median(samples[2:])}
            (folder / "result.json").write_text(json.dumps(result, indent=2), encoding="utf-8")
        except Exception:
            (folder / "error.txt").write_text(traceback.format_exc(), encoding="utf-8")
        finally:
            unreal.unregister_slate_post_tick_callback(handle)

    handle = unreal.register_slate_post_tick_callback(finish)


def switch_factories(path):
    """Exercise native preset load and old gameplay actor cleanup in one live world."""
    from pathlib import Path
    import json
    import time
    import traceback
    import unreal

    folder = Path(path)
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
    bridge, = (obj for obj in unreal.ObjectIterator(unreal.BoingWorldSubsystem) if obj.get_outer() == world)
    scenarios = [("factory:metallic-set", 3), ("factory:checkerboard-set", 3), ("factory:ornaments-set", 6),
                 ("factory:beach-set", 3), ("factory:metallic-set", 3), ("factory:ball-set", 0)]
    current = 0
    previous = set()
    observed = []
    due = time.monotonic() + .4

    def actors():
        """Read only tagged runtime sphere actors from the current PIE world."""
        return tuple(a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.StaticMeshActor)
                     if a.actor_has_tag("BoingBallInstance"))

    def switch(_delta):
        """Let each previous set tear down before verifying the next presentation."""
        nonlocal current, previous, due
        if time.monotonic() < due:
            return
        try:
            if current % 2 == 0:
                previous = {a.get_path_name() for a in actors()}
                identity, _ = scenarios[current//2]
                assert bridge.apply_ball_set_preset(identity), identity
            else:
                identity, expected = scenarios[current//2]
                active = actors()
                names = {a.get_path_name() for a in active}
                assert len(names) == expected and not previous.intersection(names), (identity, names, previous)
                assert bridge.get_active_ball_count() == max(1, expected), identity
                custom = [a.static_mesh_component.get_material(0).get_path_name() for a in active
                          if isinstance(a.static_mesh_component.get_material(0), unreal.MaterialInstanceDynamic)]
                assert len(custom) == len(set(custom))
                observed.append({"factory": identity, "owned_actors": len(names), "private_materials": len(custom)})
            current += 1
            due = time.monotonic() + .22
            if current == 2 * len(scenarios):
                (folder / "result.json").write_text(json.dumps(observed, indent=2), encoding="utf-8")
                unreal.unregister_slate_post_tick_callback(handle)
        except Exception:
            (folder / "error.txt").write_text(traceback.format_exc(), encoding="utf-8")
            unreal.unregister_slate_post_tick_callback(handle)

    handle = unreal.register_slate_post_tick_callback(switch)
