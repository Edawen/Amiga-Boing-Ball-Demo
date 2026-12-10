# Developer guide

Edward Teach Computing — Copyright © 2026 Edward Teach Computing. All rights reserved.

Use Unreal Engine 5.8.4 and open `/Game/Boing/Maps/L_Boing`. Native Unreal MCP owns ordinary scene and asset operations. The project-local CLI supplies remote Python, screenshots, PIE checks, and qualification. Its safety instructions are in `Unreal-Remote-CLI-v1.0.0/docs/SECURITY.md` and `CODEX_WORKFLOW.md`.

To reapply material and component settings after intentional edits, run from the project root:

```powershell
python .\Unreal-Remote-CLI-v1.0.0\ue_remote.py --inspect-level
python .\Unreal-Remote-CLI-v1.0.0\ue_remote.py --script .\tools\boing_scene.py --allow-write
python .\Unreal-Remote-CLI-v1.0.0\ue_remote.py --save-level --allow-write
```

The script is safe to rerun for its two material graphs and component values, but it requires all 11 labeled actors. It checks the active level path and does not create or remove actors. Always inspect dirty packages before a level load or save. Run CLI operations sequentially; the CLI uses a session lock.

For a new strict qualification report, choose a unique filename:

```powershell
python .\Unreal-Remote-CLI-v1.0.0\ue_remote.py --qualify --qualification-screenshot --strict-qualification --width 1920 --height 1080 --report .\Saved\boing-qualification-new.json
```

The original C++ files remain stock build plumbing, with documentation comments. No gameplay class or custom C++ build is required to edit this scene. The Unreal Remote CLI v1.0.0 is a separate development dependency and is intentionally excluded from release archives.
