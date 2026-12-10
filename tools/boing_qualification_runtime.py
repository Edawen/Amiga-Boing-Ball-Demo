# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Verify actual PIE input, fixed-step playback, camera and the audio preview."""
import ctypes
from ctypes import wintypes
import json
from pathlib import Path
import runpy
import time
import unreal

root=Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
work=Path(BOING_QUALIFICATION_DIR)
world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
pc=unreal.GameplayStatics.get_player_controller(world,0)
bridge,=[o for o in unreal.ObjectIterator(unreal.BoingWorldSubsystem) if o.get_outer()==world]
hwnd=runpy.run_path(str(root/"tools/boing_render_sequence.py"))["find_preview"]()
user=ctypes.windll.user32
probe=runpy.run_path(str(root/"tools/verify_boing_pie.py"))
values={}
stage=0
when=0
frozen=0

def state():
    """Read the saved production preferences after key handling."""
    folder = root / "Saved/Config"
    library = folder / "BoingPresets.json"
    if library.is_file():
        return json.loads(library.read_text(encoding="utf-8-sig"))["working"]["settings"]
    return json.loads((folder / "BoingDemo.json").read_text(encoding="utf-8-sig"))

def key(code):
    """Send the actual configured default shortcut to the foreground preview."""
    user.keybd_event(0x12,0,0,0)
    user.keybd_event(0x12,0,2,0)
    user.SetForegroundWindow(hwnd)
    assert user.GetForegroundWindow()==hwnd
    if not pc.get_editor_property("show_mouse_cursor"):
        rect=wintypes.RECT()
        user.GetClientRect(hwnd,ctypes.byref(rect))
        point=wintypes.POINT(rect.right*2//3,rect.bottom//3)
        user.ClientToScreen(hwnd,ctypes.byref(point))
        user.SetCursorPos(point.x,point.y)
        user.mouse_event(2,0,0,0,0)
        user.mouse_event(4,0,0,0,0)
    user.keybd_event(code,0,0,0)
    user.keybd_event(code,0,2,0)

def verify(_delta):
    """Observe each input after Unreal has processed it at least once."""
    global stage,when,frozen
    now=time.monotonic()
    if now<when:
        return
    try:
        if stage==0:
            assert not bridge.is_playback_paused()
            probe["main"]()
            voices = sorted({asset.get_name() for asset in unreal.ObjectIterator(unreal.SoundWave)
                             if asset.get_name().startswith("SW_Boing")})
            assert voices == ["SW_BoingCeiling", "SW_BoingFloor", "SW_BoingWall"], voices
            values["ready_sound_assets"] = voices
            assert bridge.test_audio()
            values["test_sound_submitted"]=True
            base=pc.get_view_target().get_component_by_class(unreal.CameraComponent)
            values["default_camera_clearance_cm"]=probe["frustum_clearances"](base)
            assert bridge.set_wide_view(True)
            values["wide_camera_clearance_cm"]=probe["frustum_clearances"](base)
            assert min(values["wide_camera_clearance_cm"])>0
            assert bridge.set_wide_view(False)
            key(0x20)
        elif stage==1:
            assert bridge.is_playback_paused()
            frozen=bridge.get_simulation_seconds()
        elif stage==2:
            assert frozen==bridge.get_simulation_seconds()
            assert bridge.step_playback()
            step=bridge.get_simulation_seconds()-frozen
            assert abs(step-1/120)<1e-9
            values["fixed_step_seconds"]=step
            key(0x52)
        elif stage==3:
            assert bridge.get_simulation_seconds()==0
            values["reset_while_paused"]=True
            key(0x70)
        elif stage==4:
            assert pc.get_editor_property("show_mouse_cursor")
            values["panel_opened"]=True
            key(0x71)
            key(0x73)
        elif stage==5:
            prefs=state()
            assert prefs["diagnostics"] and prefs["audio"]["muted"]
            assert not bridge.test_audio()
            values["diagnostics_and_muted_preview_checked"]=True
            key(0x1B)
        elif stage==6:
            assert not pc.get_editor_property("show_mouse_cursor")
            values["escape_closed_panel"]=True
            key(0x71)
            key(0x20)
        elif stage==7:
            prefs=state()
            assert not prefs["diagnostics"] and prefs["audio"]["muted"]
            assert not bridge.is_playback_paused()
            assert bridge.get_simulation_seconds()>0
            values["resumed"]=True
            values["viewport"]=list(pc.get_viewport_size())
            (work/"result.json").write_text(json.dumps(values,indent=2)+"\n",encoding="utf-8")
            unreal.unregister_slate_post_tick_callback(handle)
            return
        stage+=1
        when=now+0.28
    except Exception as error:
        (work/"error.txt").write_text(f"stage {stage}: {error!r}",encoding="utf-8")
        unreal.unregister_slate_post_tick_callback(handle)
        unreal.log_error(f"Boing runtime verification stage {stage}: {error!r}")

handle=unreal.register_slate_post_tick_callback(verify)
