# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Capture consecutive native-viewport frames from diagnostic Boing PIE.

Read Saved/v040/corrections/request.json and write one folder per capture.
The request supplies resolution and profiles. Each profile supplies label, mode
(fixed or moving), frame count, and optional light, post or console overrides.
Scene parameters and renderer CVar values are restored on exit. The floating
preview remains at the requested capture dimensions. This tool saves evidence
under Saved only.
"""
import ctypes
from ctypes import wintypes
import json
import math
import os
from pathlib import Path
import re
import time

import unreal


SYSTEM = unreal.SystemLibrary
GAMEPLAY = unreal.GameplayStatics
DIRECTORY = Path(unreal.Paths.convert_relative_path_to_full(
    unreal.Paths.project_saved_dir())) / "v040" / "corrections"
SETTLE_FRAMES = 180
MOTION_PERIOD = 120
FIXED_POSE = (110, -140, 285, 19, 31, 17)
CVARS = (
    "r.ScreenPercentage", "r.SecondaryScreenPercentage.GameViewport",
    "r.DynamicRes.OperationMode", "r.AntiAliasingMethod",
    "r.TSR.History.ScreenPercentage", "r.Shadow.Virtual.Enable", "r.RayTracing.Shadows",
    "r.Shadow.Virtual.SMRT.RayCountLocal", "r.Shadow.Virtual.SMRT.SamplesPerRayLocal",
    "r.Lumen.HardwareRayTracing", "r.Lumen.DiffuseIndirect.Allow", "r.ReflectionMethod",
    "r.Lumen.ScreenProbeGather.Temporal",
    "r.Lumen.ScreenProbeGather.Temporal.MaxFramesAccumulated",
    "r.PathTracing.SamplesPerPixel", "r.PathTracing.Denoiser", "r.PathTracing.ProgressDisplay",
)
LIGHT_FIELDS = {
    "KeyAreaLight": ("intensity", "source_width", "source_height", "contact_shadow_length",
                     "contact_shadow_casting_intensity", "cast_shadows"),
    "FillAreaLight": ("intensity",),
    "SkyLight": ("intensity",),
}
POST_FIELDS = (
    "auto_exposure_min_brightness", "auto_exposure_max_brightness",
    "lumen_scene_lighting_quality", "lumen_final_gather_quality",
    "lumen_reflection_quality", "motion_blur_amount",
)
USER32 = ctypes.windll.user32


def find_preview():
    """Return the handle to the sole floating preview in this Unreal process."""
    matches = []
    callback_type = ctypes.WINFUNCTYPE(wintypes.BOOL, wintypes.HWND, wintypes.LPARAM)

    @callback_type
    def visit(hwnd, _parameter):
        pid = wintypes.DWORD()
        USER32.GetWindowThreadProcessId(hwnd, ctypes.byref(pid))
        title = ctypes.create_unicode_buffer(512)
        USER32.GetWindowTextW(hwnd, title, len(title))
        if pid.value == os.getpid() and title.value.startswith("Demo_Amiga_Boing Preview ["):
            matches.append(hwnd)
        return True

    USER32.EnumWindows(visit, 0)
    if len(matches) != 1:
        raise RuntimeError(f"Expected one Boing floating preview, found {matches}")
    return matches[0]


def xyz(vector):
    """Convert an Unreal vector to numbers suitable for JSON evidence."""
    return [vector.x, vector.y, vector.z]


def moving_pose(index):
    """Repeat a near-floor bounce and turn on a stable 120-frame path."""
    phase = 2 * math.pi * (index % MOTION_PERIOD) / MOTION_PERIOD
    height = 121.92 + 230 * abs(math.sin(phase / 2))
    return (-310 * math.sin(phase), -150 + 105 * math.sin(phase), height,
            19, 31 + (index % MOTION_PERIOD) * 3, 17)


class SequenceCapture:
    """Manage viewport settling, profile transitions and consecutive screenshot requests."""

    def __init__(self, request):
        """Resolve the playing copy, save its settings and register the capture callback."""
        self.request = request
        self.size = tuple(request["size"])
        if self.size not in {(1920, 1080), (3840, 2160)}:
            raise ValueError(f"Unsupported viewport size {self.size}")
        self.profiles = iter(request["profiles"])
        self.hwnd = find_preview()
        self.world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
        assert self.world and self.world.get_name() == "L_Boing"
        self.controller = GAMEPLAY.get_player_controller(self.world, 0)
        assert self.controller.get_view_target().get_actor_label() == "BoingCamera"
        assert not GAMEPLAY.get_all_actors_of_class(self.world, unreal.Pawn)
        actors = {actor.get_actor_label(): actor for actor in
                  GAMEPLAY.get_all_actors_of_class(self.world, unreal.Actor)}
        self.mesh = actors["BoingBall"].get_component_by_class(unreal.StaticMeshComponent)
        floor = actors["Floor"].get_component_by_class(unreal.StaticMeshComponent)
        self.material = floor.get_material(0)
        assert isinstance(self.material, unreal.MaterialInstanceDynamic)
        self.volume = actors["BoingPostProcess"]
        self.original_post = self.volume.get_editor_property("settings")
        self.lights = {
            label: actors[label].get_component_by_class(
                unreal.SkyLightComponent if label == "SkyLight" else unreal.RectLightComponent)
            for label in LIGHT_FIELDS
        }
        self.original_lights = {label: {name: light.get_editor_property(name)
                                        for name in LIGHT_FIELDS[label]}
                                for label, light in self.lights.items()}
        self.original_cvars = {name: self.read_cvar(name) for name in CVARS}
        self.changed_cvars = set()
        self.original_paused = GAMEPLAY.is_game_paused(self.world)
        if not self.original_paused:
            assert GAMEPLAY.set_game_paused(self.world, True)
        self.original_transform = self.mesh.get_world_transform()
        self.set_cvars({"r.ScreenPercentage": 100, "r.SecondaryScreenPercentage.GameViewport": 100,
                        "r.DynamicRes.OperationMode": 0})
        self.profile = None
        self.resize_attempts = 0
        self.next_resize = 0
        self.callback = unreal.register_slate_post_tick_callback(self.tick)

    def run(self, command):
        """Send a console command to the floating gameplay viewport."""
        SYSTEM.execute_console_command(self.world, command, self.controller)

    @staticmethod
    def read_cvar(name):
        """Read a numeric renderer CVar for evidence and restoration."""
        return SYSTEM.get_console_variable_float_value(name)

    def set_cvars(self, values):
        """Set the requested CVars and fail if the live readback disagrees."""
        for name, value in values.items():
            if name not in self.original_cvars:
                raise ValueError(f"Unsupported renderer CVar {name}")
            if self.read_cvar(name) != value:
                self.changed_cvars.add(name)
                self.run(f"{name} {value}")
            if self.read_cvar(name) != value:
                raise RuntimeError(f"{name} did not accept {value}")

    def apply_pose(self, pose):
        """Move the visible mesh and the existing reflection inputs together."""
        x, y, z, pitch, yaw, roll = pose
        rotation = unreal.Rotator(pitch=pitch, yaw=yaw, roll=roll)
        location = unreal.Vector(x, y, z)
        self.mesh.set_world_location_and_rotation(location, rotation, False, True)
        for name, vector in (
            ("ReflectionBallCenter", location),
            ("ReflectionAxisX", unreal.MathLibrary.get_forward_vector(rotation)),
            ("ReflectionAxisY", unreal.MathLibrary.get_right_vector(rotation)),
            ("ReflectionAxisZ", unreal.MathLibrary.get_up_vector(rotation)),
        ):
            self.material.set_vector_parameter_value(name, unreal.LinearColor(*xyz(vector), 1))

    def prepare(self, profile, frame):
        """Apply one trial profile to the playing copy and record actual settings."""
        label = profile["label"]
        if not re.fullmatch(r"[a-z0-9-]+", label):
            raise ValueError(f"Invalid capture label {label}")
        self.output = DIRECTORY / label
        self.output.mkdir()
        self.profile = profile
        self.sequence = []
        self.start_time = time.monotonic()
        values = {name: self.original_cvars[name] for name in self.changed_cvars}
        values.update({"r.ScreenPercentage": 100, "r.SecondaryScreenPercentage.GameViewport": 100,
                       "r.DynamicRes.OperationMode": 0})
        values.update(profile.get("cvars", {}))
        self.set_cvars(values)
        post = self.volume.get_editor_property("settings")
        for name in POST_FIELDS:
            for field in (name, f"override_{name}"):
                post.set_editor_property(field, self.original_post.get_editor_property(field))
        for name, value in profile.get("post", {}).items():
            assert name in POST_FIELDS
            post.set_editor_property(f"override_{name}", True)
            post.set_editor_property(name, value)
        self.volume.set_editor_property("settings", post)
        for label, light in self.lights.items():
            values = self.original_lights[label] | profile.get("lights", {}).get(label, {})
            if not values.keys() <= self.original_lights[label].keys():
                raise ValueError(f"Unsupported light field for {label}")
            for name, value in values.items():
                if light.get_editor_property(name) != value:
                    light.set_editor_property(name, value)
        self.run("viewmode " + profile.get("view", "lit"))
        fixed = tuple(profile.get("pose", FIXED_POSE))
        self.apply_pose(fixed if profile["mode"] == "fixed" else
                        moving_pose(profile.get("motion_offset", 0)))
        view = self.controller.get_view_target()
        rotation = view.get_actor_rotation()
        camera = view.get_component_by_class(unreal.CineCameraComponent)
        self.evidence = {
            "profile": profile, "viewport": list(self.size),
            "camera": {"position_cm": xyz(view.get_actor_location()),
                       "rotation_deg": [rotation.pitch, rotation.yaw, rotation.roll],
                       "lens_mm": camera.get_editor_property("current_focal_length")},
            "cvars": {name: self.read_cvar(name) for name in CVARS},
            "lights": {label: {name: light.get_editor_property(name) for name in fields}
                       for label, fields in LIGHT_FIELDS.items() for light in (self.lights[label],)},
            "post": {name: post.get_editor_property(name) for name in POST_FIELDS},
            "settle_frames": profile.get("settle_frames", SETTLE_FRAMES),
            "shots": self.sequence,
        }
        self.ready_frame = frame + self.evidence["settle_frames"]
        # Move for a complete cycle before recording to avoid measuring a cold motion history.
        self.capture_frame = self.ready_frame + (MOTION_PERIOD if profile["mode"] == "moving" else 0)

    def resize(self, viewport):
        """Resize only the floating preview and allow its render target to catch up."""
        now = time.monotonic()
        if now < self.next_resize:
            return
        rect = wintypes.RECT()
        if self.resize_attempts >= 5 or not USER32.GetWindowRect(self.hwnd, ctypes.byref(rect)):
            raise RuntimeError(f"Could not set viewport to {self.size}, observed {viewport}")
        width = rect.right - rect.left + self.size[0] - viewport[0]
        height = rect.bottom - rect.top + self.size[1] - viewport[1]
        if not USER32.SetWindowPos(self.hwnd, 0, 0, 0, width, height, 0x0004 | 0x0010):
            raise RuntimeError("Could not resize the floating preview")
        self.resize_attempts += 1
        self.next_resize = now + 1

    def record(self):
        """Write evidence after the last screenshot has reached the game viewport."""
        for shot in self.sequence:
            if not (self.output / shot["file"]).is_file():
                raise RuntimeError(f'Missing frame {shot["file"]}')
        self.evidence["elapsed_seconds"] = time.monotonic() - self.start_time
        (self.output / "capture.json").write_text(json.dumps(self.evidence, indent=2) + "\n",
                                                 encoding="utf-8")

    def finish(self):
        """Restore changed renderer variables and the PIE camera's normal renderer."""
        unreal.unregister_slate_post_tick_callback(self.callback)
        for name in self.changed_cvars:
            self.run(f"{name} {self.original_cvars[name]}")
        self.run("viewmode lit")
        self.volume.set_editor_property("settings", self.original_post)
        for label, fields in self.original_lights.items():
            for name, value in fields.items():
                light = self.lights[label]
                if light.get_editor_property(name) != value:
                    light.set_editor_property(name, value)
        self.mesh.set_world_transform(self.original_transform, False, True)
        GAMEPLAY.set_game_paused(self.world, self.original_paused)

    def tick(self, _delta_time):
        """Submit one shot per engine frame, keeping pose and capture in lockstep."""
        try:
            frame = SYSTEM.get_frame_count()
            viewport = tuple(self.controller.get_viewport_size())
            if self.profile is None:
                if viewport != self.size:
                    self.resize(viewport)
                    return
                profile = next(self.profiles, None)
                if profile is None:
                    self.finish()
                    return
                self.prepare(profile, frame)
                return
            if viewport != self.size:
                raise RuntimeError(f"Preview resized during capture: {viewport}")
            if frame < self.ready_frame:
                return
            if len(self.sequence) == self.profile["frames"]:
                self.record()
                self.profile = None
                return
            if self.profile["mode"] == "moving":
                pose = moving_pose(frame - self.ready_frame + self.profile.get("motion_offset", 0))
                self.apply_pose(pose)
            else:
                pose = tuple(self.profile.get("pose", FIXED_POSE))
            if frame < self.capture_frame:
                return
            if self.sequence and frame != self.sequence[-1]["engine_frame"] + 1:
                raise RuntimeError("Skipped engine frame during screenshot sequence")
            filename = f"frame-{len(self.sequence):03}.png"
            self.run(f'Shot filename="{(self.output / filename).as_posix()}" -nosuffix')
            self.sequence.append({"engine_frame": frame, "file": filename, "pose": pose})
        except Exception as error:
            (DIRECTORY / "capture-error.txt").write_text(str(error), encoding="utf-8")
            self.finish()
            unreal.log_error(str(error))


def main():
    """Start the requested sequence asynchronously inside the current floating PIE."""
    request = json.loads((DIRECTORY / "request.json").read_text(encoding="utf-8-sig"))
    SequenceCapture(request)
    print(f"Started {len(request['profiles'])} comparison captures at {request['size']}")


if __name__ == "__main__":
    main()
