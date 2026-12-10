# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Define the approved v0.9.0 source staging transformations and their verification."""

import json
import re

from tools.qualify_boing import digest, fingerprint_files, inventory_fingerprint, json_write


START_MAP = "/Game/Boing/Maps/L_Boing.L_Boing"
EDITOR_AUTOMATION = {"RemoteControl", "RemoteControlWebInterface", "ModelContextProtocol", "Terminal", "AllToolsets"}
TRANSFORMS = {"Config/DefaultEngine.ini", "Demo_Amiga_Boing.uproject"}
INVENTORY = "docs/evidence/staging-transformations.json"
BACKUP = re.compile(r"Config/DefaultEngine\.ini\.[0-9a-f]{32}\.bak\Z")


def engine_config(text):
    """Remove development credentials and disable remoting in the distribution."""
    for setting, replacement in {
        "bRemoteExecution": "False", "bDeveloperMode": "False", "bEnablePlugin": "False",
        "bAllowNetworkConnection": "False", "bIncludeInShipping": "False",
        "bAllowExternalStartInShipping": "False", "bCompileAFSProject": "False",
    }.items():
        pattern = rf"(?m)^{setting}=[^\n]*$"
        text, count = re.subn(pattern, f"{setting}={replacement}", text)
        if count != 1:
            raise ValueError(f"Expected one distribution setting for {setting}")
    text = re.sub(r"(?im)^[ \t]*SecurityToken=.*\n?", "", text)
    for setting in ("EditorStartupMap", "GameDefaultMap"):
        if re.findall(rf"(?m)^{setting}=([^\n]*)$", text) != [START_MAP]:
            raise ValueError(f"Incorrect distribution startup map for {setting}")
    return text


def project_descriptor(text):
    """Disable editor automation in the portable project, retaining authoring tools."""
    project = json.loads(text)
    plugins = [plugin for plugin in project["Plugins"] if plugin["Name"] in EDITOR_AUTOMATION]
    if {plugin["Name"] for plugin in plugins} != EDITOR_AUTOMATION or len(plugins) != len(EDITOR_AUTOMATION):
        raise ValueError("Unexpected editor automation plugin set")
    for plugin in plugins:
        if plugin.get("TargetAllowList") != ["Editor"]:
            raise ValueError(f"Development plugin is not editor-only: {plugin['Name']}")
        plugin["Enabled"] = False
    if [p.get("Enabled") for p in project["Plugins"] if p["Name"] == "AndroidFileServer"] != [False]:
        raise ValueError("Android File Server must be disabled")
    return json.dumps(project, indent=4) + "\n"


def transformed_file(path, name):
    """Derive the exact permitted staging bytes from the qualified source file."""
    convert = engine_config if name == "Config/DefaultEngine.ini" else project_descriptor
    return convert(path.read_text(encoding="utf-8-sig")).encode("utf-8")


def prepare_source(root, stage, qualification):
    """Apply only reviewed transformations and record both content fingerprints."""
    before = fingerprint_files(root)
    if inventory_fingerprint(before) != qualification["project_fingerprint"]:
        raise ValueError("Workspace changed since qualification")
    for name in TRANSFORMS:
        path = stage / name
        if digest(path) != before[name]:
            raise ValueError(f"Unverified input to staging: {name}")
        path.write_bytes(transformed_file(root / name, name))
    after = fingerprint_files(stage)
    omitted = before.keys() - after.keys()
    if (after.keys() - before.keys() or any(not BACKUP.fullmatch(name) for name in omitted)
            or {p for p in after if before[p] != after[p]} != TRANSFORMS):
        raise ValueError("Unexpected source staging transformation or exclusion")
    inventory = {
        "schema": 1, "workspace_fingerprint": qualification["project_fingerprint"],
        "distribution_fingerprint": inventory_fingerprint(after),
        "transforms": {name: {"before": before[name], "after": after[name]} for name in sorted(TRANSFORMS)},
        "excluded_workspace_files": {name: before[name] for name in sorted(omitted)},
        "scope_exclusions": ["MCP fixture assets", "UE Remote CLI and Epic remote_execution.py", "generated files"],
    }
    inventory_path = stage / INVENTORY
    inventory_path.parent.mkdir(parents=True, exist_ok=True)
    json_write(inventory_path, inventory)
    verify_source(stage, qualification, inventory, workspace=root)


def verify_source(stage, qualification, inventory, *, workspace=None):
    """Verify extracted identity and, at promotion, reapply the exact authorized edits."""
    after = fingerprint_files(stage)
    edits = inventory["transforms"]
    if (inventory.get("schema") != 1 or set(edits) != TRANSFORMS
            or inventory["distribution_fingerprint"] != inventory_fingerprint(after)
            or inventory["workspace_fingerprint"] != qualification["project_fingerprint"]):
        raise ValueError("Invalid distribution staging fingerprint or transformation set")
    before = dict(after)
    omitted = inventory["excluded_workspace_files"]
    if not isinstance(omitted, dict) or any(not BACKUP.fullmatch(name) or name in after for name in omitted):
        raise ValueError("Invalid fingerprinted workspace exclusions")
    before.update(omitted)
    for name, change in edits.items():
        path = stage / name
        if (after[name] != change["after"] or change["before"] == change["after"]
                or path.read_bytes() != transformed_file(path, name)):
            raise ValueError(f"Invalid staged transformation: {name}")
        if workspace is not None and path.read_bytes() != transformed_file(workspace / name, name):
            raise ValueError(f"Staged transformation differs from qualified workspace: {name}")
        before[name] = change["before"]
    if inventory_fingerprint(before) != qualification["project_fingerprint"]:
        raise ValueError("Staging inventory does not reconstruct the qualified input")
    if workspace is not None and before != fingerprint_files(workspace):
        raise ValueError("The current workspace differs from the staged input inventory")
