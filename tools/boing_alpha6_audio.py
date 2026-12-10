# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Qualify alpha.6 sound-bank routing against actual Windows loopback waveforms."""

import argparse
from array import array
from copy import deepcopy
from dataclasses import dataclass
from datetime import datetime, timezone
from hashlib import sha256
import json
import math
from pathlib import Path
import re
import shutil
from statistics import median
import sys
import wave

from tools.boing_alpha3_trials import library_for

BANKS = ("retro", "soft", "metallic", "bells", "silent")
IMPACTS = ("Floor", "Wall", "Ceiling", "Pair", "Front")
FACE_TO_KIND = (1, 1, 4, 1, 0, 2)
OVERRIDES = {1: "soft", 2: "metallic"}
SET_ID = "6a000000000000000000000000000001"
CORRELATION = .90
MATCH_WINDOW = (30, 150)
QUALIFICATION_FILES = ("av-capture.json", "speaker-loopback.wav", "gameplay-audio.mp4",
                       "unreal.log", "waveform.png")
CONTACT = re.compile(r"\b(multi_impact|impact) id=(\d+) sim=([\d.]+)"
                     r"(?: ball_a=(\d+) ball_b=(\d+))? face=(\d+)")
VOICE = re.compile(r"\bvoice id=(\d+) sim=([\d.]+) face=(\d+) gain=([\d.]+).*?"
                   r"\bpreview=0\b.*?\bbank=([a-z]+) kind=(\d+) owner=(\d+) "
                   r"pitch=([\d.]+) sample=(SW_Boing[A-Za-z]+)\b")


@dataclass(frozen=True)
class Contact:
    """Raw solver observation and identities independent of playback selection."""

    simulation_seconds: float
    face: int
    participants: tuple[int, int]


@dataclass(frozen=True)
class Voice:
    """One submitted non-preview voice in the Windows capture's clock domain."""

    sequence: int
    time: float
    gain: float
    bank: str
    kind: int
    owner: int
    pitch: float
    sample: str


def override_library(settings):
    """Place four distinct spheres so the first two collide with different audio overrides."""
    value = library_for("metallic", settings)
    working = value["working"]
    # Isolate repeated equal-mass contacts. Separating the other two paths in Z
    # gives the pair more than one clean observation within the same recording.
    # Their shared X offset separates wall arrivals so each override can sound.
    working["settings"]["gravity"] = 0
    for row, center, velocity in zip(working["ball_set"]["instances"],
            ((-210, 0, 350), (310, 0, 350), (10, 285, 850), (-100, -285, 850)),
            ((550, 0, 0), (-550, 0, 0), (485, 0, 0), (-415, 0, 0))):
        row["ball"].update(position_cm=list(center), velocity_cm_s=list(velocity),
                           mass_kg=1.5, diameter_cm=160)
    working["resolved_balls"] = deepcopy(working["ball_set"]["instances"])
    record = deepcopy(working)
    del record["resolved_balls"]
    rows = record["ball_set"]["instances"]
    rows[0]["ball"]["audio_id"] = "factory:audio-soft"
    rows[1]["audio_id"] = "factory:audio-metallic"
    value["records"].append({"id": SET_ID, "category": "ball-set",
                             "name": "Audio qualification pair", "links": {}, "value": record})
    return value


def expected_voice(contact, kind, demonstration, overrides):
    """Resolve the production routing contract from solver IDs and applied fixture choices."""
    expected_kind = 3 if contact.participants[1] else FACE_TO_KIND[contact.face]
    if not 0 <= kind < len(IMPACTS) or kind != expected_kind:
        raise ValueError(f"Voice channel {kind} does not describe the solver contact")
    eligible = [identity for identity in contact.participants if identity in overrides]
    owner = min(eligible) if eligible else 0
    bank = overrides.get(owner, demonstration)
    impact = IMPACTS[kind]
    if bank == "original":
        stem = "SW_Boing" + (impact if kind in (0, 2) else "Wall")
    elif bank == "silent":
        stem = None
    else:
        stem = "SW_Boing" + bank.capitalize() + impact
    return bank, owner, stem


def parse_contact_trace(lines, start):
    """Join interval-bounded solver and voice records while rejecting duplicate submissions."""
    contacts = {}
    voices = []
    submitted = set()
    for line in lines:
        if "LogBoingAudio: Display:" not in line:
            continue
        wall = datetime.strptime(line[1:24], "%Y.%m.%d-%H.%M.%S:%f").replace(
            tzinfo=timezone.utc).timestamp()
        if not start + .05 <= wall <= start + 11.70:
            continue
        event = CONTACT.search(line)
        if event:
            style, number, simulation, first, second, face = event.groups()
            sequence = int(number)
            candidate = Contact(float(simulation), int(face), (int(first or 0), int(second or 0)))
            if not 0 <= candidate.face < len(FACE_TO_KIND):
                raise ValueError(f"Unsupported collision face {candidate.face}")
            if style == "multi_impact" or sequence not in contacts:
                contacts[sequence] = candidate
            continue
        message = VOICE.search(line)
        if not message:
            continue
        number, simulation, face, gain, bank, kind, owner, pitch, sample = message.groups()
        sequence = int(number)
        if sequence in submitted:
            raise ValueError(f"Duplicate audible voice for collision {sequence}")
        if (sequence not in contacts or contacts[sequence].face != int(face)
                or abs(contacts[sequence].simulation_seconds - float(simulation)) > .000001):
            raise ValueError(f"No analytical collision for voice {sequence}")
        submitted.add(sequence)
        voices.append(Voice(sequence, wall, float(gain), bank, int(kind), int(owner), float(pitch), sample))
    return contacts, voices


def content_digest(path):
    """Hash an exact captured artifact for the qualification evidence record."""
    return sha256(path.read_bytes()).hexdigest()


def analyze_recording(folder, bank, overrides, source):
    """Pitch-match the actual samples to stable-ID contacts and retain measured offsets."""
    import numpy as np
    from tools.analyze_boing_audio import match, pcm, plot

    clocks = json.loads((folder / "av-capture.json").read_text(encoding="utf-8"))
    rate, stereo = pcm(folder / "speaker-loopback.wav")
    if clocks["source"] != "Windows WASAPI speaker loopback" or rate != 48000 or stereo.shape[1] != 2:
        raise ValueError("Expected measured 48 kHz stereo Windows speaker loopback")
    if len(stereo) < 11 * rate or np.max(np.abs(stereo)) >= 1:
        raise ValueError("Missing or clipping loopback samples")
    audio = clocks["audio_start_utc_epoch"]
    video = clocks["video_start_utc_epoch"]
    raw = (folder / "unreal.log").read_text(encoding="utf-8").splitlines()
    contacts, voices = parse_contact_trace(raw, video)
    if len(contacts) < 4:
        raise ValueError("The capture does not contain enough live impacts")
    mono = stereo.mean(axis=1)
    events = []
    for voice in voices:
        contact = contacts[voice.sequence]
        expected = expected_voice(contact, voice.kind, bank, overrides)
        if (voice.bank, voice.owner, voice.sample) != expected:
            raise ValueError(f"Voice routing differs from configured profile for impact {voice.sequence}")
        source_rate, clip = pcm(source / f"{voice.sample}.wav")
        if source_rate != rate or not .25 <= voice.pitch <= 4.0 or voice.gain <= 0:
            raise ValueError(f"Unsupported actual PCM source or playback multiplier for {voice.sample}")
        # Pitch operates on source time. Resample the audible template through
        # the measured pitch instead of treating changed notes as mismatches.
        samples = np.arange(3120) * voice.pitch
        template = np.interp(samples, np.arange(len(clip)), clip[:, 0])
        near = round((voice.time - audio) * rate)
        best, coefficient = match(mono, template, near)
        events.append({"sequence": voice.sequence, "pair": list(contact.participants), "owner": voice.owner,
                       "bank": voice.bank, "impact": IMPACTS[voice.kind], "sample": voice.sample,
                       "pitch": voice.pitch, "gain": voice.gain, "video_seconds": voice.time - video,
                       "simulation_seconds": contact.simulation_seconds,
                       "estimated_loopback_offset_ms": (audio + best / rate - voice.time) * 1000,
                       "sample_correlation": max(-1.0, min(1.0, coefficient))})
    display_events = [{"variant": item["impact"] if item["impact"] in IMPACTS[:3] else "Wall",
                       "video_seconds": item["video_seconds"]} for item in events]
    plot(folder / "waveform.png", stereo, rate, video - audio, display_events)
    high_quality = [event for event in events if event["sample_correlation"] >= CORRELATION]
    summary = {"bank": bank, "overrides": {str(k): v for k, v in overrides.items()},
               "observed_contacts": len(contacts), "submitted_voices": len(voices),
               "matched_voices": len(high_quality), "events": events,
               "peak": float(np.max(np.abs(stereo))),
               "estimated_median_output_offset_ms": median(
                   [event["estimated_loopback_offset_ms"] for event in high_quality]) if high_quality else None,
               "scope": "Windows mix plus recording clock",
               "files": {name: content_digest(folder / name) for name in QUALIFICATION_FILES}}
    verify_case(folder, summary, bank, overrides)
    return summary


def verify_case(folder, result, bank, overrides):
    """Independently check evidence file integrity and correlation claims without Unreal."""
    if result["bank"] != bank or result["overrides"] != {str(k): v for k, v in overrides.items()}:
        raise ValueError("Evidence does not describe the requested profile and override fixture")
    if set(result["files"]) != set(QUALIFICATION_FILES):
        raise ValueError("Missing qualification evidence references")
    if any(content_digest(folder / name) != result["files"][name] for name in QUALIFICATION_FILES):
        raise ValueError("Recorded profile evidence hash mismatch")
    clocks = json.loads((folder / "av-capture.json").read_text(encoding="utf-8"))
    if (clocks["source"] != "Windows WASAPI speaker loopback" or clocks["sample_rate"] != 48000
            or clocks["channels"] != 2 or clocks["untrimmed_audio_seconds"] < 11):
        raise ValueError("The captured recording clock and PCM claims do not match")
    with wave.open(str(folder / "speaker-loopback.wav"), "rb") as recording:
        if (recording.getnchannels(), recording.getsampwidth(), recording.getframerate(),
                recording.getcomptype()) != (2, 2, 48000, "NONE"):
            raise ValueError("Captured speaker loopback is not 48 kHz stereo signed 16-bit PCM")
        count = recording.getnframes()
        if abs(count / 48000 - clocks["untrimmed_audio_seconds"]) > 1 / 48000 or count < 11 * 48000:
            raise ValueError("PCM duration differs from the loopback capture clock")
        samples = array("h")
        samples.frombytes(recording.readframes(count))
        if sys.byteorder == "big":
            samples.byteswap()
    measured_peak = max(abs(min(samples)), abs(max(samples))) / 32768
    events = result["events"]
    if result["submitted_voices"] != len(events) or len({row["sequence"] for row in events}) != len(events):
        raise ValueError("Invalid recorded profile voice count")
    if result["observed_contacts"] < 4 or result["peak"] != measured_peak or measured_peak >= 1:
        raise ValueError("Invalid actual loopback contact or peak observations")
    trace = (folder / "unreal.log").read_text(encoding="utf-8").splitlines()
    contacts, voices = parse_contact_trace(trace, clocks["video_start_utc_epoch"])
    if len(voices) != len(events) or len(contacts) != result["observed_contacts"]:
        raise ValueError("Matched-audio record differs from the actual capture trace")
    matched = []
    for row, voice in zip(events, voices):
        contact = contacts[voice.sequence]
        if (row["sequence"] != voice.sequence or row["pair"] != list(contact.participants)
                or row["impact"] != IMPACTS[voice.kind] or row["pitch"] != voice.pitch
                or row["gain"] != voice.gain or (row["bank"], row["owner"], row["sample"]) != (
                    voice.bank, voice.owner, voice.sample) or expected_voice(contact, voice.kind, bank, overrides) != (
                    voice.bank, voice.owner, voice.sample)):
            raise ValueError("Reported voice does not describe the recorded collision and profile")
        if not -1 <= row["sample_correlation"] <= 1 or not all(
                math.isfinite(row[key]) for key in ("pitch", "gain", "estimated_loopback_offset_ms")):
            raise ValueError("Non-finite waveform analysis result")
        if row["sample_correlation"] >= CORRELATION:
            delay = row["estimated_loopback_offset_ms"]
            if not MATCH_WINDOW[0] - .05 <= delay <= MATCH_WINDOW[1] + .05:
                raise ValueError("A reported match falls outside the correlation search window")
            matched.append(row)
    if result["matched_voices"] != len(matched):
        raise ValueError("Reported match count differs from the recorded correlations")
    if bank == "silent":
        if events or result["peak"] > .003:
            raise ValueError("Silent profile submitted a voice or captured significant unrelated speaker output")
    elif len(matched) < 3 or bank not in {row["bank"] for row in matched}:
        raise ValueError(f"No reliable matched Windows loopback for {bank}")
    if overrides:
        if not {"soft", "metallic", "bells"} <= {row["bank"] for row in matched}:
            raise ValueError("Missing actual output for the two overrides or the inherited demonstration bank")
        if not any(row["impact"] == "Pair" and set(row["pair"]) == {1, 2}
                   and row["owner"] == 1 and row["bank"] == "soft" for row in matched):
            raise ValueError("No audible pair event selected the lower stable ID override")


def capture_case(run, name, bank, overrides=None):
    """Record real gameplay through the established owned PIE and Windows capture helpers."""
    from tools.boing_qualification_editor import (
        LOG, ROOT, audio_observation, install_check, owned_pie, remote_python, unchanged_defaults,
    )

    install_check("pyaudiowpatch", "PIL", "numpy")
    if not shutil.which("ffmpeg"):
        raise RuntimeError("FFmpeg is required for synchronized profile evidence")
    options = unchanged_defaults()
    overrides = overrides or {}
    library = override_library(options) if overrides else None
    label = "alpha6-audio-" + name
    folder = run.path / "alpha6-audio" / name
    if folder.exists():
        raise FileExistsError(folder)
    with owned_pie(run, label, options, preset_library=library):
        with audio_observation(run, label):
            offset = LOG.stat().st_size
            remote_python(run, label + "-reset", f"""
import time, unreal
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
bridge, = [obj for obj in unreal.ObjectIterator(unreal.BoingWorldSubsystem) if obj.get_outer() == world]
assert bridge.apply_scene_preset("factory:audio-{bank}")
if {bool(overrides)!r}:
    assert bridge.apply_scene_preset({SET_ID!r})
assert bridge.get_active_ball_count() == {4 if overrides else 1}
if not bridge.is_playback_paused():
    bridge.toggle_playback()
start_profile_recording = time.monotonic() + 3.5
def release_profile_capture(_):
    if time.monotonic() >= start_profile_recording:
        assert bridge.reset_playback()
        bridge.toggle_playback()
        unreal.unregister_slate_post_tick_callback(profile_capture_handle)
profile_capture_handle = unreal.register_slate_post_tick_callback(release_profile_capture)
""")
            run.command(label + "-loopback", [sys.executable, ROOT / "tools/record_boing_loopback.py", folder])
            with LOG.open("rb") as stream:
                stream.seek(offset)
                lines = stream.read().decode("utf-8", errors="replace").splitlines()
            (folder / "unreal.log").write_text("\n".join(line for line in lines if "LogBoingAudio:" in line) + "\n",
                                               encoding="utf-8")
    result = analyze_recording(folder, bank, overrides, ROOT / "Audio/Source")
    (folder / "matched-audio.json").write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    return result


def qualify_profiles(run):
    """Verify each additional protected bank plus one stable-ID override fixture."""
    for bank in BANKS:
        capture_case(run, bank, bank)
    capture_case(run, "override", "bells", OVERRIDES)
    return verify_evidence(run.path / "alpha6-audio")


def verify_evidence(folder):
    """Check the complete additional audio evidence matrix for Release or staging."""
    summary = {}
    for name in (*BANKS, "override"):
        child = folder / name
        result = json.loads((child / "matched-audio.json").read_bytes())
        verify_case(child, result, "bells" if name == "override" else name,
                    OVERRIDES if name == "override" else {})
        summary[name] = {"matched_voices": result["matched_voices"],
                         "submitted_voices": result["submitted_voices"],
                         "median_output_offset_ms": result["estimated_median_output_offset_ms"]}
    return summary


def main():
    """Recheck retained evidence metadata and checksums without an Unreal process."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder", type=Path, help="Run-owned alpha6-audio evidence folder")
    args = parser.parse_args()
    print(json.dumps(verify_evidence(args.folder), indent=2))


if __name__ == "__main__":
    main()
