# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Verify current project identity and retain the historical format boundary."""
import re


PROJECT_IDENTITY = {
    "ProjectName": "Amiga Boing",
    "CompanyName": "Edward Teach Computing",
    "CopyrightNotice": "Copyright \u00a9 2026 Edward Teach Computing. All rights reserved.",
}


def uses_legacy_identity(version):
    """Recognize the versions before the fixed project identity was introduced."""
    base, _, suffix = version.partition("-")
    return tuple(map(int, base.split("."))) < (1, 1, 0) or (
        base == "1.1.0" and (suffix.startswith(("alpha.", "beta.")) or suffix == "rc.1")
    )


def verify_project_identity(config):
    """Require the fixed identity in Unreal's GeneralProjectSettings section."""
    text = config.read_text(encoding="utf-8-sig")
    section = re.search(r"(?m)^\[/Script/EngineSettings.GeneralProjectSettings\]\s*\n([^\[]*)", text)
    for key, expected in PROJECT_IDENTITY.items():
        values = re.findall(rf"(?m)^{key}=(.*)$", section.group(1)) if section else []
        if values != [expected]:
            raise ValueError(f"Incorrect project identity setting: {key}")
