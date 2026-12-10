"""Generate and verify the two checksum manifests for final public artifacts."""

# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0

import argparse
import hashlib
from pathlib import Path
import re


ALGORITHMS = {"sha256": "SHA256SUMS.txt", "sha512": "SHA512SUMS.txt"}


def validate_name(name):
    """Accept only portable artifact basenames, excluding checksum manifests."""
    if (not name or name in {".", ".."} or name != name.strip()
            or re.search(r'[\x00-\x1f\x7f<>:"/\\|?*]', name)
            or name.casefold() in {value.casefold() for value in ALGORITHMS.values()}):
        raise ValueError(f"Invalid distribution filename: {name!r}")


def digest_file(path, *algorithms):
    """Calculate the requested digests over the same stream of artifact bytes."""
    digests = {name: hashlib.new(name) for name in algorithms}
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            for digest in digests.values():
                digest.update(block)
    return {name: digest.hexdigest() for name, digest in digests.items()}


def manifest_bytes(entries, algorithm):
    """Format exact filenames and lowercase hashes in deterministic order."""
    data = "".join(f"{entries[name]}  {name}\n" for name in sorted(entries)).encode("utf-8")
    parse_manifest(data, algorithm)
    return data


def parse_manifest(data, algorithm):
    """Validate the published checksum format, exact names, and sort order."""
    width = hashlib.new(algorithm).digest_size * 2
    if not data.endswith(b"\n") or b"\r" in data or data.startswith(b"\xef\xbb\xbf"):
        raise ValueError("Manifest requires UTF-8 without BOM and LF line endings")
    entries = {}
    folded = set()
    for line in data.decode("utf-8")[:-1].split("\n"):
        match = re.fullmatch(rf"([0-9a-f]{{{width}}})  (.+)", line)
        if not match:
            raise ValueError(f"Invalid {algorithm} checksum line")
        checksum, name = match.groups()
        validate_name(name)
        if name.casefold() in folded:
            raise ValueError(f"Duplicate filename: {name}")
        folded.add(name.casefold())
        entries[name] = checksum
    if not entries or list(entries) != sorted(entries):
        raise ValueError("Manifest filenames must be sorted")
    return entries


def verify(directory):
    """Verify both manifests against the artifact files in the directory."""
    manifests = {name: parse_manifest((directory / filename).read_bytes(), name)
                 for name, filename in ALGORITHMS.items()}
    if manifests["sha256"].keys() != manifests["sha512"].keys():
        raise ValueError("Checksum manifest coverage differs")
    for filename in manifests["sha256"]:
        for algorithm, entries in manifests.items():
            if digest_file(directory / filename, algorithm)[algorithm] != entries[filename]:
                raise ValueError(f"{algorithm} mismatch: {filename}")
    return len(manifests["sha256"])


def generate(directory, filenames):
    """Build both manifests from named final files and preserve existing editions."""
    if not filenames or len({name.casefold() for name in filenames}) != len(filenames):
        raise ValueError("Supply each distribution filename exactly once")
    for name in filenames:
        validate_name(name)
    digests = {name: digest_file(directory / name, *ALGORITHMS) for name in filenames}
    outputs = {directory / filename: manifest_bytes({name: values[algorithm]
               for name, values in digests.items()}, algorithm)
               for algorithm, filename in ALGORITHMS.items()}
    for path, data in outputs.items():
        if path.exists() and path.read_bytes() != data:
            raise ValueError(f"Existing manifest differs: {path.name}")
    for path, data in outputs.items():
        if not path.exists():
            with path.open("xb") as stream:
                stream.write(data)
    return verify(directory)


def main():
    """Run the public release checksum tool for a local artifact directory."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("operation", choices=("generate", "verify"))
    parser.add_argument("directory", type=Path)
    parser.add_argument("filenames", nargs="*")
    args = parser.parse_args()
    try:
        if args.operation == "verify" and args.filenames:
            parser.error("verify reads filenames from the manifests")
        count = (generate(args.directory, args.filenames) if args.operation == "generate"
                 else verify(args.directory))
    except (OSError, ValueError) as error:
        parser.exit(1, f"{error}\n")
    print(f"Verified SHA-256 and SHA-512 for {count} artifact(s)")


if __name__ == "__main__":
    main()
