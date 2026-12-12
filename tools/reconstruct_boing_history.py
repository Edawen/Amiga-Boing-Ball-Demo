# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Prepare local-only historical source distributions from verified internal releases."""

import argparse
import hashlib
import json
from pathlib import Path, PurePosixPath
import re
import shutil
import stat
import subprocess
from tempfile import TemporaryDirectory
import time
from urllib.parse import unquote
import zipfile


VERSIONS = tuple(f"0.{n}.0" for n in range(1, 10)) + ("1.0.0",) + tuple(
    f"1.1.0-alpha.{n}" for n in range(1, 8)
) + ("1.1.0-beta.1",)
TEXT = {".py", ".md", ".ini", ".json", ".txt", ".h", ".cpp", ".cs", ".ps1", ".iss", ".uproject"}
PRIVATE = re.compile(r"(?:[A-Z]:[/\\](?:marks|Users[/\\]marks)(?:[/\\]+[^\s`<>\"|]*)?)", re.I)
SECRET = re.compile(r"gh[pousr]_[A-Za-z0-9_]{30,}|github_pat_[A-Za-z0-9_]{30,}|-----BEGIN (?:RSA |EC |OPENSSH )?PRIVATE KEY-----|AKIA[A-Z0-9]{16}")
LINK = re.compile(r"(!?)\[([^\]\n]*)\]\(([^)\n]+)\)")
RESERVED_WINDOWS_NAME = re.compile(r"^(?:CON|PRN|AUX|NUL|COM[1-9¹²³]|LPT[1-9¹²³])(?:\.|$)", re.I)
ROOT_FILES = {"AGENTS.md", "CHANGELOG.md", "HANDOFF.md", "README.md", "TODO.md",
              "Demo_Amiga_Boing.uproject", "etc-identity.json"}
PROHIBITED = {"mcptests", "binaries", "intermediate", "saved", "deriveddatacache", ".git",
              "unreal-remote-cli-v1.0.0", "__pycache__"}


def digest(data):
    """Return a SHA-256 digest of the exact staged bytes."""
    return hashlib.sha256(data).hexdigest()


def file_digest(path):
    """Hash a distribution without reading a whole archive into memory."""
    result = hashlib.sha256()
    with path.open("rb") as handle:
        for block in iter(lambda: handle.read(1024 * 1024), b""):
            result.update(block)
    return result.hexdigest()


def read_verified(archive, expected_hash, version, root, manifest_name="RELEASE_MANIFEST.json"):
    """Reject unsafe names, duplicate members and incomplete or incorrect manifests."""
    if expected_hash and file_digest(archive) != expected_hash:
        raise ValueError(f"Unexpected frozen archive digest for {version}")
    with zipfile.ZipFile(archive) as source:
        if damaged := source.testzip():
            raise ValueError(f"Bad ZIP CRC in {damaged}")
        entries = {}
        normalized = set()
        for item in source.infolist():
            name = item.filename
            parts = name.split("/")
            if (len(parts) < 2 or parts[0] != root
                    or any(not part or part in {".", ".."} or part.endswith((" ", "."))
                           or RESERVED_WINDOWS_NAME.match(part) for part in parts)
                    or re.search(r'[\\:<>"|?*\x00-\x1F]', name) or item.is_dir()
                    or stat.S_ISLNK(item.external_attr >> 16)):
                raise ValueError(f"Unsafe archive member {name!r}")
            rel = "/".join(parts[1:])
            if rel.casefold() in normalized:
                raise ValueError(f"Duplicate archive member {name}")
            normalized.add(rel.casefold())
            entries[rel] = source.read(item)
    manifest = json.loads(entries.pop(manifest_name))
    release = str(manifest.get("version", manifest.get("release")))
    if release.removeprefix("Amiga Boing ").removeprefix("v") != version:
        raise ValueError(f"Wrong manifest version in {archive.name}")
    records = manifest["files"]
    if len(records) != len(entries) or {record["path"] for record in records} != entries.keys():
        raise ValueError(f"Incomplete manifest in {archive.name}")
    for record in records:
        data = entries[record["path"]]
        if len(data) != record.get("size", record.get("bytes")) or digest(data) != record["sha256"]:
            raise ValueError(f"Bad manifest entry {record['path']}")
    return entries


def select(name):
    """Allow project-owned source, authored content and relevant educational files."""
    path = PurePosixPath(name)
    if PROHIBITED.intersection(part.casefold() for part in path.parts):
        return False
    if len(path.parts) == 1:
        return name in ROOT_FILES
    if path.parts[0] in {"Source", "Config", "Audio", "tools"}:
        return path.suffix.casefold() in TEXT | {".wav", ".patch"}
    if path.parts[:2] == ("Content", "Boing"):
        return path.suffix.casefold() in {".uasset", ".umap"}
    if path.parts[0] == "docs":
        if path.parts[1] in {"evidence", "profiles", "reports"}:
            return False
        return path.suffix.casefold() in {".md", ".png", ".svg", ".json", ".csv", ".pdf"}
    return False


def link_path(name, url):
    """Resolve a relative Markdown path lexically without touching the filesystem."""
    head = unquote(url.strip("<>").split("#", 1)[0])
    if not head or re.match(r"^[a-z]+:", head, re.I) or head.startswith("//"):
        return None
    parts = list(PurePosixPath(name).parent.parts)
    for part in PurePosixPath(head).parts:
        if part == "..":
            if not parts:
                return ""
            parts.pop()
        elif part != ".":
            parts.append(part)
    return "/".join(parts)


def sanitize(selected):
    """Redact workstation paths and drop live links to omitted internal evidence."""
    for name, raw in list(selected.items()):
        if PurePosixPath(name).suffix not in TEXT:
            continue
        text = raw.decode("utf-8-sig")
        if SECRET.search(text):
            raise ValueError(f"Potential secret requires local review in {name}")
        if PRIVATE.search(text) and not (name.endswith(".md") or name.startswith("docs/")):
            raise ValueError(f"Private path requires source review in {name}")
        edited = PRIVATE.sub("[workstation path omitted]", text)
        if name.endswith(".md"):
            def keep(match):
                target = link_path(name, match[3])
                if target is None or target in selected or any(p.startswith(target + "/") for p in selected):
                    return match[0]
                return match[2]
            edited = LINK.sub(keep, edited)
        if edited != text:
            selected[name] = edited.encode("utf-8")


def record(name, data):
    """Describe one immutable staged file in a release manifest."""
    return {"path": name, "size": len(data), "sha256": digest(data)}


def git(repo, *args):
    """Perform a local Git operation and surface failure output."""
    for attempt in range(3):
        result = subprocess.run(["git", "-C", str(repo), *args], stdout=subprocess.PIPE,
                                stderr=subprocess.STDOUT, text=True)
        if result.returncode == 0:
            return result.stdout.strip()
        if args[0] != "add" or attempt == 2:
            raise RuntimeError(result.stdout)
        time.sleep(0.75)


def write_files(root, files):
    """Materialize the reviewed snapshot under a fresh or owned root."""
    for name, data in files.items():
        path = root.joinpath(*PurePosixPath(name).parts)
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(data)


def commit_snapshot(repo, selected, version, historical, has_parent):
    """Pack a complete snapshot in one write and install its checked-out index."""
    identity = f"Edawen <91046148+Edawen@users.noreply.github.com> {int(time.time())} +0000"
    message = (f"Reconstruct accepted v{version} source snapshot\n\n"
               f"Frozen internal source SHA-256: {historical}\n").encode()
    parent = f"from {git(repo, 'rev-parse', 'HEAD')}\n" if has_parent else ""
    with TemporaryDirectory(prefix="boing-git-") as temporary:
        stream = Path(temporary) / "snapshot"
        with stream.open("wb") as output:
            output.write(f"commit refs/heads/main\ncommitter {identity}\ndata {len(message)}\n".encode())
            output.write(message + b"\n" + parent.encode() + b"deleteall\n")
            for name, data in sorted(selected.items()):
                if PurePosixPath(name).suffix in {".uasset", ".umap"}:
                    data = subprocess.run(["git", "-C", str(repo), "lfs", "clean", "--", name],
                                          input=data, stdout=subprocess.PIPE, check=True).stdout
                quoted = json.dumps(name, ensure_ascii=False)
                output.write(f"M 100644 inline {quoted}\ndata {len(data)}\n".encode())
                output.write(data + b"\n")
            output.write(b"\ndone\n")
        with stream.open("rb") as source:
            subprocess.run(["git", "-C", str(repo), "fast-import", "--quiet"], stdin=source, check=True)
    git(repo, "read-tree", "--reset", "HEAD")


def prepare(workspace, stage, inventory, resume=False):
    """Emit chronological commits, annotated tags and independently extracted ZIPs."""
    repo = stage / "Amiga-Boing-Demo"
    receipt_path = stage / "historical-source-receipts.json"
    if resume:
        receipts = json.loads(receipt_path.read_text(encoding="utf-8"))
        for row in receipts:
            assert git(repo, "rev-list", "-1", "v" + row["version"]) == row["commit"]
            assert file_digest(Path(row["archive"])) == row["sha256"]
        assert git(repo, "rev-parse", "HEAD") == receipts[-1]["commit"]
        git(repo, "read-tree", "--reset", "HEAD")
    else:
        repo.mkdir(exist_ok=False)
        git(repo, "init", "-b", "main")
        git(repo, "config", "user.name", "Edawen")
        git(repo, "config", "user.email", "91046148+Edawen@users.noreply.github.com")
        git(repo, "config", "core.autocrlf", "false")
        git(repo, "config", "core.longpaths", "true")
        git(repo, "lfs", "install", "--local")
        git(repo, "remote", "add", "origin", "https://github.com/Edawen/Amiga-Boing-Demo.git")
        receipts = []
    git(repo, "config", "gc.auto", "0")
    git(repo, "config", "maintenance.auto", "false")
    for index, version in enumerate(VERSIONS):
        if index < len(receipts):
            continue
        stem = "Amiga-Boing-v" + version
        frozen = workspace / "releases" / (stem + ".zip")
        historical = inventory[frozen.name]["sha256"]
        original = read_verified(frozen, historical, version, stem)
        selected = {name: data for name, data in original.items() if select(name)}
        if version.startswith("1."):
            for path in sorted((workspace / "installer").rglob("*")):
                if path.is_file():
                    selected[path.relative_to(workspace).as_posix()] = path.read_bytes()
        if version == VERSIONS[-1]:
            for name in ("README.md", "HANDOFF.md", "TODO.md", "AGENTS.md", "CHANGELOG.md", "CONTRIBUTING.md",
                         "SECURITY.md", "KNOWN_ISSUES.md", "THIRD_PARTY_NOTICES.md", "RESUME_DEVELOPMENT.md"):
                src = workspace / name
                if src.is_file():
                    selected[name] = src.read_bytes()
            for name in ("INDEX.md", "GITHUB_MAINTENANCE.md", "INSTALLATION.md", "UNINSTALLATION.md",
                         "PORTABLE_WINDOWS.md", "V110_BETA1_ACCEPTANCE_CHECKLIST.md",
                         "V110_BETA1_TECHNICAL_ACCEPTANCE_RECEIPT.md"):
                selected["docs/" + name] = (workspace / "docs" / name).read_bytes()
            for image in (workspace / "docs/gallery").glob("*.png"):
                selected["docs/gallery/" + image.name] = image.read_bytes()
            selected["tools/reconstruct_boing_history.py"] = Path(__file__).read_bytes()
        selected[".gitattributes"] = (b"* -text\r\n*.uasset filter=lfs diff=lfs merge=lfs -text\r\n"
                                      b"*.umap filter=lfs diff=lfs merge=lfs -text\r\n")
        selected[".gitignore"] = (b"/Binaries/\n/Intermediate/\n/DerivedDataCache/\n/Saved/\n/.vs/\n/releases/\n"
                                 b"/Content/MCPTests/\n/Unreal-Remote-CLI-v1.0.0/\n*.zip\n*.pdb\n__pycache__/\n")
        sanitize(selected)
        assert ROOT_FILES.difference({"AGENTS.md"}) <= selected.keys()
        assert any(name.endswith(".umap") for name in selected)
        changes = {
            "frozen_source_sha256": historical,
            "version": version,
            "excluded": [record(name, original[name]) for name in sorted(original.keys() - selected.keys())],
            "modified": [{"old": record(name, original[name]), "new": record(name, selected[name])}
                         for name in sorted(original.keys() & selected.keys()) if original[name] != selected[name]],
            "added": [record(name, selected[name]) for name in sorted(selected.keys() - original.keys())],
        }
        selected["PUBLIC_STAGING.json"] = (json.dumps(changes, indent=2) + "\n").encode()
        records = [record(name, data) for name, data in sorted(selected.items())]
        selected["RELEASE_MANIFEST.json"] = (json.dumps({"version": version, "files": records}, indent=2) + "\n").encode()
        out = stage / "distribution-drafts" / ("v" + version)
        out.mkdir(parents=True, exist_ok=resume)
        root = stem + "-Source"
        final = out / (root + ".zip")
        temporary = out / (root + ".temporary.zip")
        if not final.exists():
            with zipfile.ZipFile(temporary, "x", zipfile.ZIP_DEFLATED) as package:
                for name, data in sorted(selected.items()):
                    package.writestr(f"{root}/{name}", data)
        candidate = final if final.exists() else temporary
        if read_verified(candidate, None, version, root) != {k: v for k, v in selected.items() if k != "RELEASE_MANIFEST.json"}:
            raise ValueError(f"Previously staged snapshot disagrees with expected bytes: {candidate}")
        with TemporaryDirectory(prefix="extract-", dir=out) as fresh:
            with zipfile.ZipFile(candidate) as package:
                package.extractall(fresh)
            extraction = Path(fresh) / root
            for name, data in selected.items():
                if (extraction / name).read_bytes() != data:
                    raise ValueError(f"Changed during extraction: {name}")
        if candidate == temporary:
            temporary.rename(final)
        if index:
            git(repo, "rm", "-q", "-r", "-f", "--", ".")
        write_files(repo, selected)
        commit_snapshot(repo, selected, version, historical, bool(index))
        git(repo, "tag", "-a", "v" + version, "-m",
            f"Reconstructed accepted v{version} source snapshot. Original archive SHA-256: {historical}")
        commit = git(repo, "rev-parse", "HEAD")
        receipt = {"version": version, "commit": commit, "archive": str(final), "files": len(selected),
                   "manifest_entries": len(records), "bytes": final.stat().st_size, "sha256": file_digest(final),
                   "accepted_source_sha256": historical, "manifest_verified": True}
        receipts.append(receipt)
        (out / "SHA256SUMS.txt").write_text(f"{receipt['sha256']}  {final.name}\n", encoding="ascii")
        receipt_path.write_text(json.dumps(receipts, indent=2) + "\n")
        print(version, commit[:12], len(selected), flush=True)
    git(repo, "branch", "develop")
    git(repo, "lfs", "fsck")
    if git(repo, "status", "--porcelain"):
        raise ValueError("Reconstructed repository is dirty")


def main():
    """Load the frozen inventory created before starting reconstruction."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("workspace", type=Path)
    parser.add_argument("staging", type=Path)
    parser.add_argument("inventory", type=Path)
    parser.add_argument("--resume", action="store_true")
    args = parser.parse_args()
    args.staging.mkdir(parents=True, exist_ok=True)
    inventory = {row["name"]: row for row in json.loads(args.inventory.read_text(encoding="utf-8"))}
    prepare(args.workspace.resolve(), args.staging.resolve(), inventory, args.resume)


if __name__ == "__main__":
    main()
