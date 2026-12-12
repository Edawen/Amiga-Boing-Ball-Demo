# Repository Guidelines

## GitHub maintenance

Follow [the project GitHub maintenance policy](docs/GITHUB_MAINTENANCE.md). Keep publication approval separate from development authorization and preserve accepted history.

Future public releases require SHA-256 and SHA-512 manifests with identical coverage, independent checks before upload and public download checks afterward. Follow the [public release checksum policy](docs/RELEASE_PACKAGING.md#public-release-checksum-policy).

Keep every verified, versioned release candidate and its packaging receipt in `releases/`. Use `Saved/Qualification/` for working files and raw evidence. If the candidate was frozen there, copy it into `releases/` and compare both SHA-256 and SHA-512 before handing off for independent acceptance. Preserve existing candidates and label review copies as pending independent acceptance.

## Project Structure

Open `Demo_Amiga_Boing.uproject` in Unreal Engine 5.8.4 and load `/Game/Boing/Maps/L_Boing`. The C++ module and Unreal build targets live under `Source/`. Project settings live in `Config/`. Keep Boing maps, materials, and meshes under `Content/Boing/`. Preserve the MCP regression fixtures under `Content/MCPTests/`.

`tools/boing_scene.py` configures the scene, `tools/package_v020.py` builds the release archive, and `tools/test_*.py` contains Python regression tests. Read `docs/DEVELOPER_GUIDE.md` for editor workflows and `docs/RELEASE_PACKAGING.md` for release requirements.

## Development Commands

Run these from the project root in PowerShell:

```powershell
python -m unittest tools.test_boing_scene_source tools.test_package_v020
python .\Unreal-Remote-CLI-v1.0.0\ue_remote.py --inspect-level
python .\Unreal-Remote-CLI-v1.0.0\ue_remote.py --build-info
```

These run the standard-library tests, inspect the active editor level, and check the C++ build environment, respectively. Build the `Demo_Amiga_BoingEditor` target in Development Editor / Win64 when changing C++. Use native Unreal MCP where supported and the separately installed Unreal Remote CLI v1.0.0 for screenshots, PIE checks, and strict qualification.

## Coding and Testing

Use four spaces in Python and follow the surrounding Unreal style in C++ and C# build files. Use `snake_case` for Python functions. Follow existing Unreal asset prefixes such as `L_` for levels, `M_` for materials, and `SM_` for static meshes. Document public functions and explain non-obvious decisions in comments.

Name Python test modules `test_*.py` and test methods `test_*`. Exercise production functions where practical. For visual changes, inspect an actual Play In Editor (PIE) screenshot. Record current test evidence and distinguish unrun checks from passing ones.

## Changes and Reviews

Use concise, imperative commit subjects. In pull requests, summarize the change, list verification results, link any relevant issue, and attach editor and gameplay screenshots for visual changes. Update the design notes or acceptance checklist when behavior or release evidence changes.

Keep credentials, generated files, MCP fixtures, and the Unreal Remote CLI out of release archives. Preserve accepted archives and use Semantic Versioning.
