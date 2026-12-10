# Test results — v0.1.0

Edward Teach Computing — Copyright © 2026 Edward Teach Computing. All rights reserved.

Tested 2026-12-07 in Unreal Engine 5.8.4.

| Check | Result | Evidence |
| --- | --- | --- |
| Editor and native MCP connection | Pass | MCP `IsPIERunning` returned false before work; CLI identified UE 5.8.4 and the project |
| Strict CLI qualification | Pass: 6 pass, 0 fail, 0 skipped, qualified | Independent Windows PowerShell run; 3.794 seconds; active level /Game/Boing/Maps/L_Boing; 11 actors; no dirty packages; 1920 × 1080 screenshot |
| Room interior bounds | Pass | MCP actor bounds: X/Y ±609.6 cm, Z 0–1219.2 cm |
| Grid spacing | Pass by graph and dimensions | Procedural UV × 20; 1219.2 ÷ 20 = 60.96 cm. Visual lines present in captures |
| Sphere diameter | Pass | MCP bounds X = −121.92 to 121.92 cm; 243.84 cm diameter |
| Camera opening, lighting, shadows | Pass with visual limitation | [editor PNG](screenshots/editor.png), [gameplay PNG](screenshots/gameplay.png), both 1920 × 1080; Lumen noise and uneven wall shading remain visible |
| Level save and reload | Pass | CLI saved Boing, loaded clean `L_CLI_Test`, then reloaded Boing with 11 actors and no dirty packages |
| PIE gameplay smoke | Pass | CLI start confirmed active world, runtime screenshot captured visible scene, stop confirmed inactive |
| Existing MCP test assets unchanged | Pass | SHA-256 comparison: 440 baseline files, 440 current files, zero differences |
| C++ build | Not performed | Compilation was outside this release's executed verification |

External visual review accepted these v0.1.0 limitations for correction in v0.2.0: insufficient grid contrast, uneven illumination, dark upper corners, rendering grain, overexposed sphere, irregular shadow distribution, slightly faceted sphere silhouette, and narrow gameplay framing.
