# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Write a project VERSIONINFO resource to fresh, unsigned Win64 staging copies.

Unreal's bootstrap launcher inherits the engine's VERSIONINFO. Replacing this
one resource preserves the bootstrap's icon, launch arguments and game path.
"""
import ctypes
from ctypes import wintypes
import json
import os
from pathlib import Path
import re
import shutil
import struct
import subprocess
from tempfile import TemporaryDirectory

from tools.boing_identity import PROJECT_IDENTITY


def version_script(version, executable):
    """Return SDK resource source with numeric and full SemVer version fields."""
    match = re.fullmatch(r"(\d+)\.(\d+)\.(\d+)(?:-[0-9A-Za-z.-]+)?", version)
    if not match or any(int(field) > 65535 for field in match.groups()):
        raise ValueError("The application version cannot be encoded in VERSIONINFO")
    numbers = ",".join((*match.groups(), "0"))
    identity = {
        "CompanyName": PROJECT_IDENTITY["CompanyName"],
        "LegalCopyright": PROJECT_IDENTITY["CopyrightNotice"],
        "ProductName": PROJECT_IDENTITY["ProjectName"],
        "FileDescription": PROJECT_IDENTITY["ProjectName"],
        "FileVersion": version,
        "ProductVersion": version,
        "OriginalFilename": executable.name,
    }
    strings = "\n".join(f'            VALUE "{name}", "{value}\\0"' for name, value in identity.items())
    return f'''LANGUAGE 9, 1
1 VERSIONINFO
FILEVERSION {numbers}
PRODUCTVERSION {numbers}
FILEFLAGSMASK 0x3fL
FILEFLAGS {2 if "-" in version else 0}L
FILEOS 0x40004L
FILETYPE 0x1L
FILESUBTYPE 0
BEGIN
    BLOCK "StringFileInfo"
    BEGIN
        BLOCK "040904b0"
        BEGIN
{strings}
        END
    END
    BLOCK "VarFileInfo"
    BEGIN
        VALUE "Translation", 0x0409, 1200
    END
END
'''


def windows_resource_compiler():
    """Find the SDK resource compiler on PATH or in the installed Windows Kits."""
    configured = shutil.which("rc.exe")
    if configured:
        return Path(configured)
    root = Path(os.environ.get("ProgramFiles(x86)", "C:/Program Files (x86)"))
    versions = sorted((root / "Windows Kits/10/bin").glob("10.*/x64/rc.exe"),
                      key=lambda path: tuple(map(int, path.parents[1].name.split("."))), reverse=True)
    if not versions:
        raise FileNotFoundError("Windows SDK rc.exe is required for Win64 executable identity")
    return versions[0]


def resource_payload(path):
    """Read the one English-US RT_VERSION record emitted by rc.exe."""
    data = path.read_bytes()
    offset = 0
    records = []
    while offset < len(data):
        size, header = struct.unpack_from("<II", data, offset)
        if header < 32 or offset + header + size > len(data):
            raise ValueError("Invalid SDK resource record")
        if size:
            identifiers = struct.unpack_from("<4H", data, offset + 8)
            language, = struct.unpack_from("<H", data, offset + 22)
            if identifiers != (0xFFFF, 16, 0xFFFF, 1) or language != 0x0409:
                raise ValueError("Unexpected resource in compiled VERSIONINFO")
            records.append(data[offset + header:offset + header + size])
        offset += (header + size + 3) & ~3
    payload, = records
    return payload


def update_version_resource(executable, payload):
    """Commit the single resource update on a disposable staging copy."""
    kernel = ctypes.WinDLL("kernel32", use_last_error=True)
    begin = kernel.BeginUpdateResourceW
    begin.argtypes = (wintypes.LPCWSTR, wintypes.BOOL)
    begin.restype = wintypes.HANDLE
    update = kernel.UpdateResourceW
    update.argtypes = (wintypes.HANDLE, ctypes.c_void_p, ctypes.c_void_p, wintypes.WORD,
                       ctypes.c_void_p, wintypes.DWORD)
    update.restype = wintypes.BOOL
    end = kernel.EndUpdateResourceW
    end.argtypes = (wintypes.HANDLE, wintypes.BOOL)
    end.restype = wintypes.BOOL
    handle = begin(os.fspath(executable), False)
    if not handle:
        raise ctypes.WinError(ctypes.get_last_error())
    contents = ctypes.create_string_buffer(payload)
    if not update(handle, 16, 1, 0x0409, contents, len(payload)):
        error = ctypes.get_last_error()
        end(handle, True)
        raise ctypes.WinError(error)
    if not end(handle, False):
        raise ctypes.WinError(ctypes.get_last_error())


def stamp(executable, version):
    """Compile and apply identity to a staging copy before archive hashing."""
    with TemporaryDirectory(prefix="boing-resource-", dir=executable.parent) as temporary:
        directory = Path(temporary)
        source = directory / "identity.rc"
        result = directory / "identity.res"
        source.write_text(version_script(version, executable), encoding="utf-16")
        subprocess.run([windows_resource_compiler(), "/nologo", "/fo", result, source],
                       capture_output=True, check=True)
        update_version_resource(executable, resource_payload(result))


def verify(executable, version):
    """Require the actual PE version strings exposed by Windows."""
    script = """$v = [Diagnostics.FileVersionInfo]::GetVersionInfo($env:BOING_IDENTITY_PROBE_EXE)
[Console]::OutputEncoding = [System.Text.UTF8Encoding]::new($false)
$v | Select-Object CompanyName,LegalCopyright,ProductName,ProductVersion,FileVersion |
  ConvertTo-Json -Compress"""
    probe = subprocess.run(["powershell.exe", "-NoProfile", "-NonInteractive", "-Command", script],
                           env=dict(os.environ, BOING_IDENTITY_PROBE_EXE=os.fspath(executable)),
                           capture_output=True, check=True, encoding="utf-8")
    wanted = {"CompanyName": PROJECT_IDENTITY["CompanyName"],
              "LegalCopyright": PROJECT_IDENTITY["CopyrightNotice"],
              "ProductName": PROJECT_IDENTITY["ProjectName"],
              "FileVersion": version, "ProductVersion": version}
    actual = json.loads(probe.stdout)
    if actual != wanted:
        raise ValueError(f"Windows version metadata mismatch in {executable.name}: {actual}")

