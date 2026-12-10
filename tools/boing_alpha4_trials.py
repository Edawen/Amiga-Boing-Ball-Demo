# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Version-4 fixture construction and production custom-scene telemetry in live Unreal."""

from copy import deepcopy


def surface(pattern=0, primary=(.78, .78, .78), **overrides):
    """Return a complete linear-color procedural material for the version-4 codec."""
    return dict(pattern=pattern, cell_size_cm=[60.96, 60.96], primary=[*primary, 1],
                secondary=[.85, .85, .82, 1], grid_color=[.15, .15, .15, 1],
                grid_spacing_cm=60.96, grid_width_cm=4.63296, grid_overlay=False,
                metallic=0, roughness=.95, specular=.08, reflection=0) | overrides


def light(identity, name, kind, position, angles, color, intensity, shadows):
    """Define one local runtime emitter with units and bounded source geometry."""
    return dict(id=identity, name=name, type=kind, enabled=True, cast_shadows=shadows,
                position_cm=position, orientation_deg=angles, color=[*color, 1], use_temperature=False,
                temperature_k=6500, intensity=intensity, attenuation_radius_cm=2400,
                source_radius_cm=70, source_width_cm=550, source_height_cm=430,
                inner_cone_deg=20, outer_cone_deg=45)


def custom_library(style, count, settings):
    """Build isolated fixtures for scene verification, scaling and the customized soak."""
    from tools.boing_alpha3_trials import library_for, stress_library

    result = stress_library(count, settings) if count > 4 else library_for(
        "ornaments" if style == "ornaments" else "metallic", settings)
    result["version"] = 4
    working = result["working"]
    rows = working["resolved_balls"][:count]
    if style == "ornaments":
        palette = ((.72, .025, .055), (.04, .42, .08), (.96, .67, .06),
                   (.88, .9, .92), (.3, .1, .62), (.03, .26, .55))
        for index, row in enumerate(rows):
            row["material"].update(pattern=0, primary=list(palette[index % len(palette)]), metallic=.48,
                                   roughness=.17, coat=.78)
    elif count > 4:
        templates = library_for("metallic", settings)["working"]["resolved_balls"]
        for index, row in enumerate(rows):
            row["material"] = templates[index % len(templates)]["material"]
    working["ball_set"].update(instances=rows, last_id=str(count))
    working["resolved_balls"] = deepcopy(rows)
    if count == 1:
        working["ball"] = deepcopy(rows[0]["ball"])
        working["material"] = deepcopy(rows[0]["material"])
        working["settings"]["initial_velocity"] = working["ball"]["velocity_cm_s"]
        working["settings"]["angular_velocity"] = working["ball"]["angular_rad_s"]
        working["ball_set"].update(instances=[], last_id="0")
        working["resolved_balls"] = []
    floor = surface(primary=(.28, .34, .43), metallic=.7, roughness=.18, specular=.62, reflection=.85)
    red = surface(1, (.48, .019, .025), roughness=.72, specular=.22)
    black = surface(1, (.018, .021, .025), roughness=.72, specular=.22)
    solid = surface(2, (.31, .40, .48), roughness=.72, specular=.22)
    icy = surface(2, (.67, .77, .85), roughness=.52, specular=.3)
    colors = {
        "reflective": [floor, solid, solid, solid, solid],
        "red": [red] * 5,
        "black": [black] * 5,
        "independent": [floor, icy, red, black, solid],
        "solid": [solid] * 5,
        "ornaments": [floor, icy, icy, icy, icy],
    }[style]
    size = {
        "red": [1300, 1200, 1219.2], "black": [1219.2, 1380, 1219.2],
        "solid": [1360, 1350, 1320], "independent": [1500, 1300, 1420],
        "ornaments": [1500, 1450, 1320], "reflective": [1500, 1450, 1320],
    }[style]
    working.update(room={"size_cm": size, "materials": [""] * 5, "recommended_ball_set": ""},
                   room_material=deepcopy(colors[0]), surfaces=deepcopy(colors))
    if style == "ornaments":
        lights = [
            light(1, "Warm key", 2, [0, -500, 1050], [-34, 90, 0], (1, .77, .53), 6700, True),
            light(2, "Red rim", 0, [-430, 300, 660], [0, 0, 0], (1, .035, .075), 4200, False),
            light(3, "Green rim", 0, [430, 280, 860], [0, 0, 0], (.035, 1, .2), 4100, False),
        ]
    else:
        lights = [
            light(1, "Key", 2, [-310, -460, 1070], [-30, 60, 0], (1, 1, 1), 7200, True),
            light(2, "Fill", 2, [350, -410, 830], [-20, 125, 0], (.77, .88, 1), 4200, False),
            light(3, "Rim", 1, [0, 360, 1070], [-50, -90, 0], (1, 1, 1), 3600, False),
        ]
    working["lighting"] = {"authored": False, "lights": lights}
    return result


def observe(path, count, size):
    """Measure presentation and startup bounds in the actual playing world."""
    import ctypes
    import json
    from itertools import product
    import math
    from pathlib import Path
    from statistics import median
    import time
    import traceback
    import unreal

    output = Path(path)
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
    bridge, = (obj for obj in unreal.ObjectIterator(unreal.BoingWorldSubsystem) if obj.get_outer() == world)
    player = unreal.GameplayStatics.get_player_controller(world, 0)
    assert bridge.get_active_ball_count() == count
    assert not unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Pawn)
    meshes = unreal.GameplayStatics.get_all_actors_of_class(world, unreal.StaticMeshActor)
    rooms = tuple(actor for actor in meshes if actor.actor_has_tag("Boing.CustomRoom"))
    lights = tuple(actor for actor in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor)
                   if actor.actor_has_tag("Boing.CustomLight"))
    assert len(rooms) == 6 and len(lights) == 3, (len(rooms), len(lights))
    surfaces = [actor.static_mesh_component for actor in rooms
                if isinstance(actor.static_mesh_component.get_material(0), unreal.MaterialInstanceDynamic)]
    assert len(surfaces) == 5 and len({mesh.get_material(0).get_path_name() for mesh in surfaces}) == 5
    expected_locations = [(0, 0, -1), (0, 0, size[2] + 1), (0, size[1]/2 + 1, size[2]/2),
                          (-size[0]/2 - 1, 0, size[2]/2), (size[0]/2 + 1, 0, size[2]/2)]
    assert sorted(expected_locations) == sorted((m.get_world_location().x, m.get_world_location().y,
                                                  m.get_world_location().z) for m in surfaces)
    if count == 1:
        radii = [78]
    else:
        balls = [actor.static_mesh_component for actor in meshes if actor.actor_has_tag("BoingBallInstance")]
        radii = [mesh.get_world_scale().x * 50 for mesh in balls]
    camera = player.get_view_target().get_component_by_class(unreal.CameraComponent)
    margins = []
    for wide in (False, True):
        assert bridge.set_wide_view(wide)
        h = math.radians(camera.get_editor_property("field_of_view")) / 2
        v = math.atan(math.tan(h) / camera.get_editor_property("aspect_ratio"))
        origin = camera.get_world_location()
        assert origin.y <= -size[1]/2 - 10
        margin = math.inf
        for r in radii:
            bounds = ((-size[0]/2 + r, size[0]/2 - r), (-size[1]/2 + r, size[1]/2 - r), (r, size[2] - r))
            for xyz in product(*bounds):
                delta = unreal.Vector(*xyz) - origin
                forward, right, up = (delta.x * axis.x + delta.y * axis.y + delta.z * axis.z
                                      for axis in (camera.get_forward_vector(), camera.get_right_vector(), camera.get_up_vector()))
                margin = min(margin, forward * math.sin(h) - abs(right) * math.cos(h) - r,
                             forward * math.sin(v) - abs(up) * math.cos(v) - r)
        assert margin > 0
        margins.append(margin)
    assert bridge.set_wide_view(False)
    class ProcessMemory(ctypes.Structure):
        """Win32 PROCESS_MEMORY_COUNTERS_EX fields for the managed Unreal process."""

        _fields_ = [("cb", ctypes.c_uint32), ("PageFaultCount", ctypes.c_uint32)] + [
            (name, ctypes.c_size_t) for name in ("PeakWorkingSetSize", "WorkingSetSize", "QuotaPeakPagedPoolUsage",
                "QuotaPagedPoolUsage", "QuotaPeakNonPagedPoolUsage", "QuotaNonPagedPoolUsage", "PagefileUsage",
                "PeakPagefileUsage", "PrivateUsage")]

    frames, simulation = [], []
    start = last = time.perf_counter()
    initial = bridge.get_simulation_seconds()

    def tick(_delta):
        """Sample settled Slate frame intervals and native production playback timing."""
        nonlocal last
        now = time.perf_counter()
        frames.append((now - last) * 1000)
        simulation.append(bridge.get_last_playback_microseconds())
        last = now
        if now - start < 6:
            return
        try:
            assert bridge.get_simulation_seconds() - initial > 4
            ordered = sorted(frames[20:])
            assert len(ordered) > 100
            current_process = ctypes.windll.kernel32.GetCurrentProcess
            current_process.restype = ctypes.c_void_p
            process = current_process()
            memory_info = ctypes.windll.psapi.GetProcessMemoryInfo
            memory_info.argtypes = (ctypes.c_void_p, ctypes.POINTER(ProcessMemory), ctypes.c_uint32)
            memory = ProcessMemory()
            memory.cb = ctypes.sizeof(memory)
            assert memory_info(process, ctypes.byref(memory), memory.cb)
            result = {"working_set_bytes": memory.WorkingSetSize, "private_commit_bytes": memory.PrivateUsage,
                      "balls": count, "lights": len(lights), "room_cm": size, "viewport": list(player.get_viewport_size()),
                      "lumen_hardware_ray_tracing": unreal.SystemLibrary.get_console_variable_int_value(
                          "r.Lumen.HardwareRayTracing"),
                      "normal_clearance_cm": margins[0], "wide_clearance_cm": margins[1],
                      "samples": len(ordered), "frame_median_ms": median(ordered),
                      "frame_p95_ms": ordered[int(.95 * (len(ordered) - 1))],
                      "playback_median_us": median(simulation[20:]), "playback_max_us": max(simulation[20:])}
            (output / "result.json").write_text(json.dumps(result, indent=2), encoding="utf-8")
        except Exception:
            (output / "error.txt").write_text(traceback.format_exc(), encoding="utf-8")
        finally:
            unreal.unregister_slate_post_tick_callback(handle)

    handle = unreal.register_slate_post_tick_callback(tick)


def switch_scenes(path):
    """Verify that named room, lighting and Ball Set changes clean up superseded runtime actors."""
    import json
    from pathlib import Path
    import time
    import traceback
    import unreal

    output = Path(path)
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
    bridge, = (obj for obj in unreal.ObjectIterator(unreal.BoingWorldSubsystem) if obj.get_outer() == world)
    tests = iter((("factory:checkered-room", 6, 3, 4, "room"),
                  ("factory:festive-lighting", 6, 3, 4, "lighting"),
                  ("factory:metallic-set", 6, 3, 3, "balls"),
                  ("factory:reflective-room", 6, 3, 3, "room"),
                  ("factory:room", 0, 3, 3, "room"),
                  ("factory:lighting", 0, 0, 3, "lighting"),
                  ("factory:demonstration", 0, 0, 1, "balls")))
    tags = {"room": "Boing.CustomRoom", "lighting": "Boing.CustomLight", "balls": "BoingBallInstance"}
    observations = []
    due = time.monotonic() + .3

    def snapshot():
        """Capture live actor identities so cleanup is distinguishable from hidden presentation."""
        actors = unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor)
        return {category: {actor.get_path_name() for actor in actors if actor.actor_has_tag(tag)}
                for category, tag in tags.items()}

    def step(_delta):
        """Apply a named component, then account for every still-owned runtime actor."""
        nonlocal due
        if time.monotonic() < due:
            return
        try:
            record = next(tests, None)
            if record is None:
                (output / "result.json").write_text(json.dumps(observations, indent=2), encoding="utf-8")
                unreal.unregister_slate_post_tick_callback(handle)
                return
            preset, rooms, lights, balls, changed = record
            before = snapshot()
            assert bridge.apply_scene_preset(preset), preset
            after = snapshot()
            assert (len(after["room"]), len(after["lighting"]), bridge.get_active_ball_count()) == (
                rooms, lights, balls), (preset, after)
            assert not before[changed] & after[changed], (preset, before[changed] & after[changed])
            assert not unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Pawn)
            observations.append({"preset": preset, "surfaces_and_backdrop": rooms, "lights": lights, "balls": balls})
            due = time.monotonic() + .35
        except Exception:
            (output / "error.txt").write_text(traceback.format_exc(), encoding="utf-8")
            unreal.unregister_slate_post_tick_callback(handle)

    handle = unreal.register_slate_post_tick_callback(step)
