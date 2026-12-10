# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Compile a state-and-event comparison against the accepted, read-only v0.6.0 ZIP."""

import argparse
import hashlib
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory
import zipfile


ACCEPTED_SHA256 = "529002da94664342944c634d0aaab8c9c8cb7d4871c8df2e289b0bd1587c0efd"
SOURCE = Path("Source/Demo_Amiga_Boing")


def accepted_sources(archive_path, output):
    """Read the two verified original solver members into an independent namespace."""
    digest = hashlib.sha256()
    with archive_path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    if digest.hexdigest() != ACCEPTED_SHA256:
        raise ValueError("The supplied ZIP does not match the accepted v0.6.0 SHA-256")
    with zipfile.ZipFile(archive_path) as archive:
        for suffix in (".cpp", ".h"):
            relative = SOURCE / ("BoingSimulation" + suffix)
            original = archive.read(f"Amiga-Boing-v0.6.0/{relative.as_posix()}")
            renamed = original.replace(b"BoingSimulation.h", b"AcceptedSimulation.h")
            renamed = renamed.replace(b"namespace Boing", b"namespace BoingV060")
            (output / f"AcceptedSimulation{suffix}").write_bytes(renamed)


def main():
    """Build both production solver versions and run the fixed-step comparison."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--archive", type=Path, default=Path("releases/Amiga-Boing-v0.6.0.zip"))
    parser.add_argument("--cxx", default="g++")
    parser.add_argument("--output-dir", type=Path, help="Keep compiler artifacts in a new evidence directory")
    args = parser.parse_args()
    if args.output_dir:
        work = args.output_dir.resolve()
        work.mkdir(parents=True, exist_ok=False)
        compare(args, work)
        return
    with TemporaryDirectory(prefix="boing-v060-equivalence-") as temporary:
        compare(args, Path(temporary))


def compare(args, work):
    """Compile the namespaced reference and candidate and execute their comparison."""
    accepted_sources(args.archive, work)
    executable = work / "boing-equivalence.exe"
    msvc = Path(args.cxx).stem.lower() == "cl"
    flags = ["/std:c++17", "/EHsc", "/O2", f"/I{SOURCE.resolve()}", f"/I{work}", f"/Fe:{executable}"] if msvc else [
        "-std=c++17", "-O2", f"-I{SOURCE.resolve()}", f"-I{work}", "-o", str(executable)]
    command = [args.cxx, *flags, str(Path("tools/compare_boing_v060.cpp").resolve()),
               str((SOURCE / "BoingSimulation.cpp").resolve()), str(work / "AcceptedSimulation.cpp")]
    print("Compiler argv:", repr(command), flush=True)
    subprocess.run(command, cwd=work, check=True)
    subprocess.run([str(executable)], check=True)


if __name__ == "__main__":
    main()
