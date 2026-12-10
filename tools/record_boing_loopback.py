# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Record focused floating PIE video and Windows WASAPI loopback audio."""

import argparse
import ctypes
from ctypes import wintypes
import json
from pathlib import Path
import re
import subprocess
import time
import wave

import pyaudiowpatch as pyaudio


def focus_preview():
    """Find the one project preview and verify that Unreal will allow it to play audio."""
    windows = []
    user = ctypes.windll.user32
    user.SetProcessDpiAwarenessContext(ctypes.c_void_p(-4))

    @ctypes.WINFUNCTYPE(wintypes.BOOL, wintypes.HWND, wintypes.LPARAM)
    def visit(hwnd, _):
        """Match the title of the floating project preview."""
        title = ctypes.create_unicode_buffer(512)
        user.GetWindowTextW(hwnd, title, len(title))
        if title.value.startswith("Demo_Amiga_Boing Preview ["):
            windows.append((hwnd, title.value))
        return True

    user.EnumWindows(visit, 0)
    if len(windows) != 1:
        raise RuntimeError("Expected one floating Amiga Boing PIE preview")
    (hwnd, title), = windows
    if user.GetForegroundWindow() != hwnd:
        user.keybd_event(0x12, 0, 0, 0)
        user.keybd_event(0x12, 0, 2, 0)
        user.SetForegroundWindow(hwnd)
    if user.GetForegroundWindow() != hwnd:
        raise RuntimeError("The PIE preview could not be brought into focus")
    return hwnd, title


def capture(folder, hwnd):
    """Record 12 seconds of video while collecting PCM and its first callback clock."""
    audio = pyaudio.PyAudio()
    endpoint = audio.get_default_wasapi_loopback()
    rate = int(endpoint["defaultSampleRate"])
    channels = endpoint["maxInputChannels"]
    chunks, first, flagged_callbacks = [], [], []

    def receive(data, frames, timing, flags):
        """Retain audio in sample order and anchor its first frame to wall time."""
        if not first:
            adc = timing.get("input_buffer_adc_time", 0)
            now = timing.get("current_time", 0)
            age = now - adc if adc and 0 <= now - adc <= 0.2 else frames / rate
            first.append(time.time() - age)
        if flags:
            flagged_callbacks.append(int(flags))
        chunks.append(data)
        return None, pyaudio.paContinue

    raw_video = folder / "recording-video.mp4"
    capture_log = folder / "video-capture.log"
    stream = None
    try:
        stream = audio.open(
            format=pyaudio.paInt16, channels=channels, rate=rate, input=True,
            input_device_index=endpoint["index"], frames_per_buffer=480, stream_callback=receive,
        )
        start = time.time()
        with capture_log.open("wb") as log:
            subprocess.run([
                "ffmpeg", "-nostdin", "-y", "-hide_banner", "-loglevel", "verbose", "-debug_ts",
                "-f", "gdigrab", "-framerate", "60", "-draw_mouse", "0", "-i", f"hwnd={hwnd}",
                "-t", "12", "-c:v", "libx264", "-preset", "ultrafast", "-threads", "5",
                "-crf", "18", "-pix_fmt", "yuv420p", str(raw_video),
            ], stdout=log, stderr=log, timeout=35, check=True)
    finally:
        if stream is not None:
            stream.stop_stream()
            stream.close()
        audio.terminate()
    if not first or not chunks:
        raise RuntimeError("The WASAPI loopback stream produced no audio samples")
    data = b"".join(chunks)
    with wave.open(str(folder / "speaker-loopback.wav"), "wb") as output:
        output.setparams((channels, 2, rate, 0, "NONE", "not compressed"))
        output.writeframes(data)

    match = next((m for line in capture_log.read_text(errors="replace").splitlines()
                  if "demuxer ->" in line and (m := re.search(r"pkt_pts:(\d+)", line))), None)
    packet_time = int(match[1]) / 1e6 if match else None
    valid_packet_time = packet_time is not None and abs(packet_time - start) < 5
    return {
        "source": "Windows WASAPI speaker loopback",
        "endpoint": endpoint["name"], "sample_rate": rate, "channels": channels,
        "audio_start_utc_epoch": first[0], "video_start_utc_epoch": packet_time if valid_packet_time else start,
        "used_absolute_first_video_packet_timestamp": valid_packet_time,
        "untrimmed_audio_seconds": len(data) / (rate * channels * 2),
        "flagged_audio_callbacks": flagged_callbacks,
    }


def main():
    """Write raw recording evidence and an aligned audiovisual preview."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder", type=Path)
    args = parser.parse_args()
    args.folder.mkdir(parents=True, exist_ok=False)
    hwnd, title = focus_preview()
    info = capture(args.folder, hwnd)
    trim = info["video_start_utc_epoch"] - info["audio_start_utc_epoch"]
    if abs(trim) >= 5:
        raise RuntimeError(f"Unexpected audio and video clock separation of {trim:.3f} seconds")
    alignment = ["-ss", f"{trim:.6f}"] if trim >= 0 else ["-itsoffset", f"{-trim:.6f}"]
    subprocess.run([
        "ffmpeg", "-nostdin", "-y", "-loglevel", "error", "-i", str(args.folder / "recording-video.mp4"),
        *alignment, "-i", str(args.folder / "speaker-loopback.wav"), "-map", "0:v", "-map", "1:a",
        "-c:v", "copy", "-c:a", "aac", "-b:a", "192k", "-shortest", str(args.folder / "gameplay-audio.mp4"),
    ], check=True)
    info.update(window=title, audio_pre_roll_trim=trim)
    (args.folder / "av-capture.json").write_text(json.dumps(info, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
