# v0.3.0 acceptance checklist

Edward Teach Computing. Copyright © 2026 Edward Teach Computing. All rights reserved.

PASS means evidence confirms the requirement. FAIL means an executed check failed. BLOCKED means an identified dependency prevents work or verification. NOT TESTED means verification is pending.

| ID | Requirement | Status | Evidence or remaining work |
| --- | --- | --- | --- |
| A01 | Record independent v0.2.0 acceptance and authorization to begin v0.3.0 | PASS | Release authorization supplied by the user. |
| A02 | Preserve v0.1.0 and v0.2.0 ZIPs byte for byte | PASS | Recomputed both accepted archive SHA-256 digests after corrected live tests. Both match the baseline. |
| A03 | Load global, project, and shared Unreal Engine AGENTS.md files | PASS | Loaded the global and project instructions. Read the original shared Unreal Engine AGENTS.md with permission escalation during the preflight. |
| A04 | Read HANDOFF, TODO, architecture and design | PASS | Read before implementation. |
| A05 | Create and maintain this checklist before implementation, and reload it and applicable instructions after compaction | PASS | Created before implementation. Maintain as evidence becomes available. |
| P01 | Native C++ mathematical simulation independent of actor presentation | PASS | Compiled and exercised engine-independent `BoingSimulation.cpp`. Unreal adapter is separate. |
| P02 | Configurable gravity, dimensions, sphere radius, initial position and velocity, restitution, and angular velocity | PASS | Native settings and validation are covered. Game config fields are exposed on the Unreal adapter. |
| P03 | Use proposed defaults or document and justify adjustments | PASS | Raised initial vertical speed from 900 to 1200 cm/s to reach the ceiling. Documented and validated in the native soak. |
| P04 | Apply custom kinematics with Chaos simulation disabled for the ball | PASS | The corrected runtime motion sampler observed Chaos off and No Collision on the presented mesh. The analytical solver recorded all six impact directions. |
| P05 | Preserve room dimensions, sphere geometry, materials, and accepted visual appearance | PASS | All six Boing assets are byte-identical to the accepted v0.2.0 ZIP. Corrected PIE screenshots show the single checkerboard ball and no foreground pawn mesh. |
| P06 | Maintain fixed gameplay camera and visibility across the movement envelope | PASS | BoingCamera remained fixed during the live motion sample. The eight center-envelope corners yield at least 453.188 cm horizontal and 2.000 cm vertical sphere clearance at 16:9. Runtime reported zero pawns and the full sphere is visible in all three inspected gameplay PNGs. |
| P07 | Use a Boing-scoped native GameMode with a local controller and no spawned pawn | PASS | Corrected Boing PIE reported BoingGameMode, PlayerController_0, BoingCamera, and zero pawns. A separate PIE session on /Game/MCPTests/L_MCP_Original retained GameModeBase. |
| C01 | Calculate sphere-center bounds using radius | PASS | Native bounds are X/Y ±487.68 cm and Z 121.92 to 1097.28 cm. |
| C02 | Handle floor collisions | PASS | Native impact and floor support cases passed. |
| C03 | Handle ceiling collisions | PASS | Native impact case passed and the soak counted 258 ceiling hits. |
| C04 | Handle all four side boundaries, including the camera-facing opening | PASS | All four side planes passed standalone, including the negative-Y opening. |
| C05 | Handle simultaneous corner impacts | PASS | Native three-plane corner reflected all three components. |
| C06 | Handle multiple impacts in one interval | PASS | Native 250 ms interval resolved five wall hits. |
| C07 | Apply swept or analytical collision detection and prevent numerical penetration | PASS | Analytical times determine reflection. All 72,000 sampled native positions were in bounds. |
| T01 | Use a fixed timestep or robust analytical timing with independent rendering | PASS | Native solution matched across variable frame durations and fourfold subdivisions. |
| T02 | Handle frame-time variation and long delays with bounded work | PASS | Native one-hour frame spike advanced 250 ms and recorded 3599.75 seconds as dropped time. |
| T03 | Document integration, impact times, tolerances, and frame-rate strategy | PASS | See [collision detection](COLLISION_DETECTION.md) and [simulation timing](SIMULATION_TIMING.md). |
| R01 | Apply continuous three-dimensional sphere rotation around the centered pivot | PASS | The corrected live sampler observed 2,398 distinct rotations. Maximum distance between mesh pivot and bounds center was 1.17e-13 cm. |
| R02 | Keep checkerboard attached to the sphere with smooth frame-rate-independent quaternion orientation | PASS | The corrected gameplay captures show the checkerboard attached across distinct orientations. The refreshed native frame-partition suite confirms quaternion consistency. |
| R03 | Document angular velocity and whether impacts affect it | PASS | See [ball rotation](BALL_ROTATION.md). Impacts leave angular velocity constant. |
| G01 | Start automatically during PIE, stay static in editor, and preserve saved level | PASS | Both corrected Boing sessions started the simulation automatically, the authored ball report exactly matched before and after PIE, and the saved map hash matched. |
| G02 | Reset initial state on gameplay restart | PASS | The second corrected Boing PIE session began at (0, 0, 400) cm, identity quaternion, zero time, and zero impacts. |
| G03 | Show realistic shadows that move with the ball | PASS | Inspected final gameplay frames show soft shadows moving across the wall and floor as the ball moves. |
| U01 | Test production gravity and position integration | PASS | Exact ballistic position and velocity assertions passed. |
| U02 | Test production floor collision | PASS | Floor reflection and resting support passed. |
| U03 | Test production ceiling collision | PASS | Ceiling reflection passed. |
| U04 | Test production side-wall collisions | PASS | Side-plane reflection assertions passed. |
| U05 | Test production invisible front boundary collision | PASS | The negative-Y front boundary reflected the ball in the native suite. |
| U06 | Test production corner collisions | PASS | Three simultaneous face impacts passed. |
| U07 | Test production multiple collisions in one interval | PASS | Five impacts across one frame passed. |
| U08 | Test production sphere-radius boundary calculations | PASS | All six radius-inset limits matched expected values. |
| U09 | Test production restitution | PASS | A 0.5 normal restitution corner test passed. |
| U10 | Test production energy conservation within tolerances | PASS | Maximum relative energy error was 2.71741e-14 at 600 simulated seconds. |
| U11 | Test production frame-rate independence | PASS | Sixty simulated seconds matched across two frame partitions. |
| U12 | Test production large timestep handling | PASS | The stall case respected the documented work and time limit. |
| U13 | Test production rotation consistency | PASS | Quaternion equivalence across partitions passed. |
| U14 | Test production reset behavior | PASS | Reset restored pose, velocity, timer, and contact counts. |
| U15 | Test production invalid-parameter rejection | PASS | Invalid parameters and frame durations were rejected without mutating valid state. |
| U16 | Retain and run existing Python scene and packaging regressions | PASS | All 13 Python scene and packaging regressions passed. Both legacy remote execution and screenshot smoke tests passed. |
| L01 | Compile the Unreal Editor target in Development Editor / Win64 | PASS | Approved UBT invocation compiled and linked BoingGameMode for Demo_Amiga_BoingEditor / Win64 / Development. Exit 0. MSVC 14.51.36260 generated a preferred-toolchain warning. |
| L02 | Restart editor and verify automatic startup map | PASS | Rebuilt Unreal Editor PID 67760 launched with the project argument alone. It automatically loaded L_Boing with 12 actors and no dirty packages. |
| L03 | Initiate and terminate PIE | PASS | Native MCP started and stopped two corrected Boing PIE sessions. Each has one begin and one end record. Strict qualification confirmed PIE stopped. |
| L04 | Observe continuous motion and rotation | PASS | Over 20 seconds, the live sampler recorded 2,398 distinct presented centers and rotations. Inspected captures show the changing poses. |
| L05 | Observe floor, wall, and invisible front boundary impacts | PASS | Final live contact counts in -X, +X, -Y, +Y, floor, ceiling order were 129, 130, 71, 71, 271, 272. Negative Y is the invisible front boundary. |
| L06 | Observe moving shadows and verify full movement framing | PASS | Inspected three corrected gameplay PNGs at 1080p, 4K, and 1080p. The entire checkerboard ball is visible at distinct positions and orientations, with moving wall and floor shadows. The pawn-free view and computed sphere clearance confirm full framing. |
| L07 | Verify reset in a subsequent PIE session | PASS | The corrected second PIE session reproduced the first start state, including position, orientation, timer, and six impact counters. |
| L08 | Run at least ten minutes continuously and verify center remains in bounds | PASS | Corrected uninterrupted PIE ran 631.780 wall seconds and 631.195903 simulated seconds. It presented 75,498 poses with 0 out of bounds, 0.000000000 cm maximum position error, and 0.300000 s dropped. |
| L09 | Verify MCP regression assets are unchanged | PASS | All 440 MCP map, external actor, and external object files match the pre-PIE inventory hash. A representative MCP map still used GameModeBase. |
| L10 | Capture and inspect gameplay PNGs at multiple points, including 1920 × 1080 and 3840 × 2160 | PASS | Inspected three corrected gameplay PNGs at 1080p, 4K, and 1080p. The entire checkerboard ball is visible at distinct positions and orientations, with moving wall and floor shadows. The editor PNG is also 1920 x 1080. |
| L11 | Record numerical simulation evidence | PASS | Five native suites each passed under fresh MSVC and GCC builds. Both recorded 72,000 poses in 600 seconds and 2.71741e-14 maximum relative mechanical energy error. |
| L12 | Run native Unreal MCP and Remote CLI v1.0.0, including a current strict qualification | PASS | Native Unreal MCP verified PIE lifecycle. The corrected Remote CLI v1.0.0 strict qualification returned six passes, zero failures and skips, and qualified true with PIE stopped. The PNG was inspected. |
| L13 | Request required access or supply exact independent PowerShell commands if blocked | PASS | Approved escalation completed all four external permission diagnostics. Requested and used scoped escalation for UBT and strict qualification. The developer guide records the exact checks and procedure. |
| D01 | Document native source files, modules, classes, methods and functions with educational explanations | PASS | Documented the solver, adapter, regression runner, BoingGameMode source and constructor, and live PIE probe. |
| D02 | Add PHYSICS_DESIGN, COLLISION_DETECTION, SIMULATION_TIMING, and BALL_ROTATION documentation | PASS | [Physics design](PHYSICS_DESIGN.md) links the collision, timing, and rotation documents. |
| D03 | Update all applicable existing documentation without per-file revision histories | PASS | Updated architecture, test and release documentation, developer permission procedure, changelog, and handoff. |
| Z01 | Generalize the v0.2.0 packager where practical while retaining safety and verification | PASS | The v0.3.0 release packager validates and stages the corrected build JSON, UBT log, native and Python transcripts, live telemetry, strict qualification and role-specific captures. The package regression suite passed. |
| Z02 | Include source, config, Unreal assets, docs, test and build evidence, screenshots, qualification and manifest | PASS | The verified-only candidate included source, config, six Boing assets, documentation, all requested final evidence, and the manifest. |
| Z03 | Verify the temporary archive before promotion | PASS | The final temporary archive passed CRC, canonical paths, exact manifest coverage and member hashes, and extracted-project checks before promotion. The published ZIP was reverified. |
| Z04 | Produce releases/Amiga-Boing-v0.3.0.zip and report file count, byte size, and SHA-256 | PASS | Promoted releases/Amiga-Boing-v0.3.0.zip with 66 files and 10,679,568 bytes. SHA-256 5ad7a7e0863f4478d51281def2aaa697bf3e68eedeaaa673d1fd92aec199faa5. Verified both older ZIPs still match their baseline hashes. |
| Z05 | Review every requirement, explain non-PASS statuses, and pause for independent review before v0.4.0 | PASS | Reviewed the mandatory requirements and all remaining packaging rows. The release is reserved for independent review before starting v0.4.0. |

## Corrected release candidate evidence, 2026-12-07

The corrected editor ran as PID 67760. The regression probe failed on the first build because it observed DefaultPawn_0. On the corrected build it observed zero pawns, the standard PlayerController, and BoingCamera.

- Build JSON `Saved/boing-v030-final-build.json` and UBT log `Unreal-Remote-CLI-v1.0.0/logs/build-022c17ec973d4fa5b0ced4734ed16ded.log`.
- Corrected camera and motion measurements `Saved/boing-v030-final-pawn-camera.json`, `Saved/boing-v030-final-motion.json`, and the MCP scope report `Saved/boing-v030-final-mcp-scope.json`.
- Capture reports `Saved/boing-v030-final-editor.json`, `Saved/boing-v030-final-gameplay.json`, `Saved/boing-v030-final-gameplay-4k.json`, and `Saved/boing-v030-final-rotation.json`. Each report identifies its PNG.
- Runtime transcript `Saved/boing-v030-final-pie.txt`, native transcripts `Saved/boing-v030-final-native-tests.txt`, Python transcript `Saved/boing-v030-final-python-tests.txt`, and strict qualification `Saved/boing-v030-final-qualification.json`.

## Pre-correction evidence, 2026-12-07

The first v0.3.0 runtime evaluation used Unreal Editor PID 68320, native Unreal MCP, and Unreal Remote CLI v1.0.0. The Win64 Development Editor build succeeded and startup loaded L_Boing automatically. In the 606.136157-second run, 72,485 poses were presented with zero out-of-bounds samples and a maximum position error of 0 cm. The six impact counts were 124, 125, 68, 69, 261, 261 in -X, +X, -Y, +Y, floor, ceiling order. Reset, checkerboard rotation, moving shadows, the saved map hash, all 440 MCP fixture hashes, and six strict qualification checks passed. The foreground pawn failed visual acceptance before the correction.

- Build report `boing-v030-build-20261207-154552.json` and UBT log `Unreal-Remote-CLI-v1.0.0/logs/build-9cf15286fd964b9595b40a31c20ba651.log`.
- Capture reports `Saved/v030-editor-68320.json`, `Saved/v030-gameplay-68320.json`, `Saved/v030-gameplay-4k-68320.json`, and `Saved/v030-rotation-68320.json`. Each report records its PNG in `result.path`.
- Live mesh, pawn, and camera measurements in `Saved/v030-runtime-probe-68320.json` and `Saved/v030-framing-samples-68320.json`. The observed camera is at approximately (0, -2316.247, 756.812) cm with pitch -6 degrees, yaw 90 degrees, horizontal FOV 66.850 degrees, and aspect 16:9. The pawn is at (0, -1300, 650) cm. Its visible Engine Sphere mesh is on the camera axis.
- Before PIE, the MCP fixture inventory matched all 440 files and the digest below. The saved Boing map SHA-256 was `106c54980057d60bb03539ebb1060a3f9191cd124726547381bd83e2866dcbef`.

- Two-session PIE telemetry: `Saved/boing-v030-pie-68320.txt`. Authored-pose reports: `Saved/v030-authored-before-68320.json` and `Saved/v030-authored-after-68320.json`.
- Strict qualification report: `Saved/boing-v030-qualification-68320.json`.

## Baseline SHA-256 hashes

```text
d4a52cf931da0c29a6eb0a4511dafcafb05b6218baaaf904e76cb847c77588e4 releases/Amiga-Boing-v0.1.0.zip
75113bdf4e4d3a33eee361687baae12a03430c360c8272a06e5b71cc6b149475 releases/Amiga-Boing-v0.2.0.zip
0308cfe62a8fd4be961977d480d3bcf322d94078c9f1322c894a1a49516b3420 Content/MCPTests/L_CLI_Copy051.umap
252cecee64e9e7d4696731c1f8b9254bd1d387dd8a8e3d4c24620cc1cc33bcc3 Content/MCPTests/L_CLI_Template051.umap
9ba17644e768a968c342844d5dde75564a82c2e43c2c9c786aa0b36deb52bb09 Content/MCPTests/L_CLI_Template051_L_MCP_Original_HLOD0_Instancing.uasset
d453b94567996e1b0ca832fb1f45dfc02a7251bffd9a2a98711314a2a9f1039b Content/MCPTests/L_CLI_Test.umap
6700c809d799e002ec1edc09016e7e72a711c841209555158f07ebe741fe0141 Content/MCPTests/L_MCP_Original.umap
e90296fba700e6e5916fe7327912d90bfa9a632fc9f2d3c11d37e457c4233e5d Content/MCPTests/L_MCP_Original_HLOD0_Instancing.uasset
21111497f752fc2595bada4c528a3fa0b7487073836aa197b9b8811da4bf0a5a Content/MCPTests/Materials/M_CLI_Test_Blue.uasset
8beec16dd1f9ac1a54bcca2e06e0f7cc3ecd50ca441aa20fec89ca7573aae873 Content/MCPTests/Materials/M_MCP_Test_Red.uasset
```

The combined inventory covers 440 files, including 417 external actor and 15 external object packages. Its SHA-256 is `d8da399a43f34e2f7d67f06037bd55f0773e93c87f3b89296a22822efe8d5fce`. Recompute from the project root before and after the live run:

```powershell
@'
from hashlib import sha256
from pathlib import Path

root = Path.cwd()
folders = ('MCPTests', '__ExternalActors__/MCPTests', '__ExternalObjects__/MCPTests')
rows = [
    sha256(file.read_bytes()).hexdigest() + '  ' + file.relative_to(root).as_posix() + '\n'
    for folder in folders for file in (root / 'Content' / folder).rglob('*') if file.is_file()
]
print(len(rows), sha256(''.join(sorted(rows)).encode()).hexdigest())
'@ | python -B -
```

## Independent build and qualification commands

After v0.3.0 implementation, close all Unreal Editor instances and run the build in regular PowerShell. Confirm both build commands exit with code zero. Restart the editor without a map argument to verify the configured startup map, then run strict qualification from the same project directory once the editor is ready.

```powershell
Set-Location -LiteralPath '[workstation path omitted] Projects\Demo_Amiga_Boing'
python .\Unreal-Remote-CLI-v1.0.0\ue_remote.py --build-info --build-target Demo_Amiga_BoingEditor --build-configuration Development
$buildReport = '.\Saved\boing-v030-build-{0:yyyyMMdd-HHmmss}.json' -f (Get-Date)
python .\Unreal-Remote-CLI-v1.0.0\ue_remote.py --build --allow-write --build-target Demo_Amiga_BoingEditor --build-configuration Development --report $buildReport
& '[workstation path omitted] '.\Demo_Amiga_Boing.uproject'
python .\Unreal-Remote-CLI-v1.0.0\ue_remote.py --inspect-level
```

After confirming the startup map and completing the live checks in the [test plan](TEST_PLAN.md), collect the selected runtime log for both PIE sessions and run strict qualification with PIE stopped. Select records from the current editor process and the two acceptance sessions only.

```powershell
$pieLog = '.\Saved\boing-v030-pie-{0:yyyyMMdd-HHmmss}.txt' -f (Get-Date)
Select-String -LiteralPath '.\Saved\Logs\Demo_Amiga_Boing.log' -Pattern 'LogBoingSimulation:' |
    ForEach-Object Line | Set-Content -LiteralPath $pieLog -Encoding UTF8
$qualificationReport = '.\Saved\boing-v030-qualification-{0:yyyyMMdd-HHmmss}.json' -f (Get-Date)
python .\Unreal-Remote-CLI-v1.0.0\ue_remote.py --qualify --qualification-screenshot --strict-qualification --width 1920 --height 1080 --report $qualificationReport
```
